#include <kotek.core.testing/include/kotek_core_testing.h>

#include <ctime>

#if defined(_WIN32)
	#include <windows.h>
	#include <process.h>
	#include <crtdbg.h>
#else
	#include <signal.h>
	#include <sys/types.h>
	#include <sys/wait.h>
	#include <unistd.h>

namespace testing
{
	namespace internal
	{
		// Guarantee that the section and its global start/stop symbols exist
		// even when the runner is linked without any test descriptors.
		__attribute__((section("ktk_test"), used)) const TestDescriptor
			ktk_test_empty = {nullptr, nullptr, nullptr, nullptr, 0};
	}
}
#endif

namespace testing
{
	bool FLAGS_ktk_test_catch_exceptions = false;
	bool FLAGS_ktk_test_break_on_failure = false;
	bool FLAGS_ktk_test_throw_on_failure = false;
	bool FLAGS_ktk_test_print_time = false;
	bool FLAGS_ktk_test_list_tests = false;
	bool FLAGS_ktk_test_shuffle = false;
	bool FLAGS_ktk_test_also_run_disabled_tests = false;
	int FLAGS_ktk_test_repeat = 1;
	int FLAGS_ktk_test_random_seed = 0;
	TestFilter FLAGS_ktk_test_filter;

	namespace internal
	{
		struct FailureException
		{
		};

		struct Runner
		{
			const TestDescriptor* raw_tests[KOTEK_DEF_TESTING_MAX_TESTS];
			const TestDescriptor* raw_instantiations[KOTEK_DEF_TESTING_MAX_TESTS];
			const TestDescriptor* tests[KOTEK_DEF_TESTING_MAX_TESTS];
			const TestDescriptor* instantiations[KOTEK_DEF_TESTING_MAX_TESTS];
			uint32_t indices[KOTEK_DEF_TESTING_MAX_TESTS];
			uint8_t statuses[KOTEK_DEF_TESTING_MAX_TESTS];
			uint32_t raw_count;
			uint32_t instantiation_count;
			uint32_t count;
			uint32_t current_index;
			uint32_t executed;
			uint32_t succeeded;
			uint32_t failed;
			uint32_t skipped;
			bool current_failed;
			bool current_skipped;
			bool handling_exception;
			TestInfo current;
			char current_suite[256];
			char current_name[256];
			const ScopedTrace* p_traces;
			Sequence* p_active_sequence;
			int argument_count;
			char** p_arguments;
			bool death_test_child;
			bool death_test_failed;
		};

		// One bounded runtime owner per binary. It contains no owning pointers,
		// constructors, destructors or heap allocations; Run() resets and leaves
		// no live objects behind. Registration itself is immutable section data.
		static Runner g_runner = {};

		static void PrintTraces()
		{
			const ScopedTrace* p_trace = g_runner.p_traces;
			while (p_trace)
			{
				std::fprintf(stderr, "%s:%u: %s\n", p_trace->file(),
					p_trace->line(), p_trace->text());
				p_trace = p_trace->previous();
			}
		}

		const void* RegisterTrace(const void* p_trace)
		{
			const ScopedTrace* p_previous = g_runner.p_traces;
			g_runner.p_traces = static_cast<const ScopedTrace*>(p_trace);
			return p_previous;
		}

		void UnregisterTrace(const void* p_trace)
		{
			if (g_runner.p_traces == p_trace)
				g_runner.p_traces =
					static_cast<const ScopedTrace*>(p_trace)->previous();
		}

		void SetActiveSequence(Sequence* p_sequence)
		{
			g_runner.p_active_sequence = p_sequence;
		}

		Sequence* ActiveSequence()
		{
			return g_runner.p_active_sequence;
		}

		void RecordResult(int result_type, const char* p_file, uint32_t line,
			const char* p_expression, const char* p_message)
		{
			const TestPartResult::Type type =
				static_cast<TestPartResult::Type>(result_type);
			if (type == TestPartResult::kSuccess)
				return;

			if (type == TestPartResult::kSkip)
			{
				g_runner.current_skipped = true;
				std::fprintf(stderr, "%s:%u: Skipped\n%s\n", p_file, line,
					p_message ? p_message : "");
				PrintTraces();
				return;
			}

			g_runner.current_failed = true;
			std::fprintf(stderr, "%s:%u: Failure\n%s\n%s%s\n", p_file, line,
				p_expression ? p_expression : "",
				(p_message && p_message[0]) ? p_message : "",
				(p_message && p_message[0]) ? "\n" : "");
			PrintTraces();

#if defined(_MSC_VER)
			if (FLAGS_ktk_test_break_on_failure)
				__debugbreak();
#endif
#if defined(_CPPUNWIND) || defined(__EXCEPTIONS)
			if (FLAGS_ktk_test_throw_on_failure && !g_runner.handling_exception)
				throw FailureException{};
#endif
		}

		template <typename UInt>
		static UInt OrderedBits(UInt value)
		{
			const UInt sign = UInt(1) << (sizeof(UInt) * 8 - 1);
			return (value & sign) ? ~value : (value | sign);
		}

		bool FloatEquals(float left, float right)
		{
			uint32_t left_bits = 0;
			uint32_t right_bits = 0;
			static_assert(sizeof(left_bits) == sizeof(left), "float size");
			std::memcpy(&left_bits, &left, sizeof(left_bits));
			std::memcpy(&right_bits, &right, sizeof(right_bits));
			const uint32_t ordered_left = OrderedBits(left_bits);
			const uint32_t ordered_right = OrderedBits(right_bits);
			const uint32_t difference = ordered_left > ordered_right
				? ordered_left - ordered_right
				: ordered_right - ordered_left;
			return difference <= 4u;
		}

