#pragma once

#define KOTEK_DEF_TESTING_DEATH_OUTPUT_CAPACITY 8192
#define KOTEK_DEF_TESTING_DEATH_REGEX_CAPACITY 256
#define KOTEK_DEF_TESTING_DEATH_READ_CHUNK 4096
#define KOTEK_DEF_TESTING_DEATH_COMMAND_CAPACITY 8192
#define KOTEK_DEF_TESTING_DEATH_TIMEOUT_MS 30000
#define KOTEK_DEF_TESTING_MAX_PROCESS_ARGUMENTS 64

namespace testing
{
	class ExitedWithCodePredicate
	{
	public:
		explicit ExitedWithCodePredicate(int code) : m_code(code) {}
		bool Matches(int exit_code, int signal) const
		{
			return signal == 0 && exit_code == m_code;
		}
	private:
		int m_code;
	};

	class KilledBySignalPredicate
	{
	public:
		explicit KilledBySignalPredicate(int signal) : m_signal(signal) {}
		bool Matches(int exit_code, int signal) const
		{
			(void)exit_code;
			return signal == m_signal;
		}
	private:
		int m_signal;
	};

	inline ExitedWithCodePredicate ExitedWithCode(int code)
	{
		return ExitedWithCodePredicate(code);
	}
	inline KilledBySignalPredicate KilledBySignal(int signal)
	{
		return KilledBySignalPredicate(signal);
	}

	namespace internal
	{
		typedef bool (*DeathPredicate)(const void*, int, int);
		int EnterDeathTest(const char* p_file, uint32_t line,
			const char* p_expression, const char* p_regex,
			const void* p_predicate, DeathPredicate predicate);
		bool LastDeathTestFailed();
		void FinishDeathTest();

		template <typename Predicate>
		struct DeathPredicateAdapter
		{
			static bool Matches(const void* p_predicate, int exit_code, int signal)
			{
				return static_cast<const Predicate*>(p_predicate)->Matches(
					exit_code, signal);
			}
		};

		template <typename Predicate>
		int EnterExitDeathTest(const char* p_file, uint32_t line,
			const char* p_expression, const char* p_regex,
			const Predicate& predicate)
		{
			return EnterDeathTest(p_file, line, p_expression, p_regex,
				&predicate, &DeathPredicateAdapter<Predicate>::Matches);
		}
	} // namespace internal
} // namespace testing

#define EXPECT_DEATH(statement, regex)                                        \
	if (::testing::internal::EnterDeathTest(__FILE__, __LINE__,               \
		"EXPECT_DEATH(" #statement ", " #regex ")", regex, nullptr, nullptr) > 0) \
	{                                                                         \
		statement;                                                             \
		::testing::internal::FinishDeathTest();                                \
	}

#define ASSERT_DEATH(statement, regex)                                        \
	if (::testing::internal::EnterDeathTest(__FILE__, __LINE__,               \
		"ASSERT_DEATH(" #statement ", " #regex ")", regex, nullptr, nullptr) > 0) \
	{                                                                         \
		statement;                                                             \
		::testing::internal::FinishDeathTest();                                \
	}                                                                         \
	else if (::testing::internal::LastDeathTestFailed())                       \
		return

#define EXPECT_EXIT(statement, predicate, regex)                              \
	if (::testing::internal::EnterExitDeathTest(__FILE__, __LINE__,           \
		"EXPECT_EXIT(" #statement ", " #predicate ", " #regex ")", regex,    \
		predicate) > 0)                                                        \
	{                                                                         \
		statement;                                                             \
		::testing::internal::FinishDeathTest();                                \
	}

#define ASSERT_EXIT(statement, predicate, regex)                              \
	if (::testing::internal::EnterExitDeathTest(__FILE__, __LINE__,           \
		"ASSERT_EXIT(" #statement ", " #predicate ", " #regex ")", regex,    \
		predicate) > 0)                                                        \
	{                                                                         \
		statement;                                                             \
		::testing::internal::FinishDeathTest();                                \
	}                                                                         \
	else if (::testing::internal::LastDeathTestFailed())                       \
		return