		bool DoubleEquals(double left, double right)
		{
			uint64_t left_bits = 0;
			uint64_t right_bits = 0;
			static_assert(sizeof(left_bits) == sizeof(left), "double size");
			std::memcpy(&left_bits, &left, sizeof(left_bits));
			std::memcpy(&right_bits, &right, sizeof(right_bits));
			const uint64_t ordered_left = OrderedBits(left_bits);
			const uint64_t ordered_right = OrderedBits(right_bits);
			const uint64_t difference = ordered_left > ordered_right
				? ordered_left - ordered_right
				: ordered_right - ordered_left;
			return difference <= 4u;
		}

#if defined(_WIN32)
		static bool IsExecutablePointer(const void* p_address)
		{
			MEMORY_BASIC_INFORMATION info = {};
			return p_address &&
				VirtualQuery(p_address, &info, sizeof(info)) == sizeof(info) &&
				info.State == MEM_COMMIT && (info.Protect & 0xF0u) != 0;
		}

		static bool IsReadablePointer(const void* p_address)
		{
			MEMORY_BASIC_INFORMATION info = {};
			return p_address &&
				VirtualQuery(p_address, &info, sizeof(info)) == sizeof(info) &&
				info.State == MEM_COMMIT && (info.Protect & 0xEEu) != 0;
		}

		static bool IsDescriptor(const TestDescriptor& candidate)
		{
			if (candidate.magic != KOTEK_DEF_TESTING_DESCRIPTOR_MAGIC)
				return false;
			if (candidate.flags & kTestDescriptorInstantiation)
				return IsReadablePointer(candidate.p_suite) &&
					IsReadablePointer(candidate.p_name) &&
					IsReadablePointer(candidate.p_file) &&
					candidate.p_get_count && candidate.p_get_parameter;
			return IsExecutablePointer(candidate.p_run) &&
				IsReadablePointer(candidate.p_suite) &&
				IsReadablePointer(candidate.p_name) &&
				IsReadablePointer(candidate.p_file);
		}
#else
		static bool IsDescriptor(const TestDescriptor& candidate)
		{
			if (candidate.magic != KOTEK_DEF_TESTING_DESCRIPTOR_MAGIC)
				return false;
			if (candidate.flags & kTestDescriptorInstantiation)
				return candidate.p_suite && candidate.p_suite[0] &&
					candidate.p_name && candidate.p_name[0] && candidate.p_file &&
					candidate.p_file[0] && candidate.p_get_count &&
					candidate.p_get_parameter;
			return candidate.p_run && candidate.p_suite && candidate.p_suite[0] &&
				candidate.p_name && candidate.p_name[0] && candidate.p_file &&
				candidate.p_file[0];
		}
#endif

		static bool AppendRawTest(const TestDescriptor& candidate)
		{
			if (candidate.flags & kTestDescriptorInstantiation)
			{
				if (g_runner.instantiation_count >= KOTEK_DEF_TESTING_MAX_TESTS)
					return false;
				g_runner.raw_instantiations[g_runner.instantiation_count++] =
					&candidate;
				return true;
			}
			if (g_runner.raw_count >= KOTEK_DEF_TESTING_MAX_TESTS)
				return false;
			g_runner.raw_tests[g_runner.raw_count++] = &candidate;
			return true;
		}

		static bool AppendCase(const TestDescriptor* p_test,
			const TestDescriptor* p_instantiation, uint32_t index)
		{
			if (g_runner.count >= KOTEK_DEF_TESTING_MAX_TESTS)
				return false;
			g_runner.tests[g_runner.count] = p_test;
			g_runner.instantiations[g_runner.count] = p_instantiation;
			g_runner.indices[g_runner.count] = index;
			++g_runner.count;
			return true;
		}

		static bool AppendExpandedCases(const TestDescriptor* p_test,
			const TestDescriptor* p_instantiation, uint32_t count)
		{
			if (count > KOTEK_DEF_TESTING_MAX_PARAMETERS)
			{
				std::fprintf(stderr,
					"[kotek.testing]: %s.%s has %u parameters; capacity is %u\n",
					p_test->p_suite, p_test->p_name, count,
					static_cast<uint32_t>(KOTEK_DEF_TESTING_MAX_PARAMETERS));
				return false;
			}
			for (uint32_t index = 0; index < count; ++index)
			{
				if (!p_instantiation->p_get_parameter(index))
				{
					std::fprintf(stderr,
						"[kotek.testing]: %s.%s has no parameter %u\n",
						p_test->p_suite, p_test->p_name, index);
					return false;
				}
				if (!AppendCase(p_test, p_instantiation, index))
				{
					std::fprintf(stderr,
						"[kotek.testing]: expanded test capacity exceeded\n");
					return false;
				}
			}
			return true;
		}

		static void OrderCases()
		{
			// KotekTesting runs ordinary/typed suites before parameterized suites.
			// Stable rotation preserves registration order inside both groups.
			for (uint32_t i = 0; i < g_runner.count; ++i)
			{
				if (!(g_runner.tests[i]->flags & kTestDescriptorParameterized))
					continue;
				uint32_t next = i + 1;
				while (next < g_runner.count &&
					(g_runner.tests[next]->flags & kTestDescriptorParameterized))
					++next;
				if (next == g_runner.count)
					return;
				const TestDescriptor* p_test = g_runner.tests[next];
				const TestDescriptor* p_instantiation = g_runner.instantiations[next];
				const uint32_t parameter_index = g_runner.indices[next];
				for (uint32_t j = next; j > i; --j)
				{
					g_runner.tests[j] = g_runner.tests[j - 1];
					g_runner.instantiations[j] = g_runner.instantiations[j - 1];
					g_runner.indices[j] = g_runner.indices[j - 1];
				}
				g_runner.tests[i] = p_test;
				g_runner.instantiations[i] = p_instantiation;
				g_runner.indices[i] = parameter_index;
			}
		}

		static bool ExpandCases()
		{
			g_runner.count = 0;
			for (uint32_t i = 0; i < g_runner.raw_count; ++i)
			{
				const TestDescriptor* p_test = g_runner.raw_tests[i];
				if (p_test->flags & kTestDescriptorTyped)
				{
					if (!p_test->p_get_count || !p_test->p_get_parameter)
						return false;
					if (!AppendExpandedCases(p_test, p_test, p_test->p_get_count()))
						return false;
				}
				else if (p_test->flags & kTestDescriptorParameterized)
				{
					bool matched = false;
					for (uint32_t j = 0; j < g_runner.instantiation_count; ++j)
					{
						const TestDescriptor* p_instantiation =
							g_runner.raw_instantiations[j];
						if (std::strcmp(p_test->p_suite,
								p_instantiation->p_suite) != 0)
							continue;
						if (!p_instantiation->p_get_count ||
							!p_instantiation->p_get_parameter)
							return false;
						matched = true;
						if (!AppendExpandedCases(p_test, p_instantiation,
								p_instantiation->p_get_count()))
							return false;
					}
					if (!matched)
					{
						std::fprintf(stderr,
							"[kotek.testing]: no instantiation for parameterized suite %s\n",
							p_test->p_suite);
						return false;
					}
				}
				else if (!AppendCase(p_test, nullptr, 0))
				{
					std::fprintf(stderr, "[kotek.testing]: test capacity exceeded\n");
					return false;
				}
			}
			OrderCases();
			return true;
		}

		static bool CollectTests()
		{
			g_runner.raw_count = 0;
			g_runner.instantiation_count = 0;
#if defined(_WIN32)
			const uint8_t* p_current = reinterpret_cast<const uint8_t*>(
				&ktk_test_begin + 1);
			const uint8_t* const p_end =
				reinterpret_cast<const uint8_t*>(&ktk_test_end);
			if (p_current > p_end)
				return false;
			while (p_current + sizeof(TestDescriptor) <= p_end)
			{
				const TestDescriptor& candidate =
					*reinterpret_cast<const TestDescriptor*>(p_current);
				if (IsDescriptor(candidate) && !AppendRawTest(candidate))
				{
					std::fprintf(stderr, "[kotek.testing]: test capacity exceeded\n");
					return false;
				}
				p_current += sizeof(void*);
			}
#else
			const TestDescriptor* p_current = &::__start_ktk_test[0];
			const TestDescriptor* const p_end = &::__stop_ktk_test[0];
			if (reinterpret_cast<const void*>(p_current) ==
					reinterpret_cast<const void*>(p_end))
				return ExpandCases();
			while (p_current < p_end)
			{
				if (IsDescriptor(*p_current) && !AppendRawTest(*p_current))
				{
					std::fprintf(stderr, "[kotek.testing]: test capacity exceeded\n");
					return false;
				}
				p_current = reinterpret_cast<const TestDescriptor*>(
					reinterpret_cast<const uint8_t*>(p_current) + sizeof(void*));
			}
#endif
			return ExpandCases();
		}

		static void CopyName(char* p_destination, size_t capacity, const char* p_text)
		{
			CopyText(p_destination, capacity, p_text);
		}

		static void FormatName(char* p_destination, size_t capacity,
			const char* p_format, ...)
		{
			va_list args;
			va_start(args, p_format);
			VFormatText(p_destination, capacity, p_format, args);
			va_end(args);
		}

		static void WriteCaseNames(uint32_t index, char* p_suite, size_t suite_capacity,
			char* p_name, size_t name_capacity)
		{
			const TestDescriptor* p_test = g_runner.tests[index];
			const TestDescriptor* p_instantiation = g_runner.instantiations[index];
			const uint32_t parameter_index = g_runner.indices[index];
			if (!p_instantiation)
			{
				CopyName(p_suite, suite_capacity, p_test->p_suite);
				CopyName(p_name, name_capacity, p_test->p_name);
				return;
			}
			if (p_test->flags & kTestDescriptorTyped)
			{
				FormatName(p_suite, suite_capacity, "%s/%u", p_test->p_suite,
					parameter_index);
				CopyName(p_name, name_capacity, p_test->p_name);
				return;
			}
			if (p_instantiation->p_prefix && p_instantiation->p_prefix[0])
				FormatName(p_suite, suite_capacity, "%s/%s",
					p_instantiation->p_prefix, p_test->p_suite);
			else
				CopyName(p_suite, suite_capacity, p_test->p_suite);
			FormatName(p_name, name_capacity, "%s/%u", p_test->p_name,
				parameter_index);
		}

		const void* CurrentParameter()
		{
			const TestDescriptor* p_instantiation =
				g_runner.instantiations[g_runner.current_index];
			return p_instantiation
				? p_instantiation->p_get_parameter(
					g_runner.indices[g_runner.current_index])
				: nullptr;
		}

		uint32_t CurrentParameterIndex()
		{
			return g_runner.indices[g_runner.current_index];
		}

		static bool WildcardMatch(const char* p_pattern, const char* p_text)
		{
			const char* p_star = nullptr;
			const char* p_star_text = nullptr;
			while (*p_text)
			{
				if (*p_pattern == '?' || *p_pattern == *p_text)
				{
					++p_pattern;
					++p_text;
				}
				else if (*p_pattern == '*')
				{
					p_star = p_pattern++;
					p_star_text = p_text;
				}
				else if (p_star)
				{
					p_pattern = p_star + 1;
					p_text = ++p_star_text;
				}
				else
				{
					return false;
				}
			}
			while (*p_pattern == '*')
				++p_pattern;
			return *p_pattern == '\0';
		}

		static bool MatchesAnyPattern(const char* p_begin, const char* p_end,
			const char* p_suite, const char* p_name)
		{
			char full_name[256];
			FormatText(full_name, sizeof(full_name), "%s.%s", p_suite, p_name);
			const char* p_pattern = p_begin;
			while (p_pattern < p_end)
			{
				const char* p_separator = p_pattern;
				while (p_separator < p_end && *p_separator != ':')
					++p_separator;
				char pattern[KOTEK_DEF_TESTING_FILTER_CAPACITY];
				const size_t length = static_cast<size_t>(p_separator - p_pattern);
				if (length < sizeof(pattern))
				{
					std::memcpy(pattern, p_pattern, length);
					pattern[length] = '\0';
					if (WildcardMatch(pattern, full_name))
						return true;
				}
				p_pattern = p_separator < p_end ? p_separator + 1 : p_end;
			}
			return false;
		}

		static bool IsDisabled(const TestDescriptor* p_test)
		{
			return std::strncmp(p_test->p_suite, "DISABLED_", 9) == 0 ||
				std::strncmp(p_test->p_name, "DISABLED_", 9) == 0;
		}

		static bool ShouldRun(uint32_t index)
		{
			const TestDescriptor* p_test = g_runner.tests[index];
			if (IsDisabled(p_test) && !FLAGS_ktk_test_also_run_disabled_tests &&
				!std::strstr(FLAGS_ktk_test_filter.c_str(), "DISABLED_"))
				return false;

			char suite[256];
			char name[256];
			WriteCaseNames(index, suite, sizeof(suite), name, sizeof(name));

			const char* p_filter = FLAGS_ktk_test_filter.c_str();
			const char* const p_end = p_filter + std::strlen(p_filter);
			const char* p_positive_begin = p_filter;
			const char* p_positive_end = p_end;
			const char* p_negative_begin = p_end;
			if (p_filter[0] == '-')
			{
				p_positive_begin = p_filter;
				p_positive_end = p_filter;
				p_negative_begin = p_filter + 1;
			}
			else
			{
				const char* p_dash = std::strchr(p_filter, '-');
				if (p_dash)
				{
					p_positive_end = p_dash;
					p_negative_begin = p_dash + 1;
				}
			}

			if (p_negative_begin < p_end &&
				MatchesAnyPattern(p_negative_begin, p_end, suite, name))
				return false;
			if (p_positive_begin == p_positive_end)
				return true;
			return MatchesAnyPattern(p_positive_begin, p_positive_end, suite, name);
		}

		static uint32_t CountSuites()
		{
			uint32_t suites = 0;
			for (uint32_t i = 0; i < g_runner.count; ++i)
			{
				if (!ShouldRun(i))
					continue;
				char suite[256];
				char name[256];
				WriteCaseNames(i, suite, sizeof(suite), name, sizeof(name));
				bool unique = true;
				for (uint32_t j = 0; j < i; ++j)
				{
					if (!ShouldRun(j))
						continue;
					char other_suite[256];
					char other_name[256];
					WriteCaseNames(j, other_suite, sizeof(other_suite), other_name,
						sizeof(other_name));
					if (std::strcmp(suite, other_suite) == 0)
					{
						unique = false;
						break;
					}
				}
				if (unique)
					++suites;
			}
			return suites;
		}

		static uint32_t NextRandom(uint32_t& state)
		{
			state ^= state << 13;
			state ^= state >> 17;
			state ^= state << 5;
			return state;
		}

		static void ShuffleTests(uint32_t seed)
		{
			uint32_t state = seed ? seed : 1u;
			for (uint32_t i = g_runner.count; i > 1; --i)
			{
				const uint32_t selected = NextRandom(state) % i;
				const TestDescriptor* p_swap = g_runner.tests[i - 1];
				const TestDescriptor* p_swap_instantiation =
					g_runner.instantiations[i - 1];
				const uint32_t swap_index = g_runner.indices[i - 1];
				g_runner.tests[i - 1] = g_runner.tests[selected];
				g_runner.instantiations[i - 1] =
					g_runner.instantiations[selected];
				g_runner.indices[i - 1] = g_runner.indices[selected];
				g_runner.tests[selected] = p_swap;
				g_runner.instantiations[selected] = p_swap_instantiation;
				g_runner.indices[selected] = swap_index;
			}
		}

		static uint32_t CountSelected()
		{
			uint32_t selected = 0;
			for (uint32_t i = 0; i < g_runner.count; ++i)
				if (ShouldRun(i))
					++selected;
			return selected;
		}

		static bool RegexAtomMatches(const char* p_atom, uint32_t length, char value)
		{
			if (length == 1)
				return p_atom[0] == '.' ? value != '\n' : p_atom[0] == value;
			if (length == 2 && p_atom[0] == '\\')
				return p_atom[1] == value;
			if (p_atom[0] != '[' || length < 3)
				return false;
			uint32_t index = 1;
			bool negate = false;
			if (index < length - 1 && p_atom[index] == '^')
			{
				negate = true;
				++index;
			}
			bool matched = false;
			while (index < length - 1)
			{
				char first = p_atom[index++];
				if (first == '\\' && index < length - 1)
					first = p_atom[index++];
				if (index + 1 < length - 1 && p_atom[index] == '-')
				{
					++index;
					char last = p_atom[index++];
					if (value >= first && value <= last)
						matched = true;
				}
				else if (value == first)
				{
					matched = true;
				}
			}
			return negate ? !matched : matched;
		}

		static uint32_t RegexAtomLength(const char* p_begin, const char* p_end)
		{
			if (p_begin >= p_end)
				return 0;
			if (*p_begin == '\\' && p_begin + 1 < p_end)
				return 2;
			if (*p_begin != '[')
				return 1;
			const char* p_current = p_begin + 1;
			while (p_current < p_end)
			{
				if (*p_current == '\\' && p_current + 1 < p_end)
				{
					p_current += 2;
					continue;
				}
				if (*p_current == ']')
					return static_cast<uint32_t>(p_current - p_begin + 1);
				++p_current;
			}
			return 1;
		}

		static bool RegexMatchSequence(const char* p_pattern, const char* p_end,
			const char* p_text, uint32_t depth)
		{
			if (p_pattern == p_end)
				return true;
			if (depth > 256)
				return false;
			if (*p_pattern == '$' && p_pattern + 1 == p_end)
				return *p_text == '\0';
			const uint32_t atom_length = RegexAtomLength(p_pattern, p_end);
			if (!atom_length)
				return false;
			const char* p_next = p_pattern + atom_length;
			const char quantifier = p_next < p_end ? *p_next : '\0';
			if (quantifier == '*' || quantifier == '+')
			{
				++p_next;
				const char* p_current = p_text;
				if (quantifier == '+')
				{
					if (!*p_current ||
						!RegexAtomMatches(p_pattern, atom_length, *p_current))
						return false;
					++p_current;
				}
				for (;;)
				{
					if (RegexMatchSequence(p_next, p_end, p_current, depth + 1))
						return true;
					if (!*p_current ||
						!RegexAtomMatches(p_pattern, atom_length, *p_current))
						return false;
					++p_current;
				}
			}
			if (quantifier == '?')
			{
				++p_next;
				return RegexMatchSequence(p_next, p_end, p_text, depth + 1) ||
					(*p_text && RegexAtomMatches(p_pattern, atom_length, *p_text) &&
						RegexMatchSequence(p_next, p_end, p_text + 1, depth + 1));
			}
			return *p_text && RegexAtomMatches(p_pattern, atom_length, *p_text) &&
				RegexMatchSequence(p_next, p_end, p_text + 1, depth + 1);
		}

		static bool RegexSearchSingle(const char* p_begin, const char* p_end,
			const char* p_text)
		{
			if (p_begin < p_end && *p_begin == '^')
				return RegexMatchSequence(p_begin + 1, p_end, p_text, 0);
			const char* p_current = p_text;
			for (;;)
			{
				if (RegexMatchSequence(p_begin, p_end, p_current, 0))
					return true;
				if (!*p_current++)
					return false;
			}
		}

		static bool RegexSearch(const char* p_pattern, const char* p_text)
		{
			if (!p_pattern || !p_text)
				return false;
			const char* const p_end = p_pattern + std::strlen(p_pattern);
			const char* p_alternative = p_pattern;
			const char* p_current = p_pattern;
			bool in_class = false;
			while (p_current <= p_end)
			{
				if (p_current < p_end && *p_current == '\\' && p_current + 1 < p_end)
				{
					p_current += 2;
					continue;
				}
				if (p_current < p_end && *p_current == '[')
					in_class = true;
				else if (p_current < p_end && *p_current == ']')
					in_class = false;
				if (p_current == p_end || (*p_current == '|' && !in_class))
				{
					if (RegexSearchSingle(p_alternative, p_current, p_text))
						return true;
					p_alternative = p_current + 1;
				}
				++p_current;
			}
			return false;
		}

		static int DeathFailure(const char* p_file, uint32_t line,
			const char* p_expression, const char* p_reason, const char* p_output)
		{
			g_runner.death_test_failed = true;
			RecordResult(TestPartResult::kNonFatalFailure, p_file, line,
				p_expression, p_reason);
			if (p_output && p_output[0])
				std::fprintf(stderr, "death test output:\n%s\n", p_output);
			return -1;
		}

	static bool RegexSearchStream(const char* p_pattern, const char* p_text,
		bool allow_start, bool allow_end)
	{
		const char* p_alternative = p_pattern;
		const char* p_current = p_pattern;
		bool in_class = false;
		for (;; ++p_current)
		{
			if (*p_current == '\\' && p_current[1])
			{
				++p_current;
				continue;
			}
			if (*p_current == '[')
				in_class = true;
			else if (*p_current == ']')
				in_class = false;
			if (*p_current != '|' && *p_current != '\0')
				continue;
			const size_t length = static_cast<size_t>(p_current - p_alternative);
			if (length >= KOTEK_DEF_TESTING_DEATH_REGEX_CAPACITY)
				return false;
			const bool anchored_start = length && p_alternative[0] == '^';
			const bool anchored_end = length && p_alternative[length - 1] == '$' &&
				(length == 1 || p_alternative[length - 2] != '\\');
			if ((allow_start || !anchored_start) && (allow_end || !anchored_end))
			{
				char alternative[KOTEK_DEF_TESTING_DEATH_REGEX_CAPACITY];
				std::memcpy(alternative, p_alternative, length);
				alternative[length] = '\0';
				if (RegexSearch(alternative, p_text))
					return true;
			}
			if (!*p_current)
				break;
			p_alternative = p_current + 1;
		}
		return false;
	}

#if defined(_WIN32)
	static bool ReadDeathOutputStreamWin32(HANDLE output, const char* p_regex,
		char* p_diagnostic)
	{
		LARGE_INTEGER size = {};
		if (!GetFileSizeEx(output, &size))
			return false;
		SetFilePointer(output, 0, nullptr, FILE_BEGIN);
		char window[KOTEK_DEF_TESTING_DEATH_OUTPUT_CAPACITY +
			KOTEK_DEF_TESTING_DEATH_REGEX_CAPACITY] = {};
		size_t previous = 0;
		size_t offset = 0;
		const size_t regex_length = std::strlen(p_regex);
		const size_t overlap_capacity = regex_length
			? (regex_length - 1 < KOTEK_DEF_TESTING_DEATH_REGEX_CAPACITY - 1
				? regex_length - 1 : KOTEK_DEF_TESTING_DEATH_REGEX_CAPACITY - 1)
			: 0;
		bool matched = false;
		while (offset < static_cast<size_t>(size.QuadPart))
		{
			const size_t remaining = static_cast<size_t>(size.QuadPart) - offset;
			const DWORD chunk = static_cast<DWORD>(remaining <
				KOTEK_DEF_TESTING_DEATH_READ_CHUNK ? remaining :
				KOTEK_DEF_TESTING_DEATH_READ_CHUNK);
			DWORD read = 0;
			if (!ReadFile(output, window + previous, chunk, &read, nullptr) || !read)
				return false;
			const size_t total = previous + read;
			window[total] = '\0';
			offset += read;
			const bool final = offset == static_cast<size_t>(size.QuadPart);
			matched = RegexSearchStream(p_regex, window,
				offset == read, final) || matched;
			if (final)
			{
				const size_t copy = total < KOTEK_DEF_TESTING_DEATH_OUTPUT_CAPACITY - 1
					? total : KOTEK_DEF_TESTING_DEATH_OUTPUT_CAPACITY - 1;
				std::memcpy(p_diagnostic, window + total - copy, copy);
				p_diagnostic[copy] = '\0';
				return matched;
			}
			const size_t overlap = overlap_capacity < total ? overlap_capacity : total;
			std::memmove(window, window + total - overlap, overlap);
			window[overlap] = '\0';
			previous = overlap;
		}
		p_diagnostic[0] = '\0';
		return RegexSearchStream(p_regex, "", true, true);
	}

	static bool SpawnDeathTest(char* p_output, int* p_exit_code, bool* p_timeout,
		const char* p_regex, bool* p_output_matches)
		{
			char filter[600];
			FormatName(filter, sizeof(filter), "--ktk_test_filter=%s.%s",
				g_runner.current_suite, g_runner.current_name);
			const char* p_original = GetCommandLineA();
			if (!p_original)
				return false;
			const size_t required = std::strlen(p_original) + std::strlen(filter) + 40;
			if (required >= KOTEK_DEF_TESTING_DEATH_COMMAND_CAPACITY)
				return false;
			char command[KOTEK_DEF_TESTING_DEATH_COMMAND_CAPACITY];
			FormatName(command, sizeof(command), "%s %s --kotek_internal_death_test=1",
				p_original, filter);

			char temporary_path[MAX_PATH];
			char temporary_file[MAX_PATH];
			if (!GetTempPathA(MAX_PATH, temporary_path) ||
				!GetTempFileNameA(temporary_path, "ktk", 0, temporary_file))
				return false;
			SECURITY_ATTRIBUTES security = {};
			security.nLength = sizeof(security);
			security.bInheritHandle = TRUE;
			HANDLE output = CreateFileA(temporary_file, GENERIC_READ | GENERIC_WRITE,
				FILE_SHARE_READ | FILE_SHARE_WRITE, &security, OPEN_EXISTING,
				FILE_ATTRIBUTE_TEMPORARY | FILE_FLAG_DELETE_ON_CLOSE, nullptr);
			if (output == INVALID_HANDLE_VALUE)
				return false;

			STARTUPINFOA startup = {};
			startup.cb = sizeof(startup);
			startup.dwFlags = STARTF_USESTDHANDLES;
			startup.hStdInput = GetStdHandle(STD_INPUT_HANDLE);
			startup.hStdOutput = output;
			startup.hStdError = output;
			PROCESS_INFORMATION process = {};
			char executable[MAX_PATH];
			if (!GetModuleFileNameA(nullptr, executable, MAX_PATH) ||
				!CreateProcessA(executable, command, nullptr, nullptr, TRUE,
					CREATE_NO_WINDOW, nullptr, nullptr, &startup, &process))
			{
				CloseHandle(output);
				return false;
			}
			CloseHandle(process.hThread);
			const DWORD wait = WaitForSingleObject(process.hProcess,
				KOTEK_DEF_TESTING_DEATH_TIMEOUT_MS);
			*p_timeout = wait == WAIT_TIMEOUT;
			if (*p_timeout)
			{
				TerminateProcess(process.hProcess, 1);
				WaitForSingleObject(process.hProcess, INFINITE);
			}
			DWORD exit_code = 1;
			GetExitCodeProcess(process.hProcess, &exit_code);
			*p_exit_code = static_cast<int>(exit_code);
			CloseHandle(process.hProcess);
			*p_output_matches = ReadDeathOutputStreamWin32(output, p_regex, p_output);
			CloseHandle(output);
			return wait != WAIT_FAILED;
		}
#else
		static bool ReadDeathOutputStream(FILE* output, const char* p_regex,
			char* p_diagnostic)
		{
			std::fseek(output, 0, SEEK_END);
			const long size = std::ftell(output);
			std::fseek(output, 0, SEEK_SET);
			if (size < 0)
				return false;
			char window[KOTEK_DEF_TESTING_DEATH_OUTPUT_CAPACITY +
				KOTEK_DEF_TESTING_DEATH_REGEX_CAPACITY] = {};
			size_t previous = 0;
			size_t offset = 0;
			const size_t regex_length = std::strlen(p_regex);
			const size_t overlap_capacity = regex_length
				? (regex_length - 1 < KOTEK_DEF_TESTING_DEATH_REGEX_CAPACITY - 1
					? regex_length - 1 : KOTEK_DEF_TESTING_DEATH_REGEX_CAPACITY - 1)
				: 0;
			bool matched = false;
			while (offset < static_cast<size_t>(size))
			{
				const size_t remaining = static_cast<size_t>(size) - offset;
				const size_t chunk = remaining < KOTEK_DEF_TESTING_DEATH_READ_CHUNK
					? remaining : KOTEK_DEF_TESTING_DEATH_READ_CHUNK;
				const size_t read = std::fread(window + previous, 1, chunk, output);
				if (!read)
					return false;
				const size_t total = previous + read;
				window[total] = '\0';
				offset += read;
				const bool final = offset == static_cast<size_t>(size);
				matched = RegexSearchStream(p_regex, window,
					offset == read, final) || matched;
				if (final)
				{
					const size_t copy = total < KOTEK_DEF_TESTING_DEATH_OUTPUT_CAPACITY - 1
						? total : KOTEK_DEF_TESTING_DEATH_OUTPUT_CAPACITY - 1;
					std::memcpy(p_diagnostic, window + total - copy, copy);
					p_diagnostic[copy] = '\0';
					return matched;
				}
				const size_t overlap = overlap_capacity < total ? overlap_capacity : total;
				std::memmove(window, window + total - overlap, overlap);
				window[overlap] = '\0';
				previous = overlap;
			}
			p_diagnostic[0] = '\0';
			return RegexSearchStream(p_regex, "", true, true);
		}

		static bool SpawnDeathTest(char* p_output, int* p_exit_code, int* p_signal,
			bool* p_timeout, const char* p_regex, bool* p_output_matches)
		{
			char executable[4096];
			const ssize_t executable_length = readlink("/proc/self/exe", executable,
				sizeof(executable) - 1);
			if (executable_length <= 0)
				return false;
			executable[executable_length] = '\0';
			char filter[600];
			FormatName(filter, sizeof(filter), "--ktk_test_filter=%s.%s",
				g_runner.current_suite, g_runner.current_name);
			FILE* output = tmpfile();
			if (!output)
				return false;
			std::fflush(nullptr);
			const pid_t child = fork();
			if (child < 0)
			{
				std::fclose(output);
				return false;
			}
			if (child == 0)
			{
				const int descriptor = fileno(output);
				dup2(descriptor, STDOUT_FILENO);
				dup2(descriptor, STDERR_FILENO);
				const char* arguments[KOTEK_DEF_TESTING_MAX_PROCESS_ARGUMENTS] = {};
				uint32_t count = 0;
				for (int i = 0; i < g_runner.argument_count &&
					count + 3 < KOTEK_DEF_TESTING_MAX_PROCESS_ARGUMENTS; ++i)
					arguments[count++] = g_runner.p_arguments[i];
				arguments[count++] = filter;
				arguments[count++] = "--kotek_internal_death_test=1";
				arguments[count] = nullptr;
				// A death-test child intentionally exits before orderly engine
				// shutdown. LeakSanitizer must not replace the exit status under
				// test with its own leak-report status. Only this child disables
				// leak checking; the parent remains fully instrumented.
				setenv("ASAN_OPTIONS", "detect_leaks=0", 1);
				setenv("LSAN_OPTIONS", "detect_leaks=0", 1);
				execv(executable, const_cast<char* const*>(arguments));
				_exit(127);
			}

			int status = 0;
			bool finished = false;
			for (uint32_t elapsed = 0; elapsed < KOTEK_DEF_TESTING_DEATH_TIMEOUT_MS;
				elapsed += 10)
			{
				const pid_t result = waitpid(child, &status, WNOHANG);
				if (result == child)
				{
					finished = true;
					break;
				}
				if (result < 0)
					break;
				usleep(10000);
			}
			*p_timeout = !finished;
			if (!finished)
			{
				kill(child, SIGKILL);
				waitpid(child, &status, 0);
			}
			if (WIFEXITED(status))
				*p_exit_code = WEXITSTATUS(status);
			else if (WIFSIGNALED(status))
				*p_signal = WTERMSIG(status);
			*p_output_matches = ReadDeathOutputStream(output, p_regex, p_output);
			std::fclose(output);
			return true;
		}
#endif

		int EnterDeathTest(const char* p_file, uint32_t line,
			const char* p_expression, const char* p_regex,
			const void* p_predicate, DeathPredicate predicate)
		{
			g_runner.death_test_failed = false;
			if (g_runner.death_test_child)
			{
#if defined(_WIN32)
				_CrtSetReportMode(_CRT_ASSERT, _CRTDBG_MODE_FILE);
				_CrtSetReportFile(_CRT_ASSERT, _CRTDBG_FILE_STDERR);
				_CrtSetReportMode(_CRT_ERROR, _CRTDBG_MODE_FILE);
				_CrtSetReportFile(_CRT_ERROR, _CRTDBG_FILE_STDERR);
				_CrtSetReportMode(_CRT_WARN, _CRTDBG_MODE_FILE);
				_CrtSetReportFile(_CRT_WARN, _CRTDBG_FILE_STDERR);
				_set_error_mode(_OUT_TO_STDERR);
				SetErrorMode(SEM_FAILCRITICALERRORS | SEM_NOGPFAULTERRORBOX |
					SEM_NOOPENFILEERRORBOX);
#endif
				return 1;
			}
			if (!g_runner.p_arguments || g_runner.argument_count <= 0)
				return DeathFailure(p_file, line, p_expression,
					"death test has no process command line", "");

			char output[KOTEK_DEF_TESTING_DEATH_OUTPUT_CAPACITY] = {};
			int exit_code = -1;
			int signal = 0;
			bool timeout = false;
			bool output_matches = false;
#if defined(_WIN32)
			const bool spawned = SpawnDeathTest(output, &exit_code, &timeout,
				p_regex, &output_matches);
#else
			const bool spawned = SpawnDeathTest(output, &exit_code, &signal, &timeout,
				p_regex, &output_matches);
#endif
			if (!spawned)
				return DeathFailure(p_file, line, p_expression,
					"failed to spawn death test", output);
			if (timeout)
				return DeathFailure(p_file, line, p_expression,
					"death test timed out", output);
			const bool exit_matches = predicate
				? predicate(p_predicate, exit_code, signal)
				: (exit_code != 0 || signal != 0);
			if (!exit_matches)
				return DeathFailure(p_file, line, p_expression,
					"death test exit status did not match", output);
			if (!output_matches)
				return DeathFailure(p_file, line, p_expression,
					"death test output did not match", output);
			return 0;
		}

		bool LastDeathTestFailed()
		{
			return g_runner.death_test_failed;
		}

		void FinishDeathTest()
		{
			std::fflush(nullptr);
			_exit(0);
		}
	} // namespace internal

	void InitKotekTesting(int* p_argc, char** p_argv)
	{
		const char* p_environment_filter = std::getenv("KTK_TEST_FILTER");
		if (p_environment_filter && p_environment_filter[0])
			FLAGS_ktk_test_filter = p_environment_filter;
		if (!p_argc || !p_argv)
			return;
		internal::g_runner.argument_count = *p_argc;
		internal::g_runner.p_arguments = p_argv;
		const char filter_prefix[] = "--ktk_test_filter=";
		const char repeat_prefix[] = "--ktk_test_repeat=";
		const char seed_prefix[] = "--ktk_test_random_seed=";
		for (int i = 1; i < *p_argc; ++i)
		{
			const char* p_argument = p_argv[i];
			if (!p_argument)
				continue;
			if (std::strncmp(p_argument, filter_prefix,
					sizeof(filter_prefix) - 1) == 0)
				FLAGS_ktk_test_filter =
					p_argument + sizeof(filter_prefix) - 1;
			else if (std::strcmp(p_argument, "--ktk_test_list_tests") == 0)
				FLAGS_ktk_test_list_tests = true;
			else if (std::strcmp(p_argument, "--ktk_test_shuffle") == 0)
				FLAGS_ktk_test_shuffle = true;
			else if (std::strcmp(p_argument, "--ktk_test_also_run_disabled_tests") == 0)
				FLAGS_ktk_test_also_run_disabled_tests = true;
			else if (std::strcmp(p_argument, "--kotek_internal_death_test=1") == 0)
				internal::g_runner.death_test_child = true;
			else if (std::strncmp(p_argument, repeat_prefix,
					sizeof(repeat_prefix) - 1) == 0)
				FLAGS_ktk_test_repeat =
					std::atoi(p_argument + sizeof(repeat_prefix) - 1);
			else if (std::strncmp(p_argument, seed_prefix,
					sizeof(seed_prefix) - 1) == 0)
				FLAGS_ktk_test_random_seed =
					std::atoi(p_argument + sizeof(seed_prefix) - 1);
		}
	}

	void InitKotekTesting(int* p_argc, wchar_t** p_argv)
	{
		(void)p_argc;
		(void)p_argv;
		InitKotekTesting(nullptr, static_cast<char**>(nullptr));
	}

	UnitTest* UnitTest::GetInstance()
	{
		static UnitTest instance = {};
		return &instance;
	}

	const TestInfo* UnitTest::current_test_info() const
	{
		return internal::g_runner.current.m_p_descriptor
			? &internal::g_runner.current
			: nullptr;
	}

	int UnitTest::total_test_count() const
	{
		return static_cast<int>(internal::g_runner.count);
	}
	int UnitTest::successful_test_count() const
	{
		return static_cast<int>(internal::g_runner.succeeded);
	}
	int UnitTest::failed_test_count() const
	{
		return static_cast<int>(internal::g_runner.failed);
	}
	int UnitTest::skipped_test_count() const
	{
		return static_cast<int>(internal::g_runner.skipped);
	}

	static void PrintCase(uint32_t index, const char* p_status)
	{
		char suite[256];
		char name[256];
		internal::WriteCaseNames(index, suite, sizeof(suite), name, sizeof(name));
		std::fprintf(stderr, "%s %s.%s\n", p_status, suite, name);
	}

	static const char* TestPlural(uint32_t count)
	{
		return count == 1 ? "" : "s";
	}

	int UnitTest::Run()
	{
		using namespace internal;
		if (!CollectTests())
			return 1;

		if (FLAGS_ktk_test_list_tests)
		{
			for (uint32_t i = 0; i < g_runner.count; ++i)
				if (ShouldRun(i))
					PrintCase(i, "");
			return 0;
		}

		const int repeat = FLAGS_ktk_test_repeat;
		uint32_t random_state = FLAGS_ktk_test_random_seed
			? static_cast<uint32_t>(FLAGS_ktk_test_random_seed)
			: static_cast<uint32_t>(std::time(nullptr));
		for (int iteration = 0; repeat < 0 || iteration < repeat; ++iteration)
		{
			g_runner.executed = 0;
			g_runner.succeeded = 0;
			g_runner.failed = 0;
			g_runner.skipped = 0;
			g_runner.p_traces = nullptr;
			std::memset(g_runner.statuses, 0, sizeof(g_runner.statuses));
			if (FLAGS_ktk_test_shuffle)
				ShuffleTests(random_state + static_cast<uint32_t>(iteration));

			const uint32_t selected = CountSelected();
			std::fprintf(stderr, "[==========] Running %u test%s from %u test suite%s.\n",
				selected, TestPlural(selected), CountSuites(),
				TestPlural(CountSuites()));
			for (uint32_t i = 0; i < g_runner.count; ++i)
			{
				const TestDescriptor* p_test = g_runner.tests[i];
				if (!ShouldRun(i))
					continue;
				g_runner.current_index = i;
				WriteCaseNames(i, g_runner.current_suite,
					sizeof(g_runner.current_suite), g_runner.current_name,
					sizeof(g_runner.current_name));
				g_runner.current.m_p_display_suite = g_runner.current_suite;
				g_runner.current.m_p_display_name = g_runner.current_name;
				g_runner.current.m_p_descriptor = p_test;
				g_runner.current_failed = false;
				g_runner.current_skipped = false;
				g_runner.handling_exception = false;
				g_runner.p_traces = nullptr;
				PrintCase(i, "[ RUN      ]");
#if defined(_CPPUNWIND) || defined(__EXCEPTIONS)
				if (FLAGS_ktk_test_catch_exceptions)
				{
					try
					{
						p_test->p_run();
					}
					catch (const FailureException&)
					{
					}
					catch (...)
					{
						g_runner.handling_exception = true;
						RecordResult(TestPartResult::kNonFatalFailure, p_test->p_file,
							p_test->line, "uncaught exception", "");
						g_runner.handling_exception = false;
					}
				}
				else
				{
					p_test->p_run();
				}
#else
				p_test->p_run();
#endif
				++g_runner.executed;
				if (g_runner.current_skipped)
				{
					++g_runner.skipped;
					g_runner.statuses[i] = 3;
					PrintCase(i, "[  SKIPPED ]");
				}
				else if (g_runner.current_failed)
				{
					++g_runner.failed;
					g_runner.statuses[i] = 2;
					PrintCase(i, "[  FAILED  ]");
				}
				else
				{
					++g_runner.succeeded;
					g_runner.statuses[i] = 1;
					PrintCase(i, "[       OK ]");
				}
			}
			g_runner.current.m_p_descriptor = nullptr;
			g_runner.current.m_p_display_suite = nullptr;
			g_runner.current.m_p_display_name = nullptr;
			g_runner.p_traces = nullptr;
			std::fprintf(stderr, "[==========] %u test%s from %u test suite%s ran.\n",
				g_runner.executed, TestPlural(g_runner.executed), CountSuites(),
				TestPlural(CountSuites()));
			std::fprintf(stderr, "[  PASSED  ] %u test%s.\n", g_runner.succeeded,
				TestPlural(g_runner.succeeded));
			if (g_runner.skipped)
				std::fprintf(stderr, "[  SKIPPED ] %u test%s.\n", g_runner.skipped,
					TestPlural(g_runner.skipped));
			if (g_runner.failed)
			{
				std::fprintf(stderr, "[  FAILED  ] %u test%s, listed below:\n",
					g_runner.failed, TestPlural(g_runner.failed));
				for (uint32_t i = 0; i < g_runner.count; ++i)
					if (g_runner.statuses[i] == 2)
						PrintCase(i, "[  FAILED  ]");
				std::fprintf(stderr, "\n %u FAILED TEST%s\n", g_runner.failed,
					g_runner.failed == 1 ? "" : "S");
				return 1;
			}
		}
		return 0;
	}
} // namespace testing
