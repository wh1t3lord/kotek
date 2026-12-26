#pragma once

#include "kotek_testing.h"

#include <new>
#include <tuple>
#include <type_traits>
#include <utility>

#define KOTEK_DEF_TESTING_MAX_MOCK_EXPECTATIONS 8
#define KOTEK_DEF_TESTING_MAX_MOCK_DEFAULTS 4
#define KOTEK_DEF_TESTING_MAX_MOCK_ACTIONS 8
#define KOTEK_DEF_TESTING_MAX_SEQUENCE_EXPECTATIONS 64
#define KOTEK_DEF_TESTING_MATCHER_STORAGE 136
#define KOTEK_DEF_TESTING_ACTION_STORAGE 128
#define KOTEK_DEF_TESTING_MOCK_TEXT_CAPACITY 128

namespace testing
{
	namespace internal
	{
		struct AnythingMatcher
		{
			template <typename T>
			bool Matches(const T&) const { return true; }
		};

		template <typename T>
		struct DefaultValue
		{
			static T Get() { return T(); }
		};
		template <>
		struct DefaultValue<void>
		{
			static void Get() {}
		};

		template <uint32_t... Indices>
		struct IndexList
		{
		};
		template <uint32_t Size, uint32_t... Indices>
		struct MakeIndices : MakeIndices<Size - 1, Size - 1, Indices...>
		{
		};
		template <uint32_t... Indices>
		struct MakeIndices<0, Indices...>
		{
			typedef IndexList<Indices...> Type;
		};

		template <uint32_t Size>
		struct TupleMatcher
		{
			template <typename Matchers, typename Values>
			static bool Match(const Matchers& matchers, const Values& values)
			{
				return TupleMatcher<Size - 1>::Match(matchers, values) &&
					std::get<Size - 1>(matchers).Matches(
						std::get<Size - 1>(values));
			}
		};
		template <>
		struct TupleMatcher<0>
		{
			template <typename Matchers, typename Values>
			static bool Match(const Matchers&, const Values&) { return true; }
		};
	} // namespace internal

	namespace internal
	{
		template <typename T>
		class ValueMatcher
		{
		public:
			explicit ValueMatcher(const T& expected) : m_expected(expected) {}
			template <typename Actual>
			bool Matches(const Actual& actual) const { return actual == m_expected; }
		private:
			T m_expected;
		};
	} // namespace internal

	template <typename T>
	class Matcher
	{
	public:
		Matcher() : m_match(nullptr), m_copy(nullptr), m_destroy(nullptr)
		{
			Set(internal::AnythingMatcher());
		}
		Matcher(const Matcher& other) : m_match(nullptr), m_copy(nullptr),
			m_destroy(nullptr)
		{
			Copy(other);
		}
		Matcher(const T& value) : m_match(nullptr), m_copy(nullptr),
			m_destroy(nullptr)
		{
			Set(internal::ValueMatcher<T>(value));
		}
		template <typename Model>
		Matcher(const Model& model) : m_match(nullptr), m_copy(nullptr),
			m_destroy(nullptr)
		{
			SetModel(model, typename std::is_class<Model>::type());
		}
		~Matcher() { Clear(); }
		Matcher& operator=(const Matcher& other)
		{
			if (this != &other)
			{
				Clear();
				Copy(other);
			}
			return *this;
		}
		bool Matches(const T& value) const
		{
			return m_match ? m_match(&m_storage, value) : true;
		}

	private:
		template <typename Model>
		struct Operations
		{
			static bool Match(const void* p_storage, const T& value)
			{
				return static_cast<const Model*>(p_storage)->Matches(value);
			}
			static void Copy(void* p_destination, const void* p_source)
			{
				new (p_destination) Model(*static_cast<const Model*>(p_source));
			}
			static void Destroy(void* p_storage)
			{
				static_cast<Model*>(p_storage)->~Model();
			}
		};

		template <typename Model>
		void SetModel(const Model& model, std::true_type) { Set(model); }
		template <typename Model>
		void SetModel(const Model& model, std::false_type)
		{
			Set(internal::ValueMatcher<T>(static_cast<T>(model)));
		}
		template <typename Model>
		void Set(const Model& model)
		{
			static_assert(sizeof(Model) <= KOTEK_DEF_TESTING_MATCHER_STORAGE,
				"matcher exceeds bounded storage");
			new (&m_storage) Model(model);
			m_match = &Operations<Model>::Match;
			m_copy = &Operations<Model>::Copy;
			m_destroy = &Operations<Model>::Destroy;
		}
		void Copy(const Matcher& other)
		{
			m_match = other.m_match;
			m_copy = other.m_copy;
			m_destroy = other.m_destroy;
			if (m_copy)
				m_copy(&m_storage, &other.m_storage);
		}
		void Clear()
		{
			if (m_destroy)
				m_destroy(&m_storage);
			m_match = nullptr;
			m_copy = nullptr;
			m_destroy = nullptr;
		}

		typedef bool (*MatchFunction)(const void*, const T&);
		typedef void (*CopyFunction)(void*, const void*);
		typedef void (*DestroyFunction)(void*);
		typename std::aligned_storage<KOTEK_DEF_TESTING_MATCHER_STORAGE, 8>::type
			m_storage;
		MatchFunction m_match;
		CopyFunction m_copy;
		DestroyFunction m_destroy;
	};

	template <typename Signature>
	class Action;
	template <typename R, typename... Args>
	class Action<R(Args...)>
	{
	public:
		Action() : m_invoke(nullptr), m_copy(nullptr), m_destroy(nullptr) {}
		Action(const Action& other) : m_invoke(nullptr), m_copy(nullptr),
			m_destroy(nullptr)
		{
			Copy(other);
		}
		template <typename Function>
		Action(const Function& function) : m_invoke(nullptr), m_copy(nullptr),
			m_destroy(nullptr)
		{
			Set(function);
		}
		~Action() { Clear(); }
		Action& operator=(const Action& other)
		{
			if (this != &other)
			{
				Clear();
				Copy(other);
			}
			return *this;
		}
		R Invoke(Args... args) const
		{
			return m_invoke ? m_invoke(&m_storage, args...)
				: internal::DefaultValue<R>::Get();
		}

	private:
		template <typename Function>
		struct Operations
		{
			static R Invoke(const void* p_storage, Args... args)
			{
				return (*static_cast<const Function*>(p_storage))(args...);
			}
			static void Copy(void* p_destination, const void* p_source)
			{
				new (p_destination) Function(
					*static_cast<const Function*>(p_source));
			}
			static void Destroy(void* p_storage)
			{
				static_cast<Function*>(p_storage)->~Function();
			}
		};
		template <typename Function>
		void Set(const Function& function)
		{
			static_assert(sizeof(Function) <= KOTEK_DEF_TESTING_ACTION_STORAGE,
				"action exceeds bounded storage");
			new (&m_storage) Function(function);
			m_invoke = &Operations<Function>::Invoke;
			m_copy = &Operations<Function>::Copy;
			m_destroy = &Operations<Function>::Destroy;
		}
		void Copy(const Action& other)
		{
			m_invoke = other.m_invoke;
			m_copy = other.m_copy;
			m_destroy = other.m_destroy;
			if (m_copy)
				m_copy(&m_storage, &other.m_storage);
		}
		void Clear()
		{
			if (m_destroy)
				m_destroy(&m_storage);
			m_invoke = nullptr;
			m_copy = nullptr;
			m_destroy = nullptr;
		}

		typedef R (*InvokeFunction)(const void*, Args...);
		typedef void (*CopyFunction)(void*, const void*);
		typedef void (*DestroyFunction)(void*);
		typename std::aligned_storage<KOTEK_DEF_TESTING_ACTION_STORAGE, 8>::type
			m_storage;
		InvokeFunction m_invoke;
		CopyFunction m_copy;
		DestroyFunction m_destroy;
	};

	namespace internal
	{
		struct EqualOperation
		{
			template <typename Left, typename Right>
			static bool Compare(const Left& left, const Right& right)
			{
				return left == right;
			}
		};
		struct NotEqualOperation
		{
			template <typename Left, typename Right>
			static bool Compare(const Left& left, const Right& right)
			{
				return left != right;
			}
		};
		struct LessOperation
		{
			template <typename Left, typename Right>
			static bool Compare(const Left& left, const Right& right)
			{
				return right < left;
			}
		};
		struct LessEqualOperation
		{
			template <typename Left, typename Right>
			static bool Compare(const Left& left, const Right& right)
			{
				return right <= left;
			}
		};
		struct GreaterOperation
		{
			template <typename Left, typename Right>
			static bool Compare(const Left& left, const Right& right)
			{
				return right > left;
			}
		};
		struct GreaterEqualOperation
		{
			template <typename Left, typename Right>
			static bool Compare(const Left& left, const Right& right)
			{
				return right >= left;
			}
		};

		template <typename T, typename Operation>
		class ComparisonMatcher
		{
		public:
			explicit ComparisonMatcher(const T& expected) : m_expected(expected) {}
			template <typename Actual>
			bool Matches(const Actual& actual) const
			{
				return Operation::Compare(m_expected, actual);
			}
		private:
			T m_expected;
		};

		template <typename MatcherType>
		class NegationMatcher
		{
		public:
			explicit NegationMatcher(const MatcherType& matcher) : m_matcher(matcher) {}
			template <typename T>
			bool Matches(const T& value) const { return !m_matcher.Matches(value); }
		private:
			MatcherType m_matcher;
		};

		struct NullMatcher
		{
			template <typename T>
			bool Matches(const T& value) const { return value == nullptr; }
		};
		struct NotNullMatcher
		{
			template <typename T>
			bool Matches(const T& value) const { return value != nullptr; }
		};

		class TextMatcher
		{
		public:
			enum Mode { kSubstring, kPrefix, kSuffix };
			TextMatcher(Mode mode, const char* p_text) : m_mode(mode)
			{
				CopyText(m_text, sizeof(m_text), p_text);
			}
			template <typename T>
			bool Matches(const T& value) const
			{
				const char* p_value = Text(value);
				const size_t value_length = std::strlen(p_value);
				const size_t expected_length = std::strlen(m_text);
				if (m_mode == kPrefix)
					return value_length >= expected_length &&
						std::strncmp(p_value, m_text, expected_length) == 0;
				if (m_mode == kSuffix)
					return value_length >= expected_length &&
						std::strcmp(p_value + value_length - expected_length, m_text) == 0;
				return std::strstr(p_value, m_text) != nullptr;
			}
		private:
			static const char* Text(const char* p_value)
			{
				return p_value ? p_value : "";
			}
			template <typename T>
			static const char* Text(const T& value) { return value.c_str(); }
			Mode m_mode;
			char m_text[KOTEK_DEF_TESTING_MOCK_TEXT_CAPACITY];
		};

		struct ReturnVoidAction
		{
			template <typename... Args>
			void operator()(const Args&...) const {}
		};
		template <typename T>
		class ReturnAction
		{
		public:
			explicit ReturnAction(const T& value) : m_value(value) {}
			template <typename... Args>
			T operator()(const Args&...) const { return m_value; }
		private:
			T m_value;
		};
		template <typename Function>
		class InvokeAction
		{
		public:
			explicit InvokeAction(const Function& function) : m_function(function) {}
			template <typename... Args>
			auto operator()(Args&... args) const
				-> decltype(std::declval<const Function&>()(args...))
			{
				return m_function(args...);
			}
		private:
			Function m_function;
		};
		template <typename First, typename Second>
		class DoAllAction
		{
		public:
			DoAllAction(const First& first, const Second& second) :
				m_first(first), m_second(second) {}
			template <typename... Args>
			auto operator()(Args&... args) const
				-> decltype(std::declval<const Second&>()(args...))
			{
				m_first(args...);
				return m_second(args...);
			}
		private:
			First m_first;
			Second m_second;
		};
		template <uint32_t Index, typename T>
		class SaveArgAction
		{
		public:
			explicit SaveArgAction(T* p_destination) : m_p_destination(p_destination) {}
			template <typename... Args>
			void operator()(Args&... args) const
			{
				std::tuple<Args&...> values(args...);
				*m_p_destination = std::get<Index>(values);
			}
		private:
			T* m_p_destination;
		};
		template <uint32_t Index, typename T>
		class SetArgPointeeAction
		{
		public:
			explicit SetArgPointeeAction(const T& value) : m_value(value) {}
			template <typename... Args>
			void operator()(Args&... args) const
			{
				std::tuple<Args&...> values(args...);
				*std::get<Index>(values) = m_value;
			}
		private:
			T m_value;
		};
	} // namespace internal

	static const internal::AnythingMatcher _ = {};

	template <typename T>
	internal::ComparisonMatcher<T, internal::EqualOperation> Eq(const T& value)
	{
		return internal::ComparisonMatcher<T, internal::EqualOperation>(value);
	}
	template <typename T>
	internal::ComparisonMatcher<T, internal::NotEqualOperation> Ne(const T& value)
	{
		return internal::ComparisonMatcher<T, internal::NotEqualOperation>(value);
	}
	template <typename T>
	internal::ComparisonMatcher<T, internal::LessOperation> Lt(const T& value)
	{
		return internal::ComparisonMatcher<T, internal::LessOperation>(value);
	}
	template <typename T>
	internal::ComparisonMatcher<T, internal::LessEqualOperation> Le(const T& value)
	{
		return internal::ComparisonMatcher<T, internal::LessEqualOperation>(value);
	}
	template <typename T>
	internal::ComparisonMatcher<T, internal::GreaterOperation> Gt(const T& value)
	{
		return internal::ComparisonMatcher<T, internal::GreaterOperation>(value);
	}
	template <typename T>
	internal::ComparisonMatcher<T, internal::GreaterEqualOperation> Ge(const T& value)
	{
		return internal::ComparisonMatcher<T, internal::GreaterEqualOperation>(value);
	}
	template <typename MatcherType>
	internal::NegationMatcher<MatcherType> Not(const MatcherType& matcher)
	{
		return internal::NegationMatcher<MatcherType>(matcher);
	}
	inline internal::NullMatcher IsNull() { return internal::NullMatcher(); }
	inline internal::NotNullMatcher NotNull() { return internal::NotNullMatcher(); }
	inline internal::TextMatcher HasSubstr(const char* p_text)
	{
		return internal::TextMatcher(internal::TextMatcher::kSubstring, p_text);
	}
	inline internal::TextMatcher StartsWith(const char* p_text)
	{
		return internal::TextMatcher(internal::TextMatcher::kPrefix, p_text);
	}
	inline internal::TextMatcher EndsWith(const char* p_text)
	{
		return internal::TextMatcher(internal::TextMatcher::kSuffix, p_text);
	}
	template <typename Value, typename MatcherType>
	bool MatchesValue(const Value& value, const MatcherType& matcher)
	{
		typedef typename std::decay<const Value>::type ValueType;
		return Matcher<ValueType>(matcher).Matches(value);
	}

	inline internal::ReturnVoidAction Return() { return internal::ReturnVoidAction(); }
	template <typename T>
	internal::ReturnAction<T> Return(const T& value)
	{
		return internal::ReturnAction<T>(value);
	}
	template <typename Function>
	internal::InvokeAction<Function> Invoke(const Function& function)
	{
		return internal::InvokeAction<Function>(function);
	}
	template <typename First, typename Second>
	internal::DoAllAction<First, Second> DoAll(
		const First& first, const Second& second)
	{
		return internal::DoAllAction<First, Second>(first, second);
	}
	template <typename First, typename Second, typename Third>
	internal::DoAllAction<First, internal::DoAllAction<Second, Third>> DoAll(
		const First& first, const Second& second, const Third& third)
	{
		return internal::DoAllAction<First, internal::DoAllAction<Second, Third>>(
			first, DoAll(second, third));
	}
	template <typename First, typename Second, typename Third, typename Fourth>
	internal::DoAllAction<First,
		internal::DoAllAction<Second, internal::DoAllAction<Third, Fourth>>>
		DoAll(const First& first, const Second& second, const Third& third,
			const Fourth& fourth)
	{
		return internal::DoAllAction<First,
			internal::DoAllAction<Second, internal::DoAllAction<Third, Fourth>>>(
			first, DoAll(second, third, fourth));
	}
	template <uint32_t Index, typename T>
	internal::SaveArgAction<Index, T> SaveArg(T* p_destination)
	{
		return internal::SaveArgAction<Index, T>(p_destination);
	}
	template <uint32_t Index, typename T>
	internal::SetArgPointeeAction<Index, T> SetArgPointee(const T& value)
	{
		return internal::SetArgPointeeAction<Index, T>(value);
	}

	struct Cardinality
	{
		Cardinality(uint32_t minimum, uint32_t maximum) : minimum(minimum),
			maximum(maximum) {}
		uint32_t minimum;
		uint32_t maximum;
	};
	inline Cardinality Exactly(uint32_t count) { return Cardinality(count, count); }
	inline Cardinality AtLeast(uint32_t count)
	{
		return Cardinality(count, 0xFFFFFFFFu);
	}
	inline Cardinality AtMost(uint32_t count) { return Cardinality(0, count); }
	inline Cardinality Between(uint32_t minimum, uint32_t maximum)
	{
		return Cardinality(minimum, maximum);
	}
	inline Cardinality AnyNumber() { return Cardinality(0, 0xFFFFFFFFu); }

	namespace internal
	{
		class ExpectationState
		{
		public:
			ExpectationState() : p_file(nullptr), line(0), calls(0), minimum(0),
				maximum(0xFFFFFFFFu), explicit_cardinality(false), repeated(false),
				retired(false), p_sequence(nullptr) {}
			~ExpectationState();
			void Finalize(uint32_t once_count)
			{
				if (explicit_cardinality)
					return;
				if (repeated)
				{
					minimum = once_count;
					maximum = 0xFFFFFFFFu;
				}
				else
				{
					minimum = once_count ? once_count : 1;
					maximum = minimum;
				}
			}
			bool MinimumSatisfied() const { return calls >= minimum; }
			bool Saturated() const { return calls >= maximum; }
			const char* p_file;
			uint32_t line;
			uint32_t calls;
			uint32_t minimum;
			uint32_t maximum;
			bool explicit_cardinality;
			bool repeated;
			bool retired;
			Sequence* p_sequence;
		};
	} // namespace internal

	class Sequence
	{
	public:
		Sequence() : m_count(0) {}
		~Sequence()
		{
			// Expectations can outlive an InSequence scope. Ordering is
			// enforced only while this object is alive; never leave a dangling
			// back-pointer behind. ExpectationState handles the reverse order.
			for (uint32_t i = 0; i < m_count; ++i)
				if (m_expectations[i] &&
					m_expectations[i]->p_sequence == this)
					m_expectations[i]->p_sequence = nullptr;
			m_count = 0;
		}
		void Add(internal::ExpectationState* p_expectation)
		{
			for (uint32_t i = 0; i < m_count; ++i)
				if (m_expectations[i] == p_expectation)
					return;
			if (m_count >= KOTEK_DEF_TESTING_MAX_SEQUENCE_EXPECTATIONS)
			{
				internal::RecordResult(TestPartResult::kNonFatalFailure,
					p_expectation->p_file, p_expectation->line,
					"sequence capacity exceeded", "");
				return;
			}
			m_expectations[m_count++] = p_expectation;
			p_expectation->p_sequence = this;
		}
		void Remove(internal::ExpectationState* p_expectation)
		{
			for (uint32_t i = 0; i < m_count; ++i)
			{
				if (m_expectations[i] != p_expectation)
					continue;
				for (uint32_t j = i + 1; j < m_count; ++j)
					m_expectations[j - 1] = m_expectations[j];
				--m_count;
				m_expectations[m_count] = nullptr;
				p_expectation->p_sequence = nullptr;
				return;
			}
		}
		bool IsReady(const internal::ExpectationState* p_candidate) const
		{
			for (uint32_t i = 0; i < m_count; ++i)
			{
				if (m_expectations[i] == p_candidate)
					return true;
				if (!m_expectations[i]->MinimumSatisfied())
					return false;
			}
			return true;
		}
	private:
		internal::ExpectationState* m_expectations[
			KOTEK_DEF_TESTING_MAX_SEQUENCE_EXPECTATIONS];
		uint32_t m_count;
	};

	inline internal::ExpectationState::~ExpectationState()
	{
		if (p_sequence)
			p_sequence->Remove(this);
	}

	class InSequence : public Sequence
	{
	public:
		InSequence() : m_p_previous(internal::ActiveSequence())
		{
			internal::SetActiveSequence(this);
		}
		~InSequence() { internal::SetActiveSequence(m_p_previous); }
	private:
		Sequence* m_p_previous;
	};

	namespace internal
	{
		template <typename Signature>
		class MockMethod;
		template <typename Signature>
		class MockSpec;

		template <typename R, typename... Args>
		class MockExpectation : public ExpectationState
		{
		public:
			typedef Action<R(Args...)> ActionType;
			MockExpectation() : once_count(0), has_repeated(false) {}
			std::tuple<Matcher<Args>...> matchers;
			ActionType once[KOTEK_DEF_TESTING_MAX_MOCK_ACTIONS];
			uint32_t once_count;
			ActionType repeated_action;
			bool has_repeated;
		};

		template <typename R, typename... Args>
		class MockDefault
		{
		public:
			typedef Action<R(Args...)> ActionType;
			MockDefault() : has_action(false) {}
			std::tuple<Matcher<Args>...> matchers;
			ActionType action;
			bool has_action;
		};

		template <typename R>
		struct MockActionInvoker
		{
			template <typename ActionType, typename Values, uint32_t... Indices>
			static R Call(const ActionType& action, const Values& values,
				IndexList<Indices...>)
			{
				return action.Invoke(std::get<Indices>(values)...);
			}
		};

		template <typename R, typename... Args>
		class MockMethod<R(Args...)>
		{
		public:
			typedef MockExpectation<R, Args...> ExpectationType;
			typedef MockDefault<R, Args...> DefaultType;
			typedef Action<R(Args...)> ActionType;
			typedef std::tuple<Args&...> ValuesType;

			MockMethod() : expectation_count(0), default_count(0) {}
			~MockMethod() { Verify(); }

			MockSpec<R(Args...)> Spec(const Matcher<Args>&... matchers)
			{
				return MockSpec<R(Args...)>(this,
					std::tuple<Matcher<Args>...>(matchers...));
			}

			void Bind(MockSpec<R(Args...)>& spec, const char* p_file, uint32_t line,
				bool expectation);
			void Times(MockSpec<R(Args...)>& spec, const Cardinality& cardinality)
			{
				ExpectationType* p = Expectation(spec);
				if (!p)
					return;
				p->minimum = cardinality.minimum;
				p->maximum = cardinality.maximum;
				p->explicit_cardinality = true;
			}
			template <typename Function>
			void WillOnce(MockSpec<R(Args...)>& spec, const Function& function)
			{
				ExpectationType* p = Expectation(spec);
				if (!p)
					return;
				if (p->once_count >= KOTEK_DEF_TESTING_MAX_MOCK_ACTIONS)
				{
					RecordResult(TestPartResult::kNonFatalFailure, p->p_file, p->line,
						"mock action capacity exceeded", "");
					return;
				}
				p->once[p->once_count++] = ActionType(function);
			}
			template <typename Function>
			void WillRepeatedly(MockSpec<R(Args...)>& spec, const Function& function)
			{
				ExpectationType* p = Expectation(spec);
				if (!p)
					return;
				p->repeated_action = ActionType(function);
				p->has_repeated = true;
				p->repeated = true;
			}
			template <typename Function>
			void WillByDefault(MockSpec<R(Args...)>& spec, const Function& function)
			{
				if (spec.default_index >= default_count)
					return;
				DefaultType& target = defaults[spec.default_index];
				target.action = ActionType(function);
				target.has_action = true;
			}
			void InSequenceFor(MockSpec<R(Args...)>& spec, Sequence& sequence)
			{
				ExpectationType* p = Expectation(spec);
				if (p)
					sequence.Add(p);
			}
			void RetiresOnSaturation(MockSpec<R(Args...)>& spec)
			{
				ExpectationType* p = Expectation(spec);
				if (p)
					p->retired = true;
			}

			R Invoke(Args... args)
			{
				FinalizeAll();
				ValuesType values(args...);
				const ActionType* p_default = FindDefault(values);
				int selected = -1;
				int saturated = -1;
				for (uint32_t i = expectation_count; i > 0; --i)
				{
					ExpectationType& candidate = expectations[i - 1];
					if (!Matches(candidate.matchers, values))
						continue;
					if (saturated < 0)
						saturated = static_cast<int>(i - 1);
					if (candidate.retired && candidate.Saturated())
						continue;
					if (candidate.p_sequence && !candidate.p_sequence->IsReady(&candidate))
					{
						RecordResult(TestPartResult::kNonFatalFailure, candidate.p_file,
							candidate.line, "mock call is out of sequence", "");
						return p_default
							? MockActionInvoker<R>::Call(*p_default, values,
								typename MakeIndices<sizeof...(Args)>::Type())
							: DefaultValue<R>::Get();
					}
					if (!candidate.Saturated())
					{
						selected = static_cast<int>(i - 1);
						break;
					}
				}
				if (selected < 0)
					selected = saturated;
				if (selected < 0)
				{
					if (expectation_count)
						RecordResult(TestPartResult::kNonFatalFailure, __FILE__, __LINE__,
							"unexpected mock call or matcher mismatch", "");
					return p_default
						? MockActionInvoker<R>::Call(*p_default, values,
							typename MakeIndices<sizeof...(Args)>::Type())
						: DefaultValue<R>::Get();
				}

				ExpectationType& expectation = expectations[selected];
				++expectation.calls;
				if (expectation.calls > expectation.maximum)
					RecordResult(TestPartResult::kNonFatalFailure, expectation.p_file,
						expectation.line, "mock call exceeds cardinality", "");
				const ActionType* p_action = nullptr;
				const uint32_t action_index = expectation.calls - 1;
				if (action_index < expectation.once_count)
					p_action = &expectation.once[action_index];
				else if (expectation.has_repeated)
					p_action = &expectation.repeated_action;
				if (!p_action)
					p_action = p_default;
				return p_action
					? MockActionInvoker<R>::Call(*p_action, values,
						typename MakeIndices<sizeof...(Args)>::Type())
					: DefaultValue<R>::Get();
			}

			void Verify()
			{
				FinalizeAll();
				for (uint32_t i = 0; i < expectation_count; ++i)
				{
					ExpectationType& expectation = expectations[i];
					if (expectation.calls < expectation.minimum ||
						expectation.calls > expectation.maximum)
						RecordResult(TestPartResult::kNonFatalFailure, expectation.p_file,
							expectation.line, "mock expectation was not satisfied", "");
				}
			}

		private:
			template <typename Matchers, typename Values>
			static bool Matches(const Matchers& matchers, const Values& values)
			{
				return TupleMatcher<sizeof...(Args)>::Match(matchers, values);
			}
			void FinalizeAll()
			{
				for (uint32_t i = 0; i < expectation_count; ++i)
					expectations[i].Finalize(expectations[i].once_count);
			}
			ExpectationType* Expectation(MockSpec<R(Args...)>& spec);
			const ActionType* FindDefault(const ValuesType& values)
			{
				for (uint32_t i = default_count; i > 0; --i)
				{
					DefaultType& candidate = defaults[i - 1];
					if (candidate.has_action && Matches(candidate.matchers, values))
						return &candidate.action;
				}
				return nullptr;
			}

			ExpectationType expectations[KOTEK_DEF_TESTING_MAX_MOCK_EXPECTATIONS];
			DefaultType defaults[KOTEK_DEF_TESTING_MAX_MOCK_DEFAULTS];
			uint32_t expectation_count;
			uint32_t default_count;
			friend class MockSpec<R(Args...)>;
		};

		template <typename R, typename... Args>
		class MockSpec<R(Args...)>
		{
		public:
			MockSpec() : p_method(nullptr), expectation_index(0xFFFFFFFFu),
				default_index(0xFFFFFFFFu) {}
			MockSpec(MockMethod<R(Args...)>* p_method,
				const std::tuple<Matcher<Args>...>& matchers) :
				p_method(p_method), matchers(matchers),
				expectation_index(0xFFFFFFFFu), default_index(0xFFFFFFFFu) {}
			MockSpec& Times(const Cardinality& cardinality)
			{
				if (p_method)
					p_method->Times(*this, cardinality);
				return *this;
			}
			MockSpec& Times(uint32_t count) { return Times(Exactly(count)); }
			template <typename Function>
			MockSpec& WillOnce(const Function& function)
			{
				if (p_method)
					p_method->WillOnce(*this, function);
				return *this;
			}
			template <typename Function>
			MockSpec& WillRepeatedly(const Function& function)
			{
				if (p_method)
					p_method->WillRepeatedly(*this, function);
				return *this;
			}
			template <typename Function>
			MockSpec& WillByDefault(const Function& function)
			{
				if (p_method)
					p_method->WillByDefault(*this, function);
				return *this;
			}
			MockSpec& InSequence(Sequence& sequence)
			{
				if (p_method)
					p_method->InSequenceFor(*this, sequence);
				return *this;
			}
			MockSpec& RetiresOnSaturation()
			{
				if (p_method)
					p_method->RetiresOnSaturation(*this);
				return *this;
			}
			void Bind(const char* p_file, uint32_t line, bool expectation)
			{
				if (p_method)
					p_method->Bind(*this, p_file, line, expectation);
			}

		private:
			MockMethod<R(Args...)>* p_method;
			std::tuple<Matcher<Args>...> matchers;
			uint32_t expectation_index;
			uint32_t default_index;
			friend class MockMethod<R(Args...)>;
		};

		template <typename R, typename... Args>
		void MockMethod<R(Args...)>::Bind(MockSpec<R(Args...)>& spec,
			const char* p_file, uint32_t line, bool expectation)
		{
			if (expectation)
			{
				if (expectation_count >= KOTEK_DEF_TESTING_MAX_MOCK_EXPECTATIONS)
				{
					RecordResult(TestPartResult::kNonFatalFailure, p_file, line,
						"mock expectation capacity exceeded", "");
					return;
				}
				spec.expectation_index = expectation_count;
				ExpectationType& target = expectations[expectation_count++];
				target.matchers = spec.matchers;
				target.p_file = p_file;
				target.line = line;
				if (ActiveSequence())
					ActiveSequence()->Add(&target);
			}
			else
			{
				if (default_count >= KOTEK_DEF_TESTING_MAX_MOCK_DEFAULTS)
				{
					RecordResult(TestPartResult::kNonFatalFailure, p_file, line,
						"mock default capacity exceeded", "");
					return;
				}
				spec.default_index = default_count;
				defaults[default_count++].matchers = spec.matchers;
			}
		}

		template <typename R, typename... Args>
		MockExpectation<R, Args...>* MockMethod<R(Args...)>::Expectation(
			MockSpec<R(Args...)>& spec)
		{
			return spec.expectation_index < expectation_count
				? &expectations[spec.expectation_index]
				: nullptr;
		}

		template <typename Signature>
		MockSpec<Signature> SetMockSpecMode(MockSpec<Signature> spec,
			const char* p_file, uint32_t line, bool expectation)
		{
			spec.Bind(p_file, line, expectation);
			return spec;
		}
	} // namespace internal
} // namespace testing

#define KTK_MOCK_CAT_INNER_(left, right) left##right
#define KTK_MOCK_CAT_(left, right) KTK_MOCK_CAT_INNER_(left, right)
#define KTK_MOCK_UNPAREN_(...) __VA_ARGS__
#define KTK_MOCK_EXPAND_ARGS_(...) __VA_ARGS__
#define KTK_MOCK_TRIGGER_(...) ,
#define KTK_MOCK_ARG16_(_0, _1, _2, _3, _4, _5, _6, _7, _8, _9, _10, _11, _12, _13, _14, _15, ...) _15
#define KTK_MOCK_HAS_COMMA_(...) \
	KTK_MOCK_EXPAND_ARGS_(KTK_MOCK_ARG16_(__VA_ARGS__, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 0, 0))
#define KTK_MOCK_PASTE5_(_0, _1, _2, _3, _4) _0##_1##_2##_3##_4
#define KTK_MOCK_IS_EMPTY_CASE_0001 ,
#define KTK_MOCK_IS_EMPTY_I_(_0, _1, _2, _3) \
	KTK_MOCK_HAS_COMMA_(KTK_MOCK_PASTE5_(KTK_MOCK_IS_EMPTY_CASE_, _0, _1, _2, _3))
#define KTK_MOCK_IS_EMPTY_(...) \
	KTK_MOCK_IS_EMPTY_I_(KTK_MOCK_HAS_COMMA_(__VA_ARGS__), \
		KTK_MOCK_HAS_COMMA_(KTK_MOCK_TRIGGER_ __VA_ARGS__), \
		KTK_MOCK_HAS_COMMA_(__VA_ARGS__()), \
		KTK_MOCK_HAS_COMMA_(KTK_MOCK_TRIGGER_ __VA_ARGS__()))
#define KTK_MOCK_NARG_(...) \
	KTK_MOCK_EXPAND_ARGS_(KTK_MOCK_NARG_I_(__VA_ARGS__, 8, 7, 6, 5, 4, 3, 2, 1, 0))
#define KTK_MOCK_NARG_I_(_1, _2, _3, _4, _5, _6, _7, _8, N, ...) N
#define KTK_MOCK_ARITY_I_0(count) count
#define KTK_MOCK_ARITY_I_1(count) 0
#define KTK_MOCK_ARITY_(empty, count) KTK_MOCK_CAT_(KTK_MOCK_ARITY_I_, empty)(count)

#define KTK_MOCK_SPEC_0()
#define KTK_MOCK_SPEC_1(a) a
#define KTK_MOCK_SPEC_2(a, b) a b
#define KTK_MOCK_SPEC_3(a, b, c) a b c
#define KTK_MOCK_SPEC_4(a, b, c, d) a b c d
#define KTK_MOCK_SPECS_(specs) \
	KTK_MOCK_CAT_(KTK_MOCK_SPEC_, \
		KTK_MOCK_ARITY_(KTK_MOCK_IS_EMPTY_ specs, KTK_MOCK_NARG_ specs)) specs

#define KTK_MOCK_METHOD_0(return_type, name, args, specs)                     \
	mutable ::testing::internal::MockMethod<return_type()> ktk_mock_##name##_method; \
	return_type name() KTK_MOCK_SPECS_(specs)                                 \
	{ return ktk_mock_##name##_method.Invoke(); }                                 \
	::testing::internal::MockSpec<return_type()> ktk_mock_##name()                \
	{ return ktk_mock_##name##_method.Spec(); }

#define KTK_MOCK_EXPAND_(macro, arguments) macro arguments
#define KTK_MOCK_METHOD_1(return_type, name, args, specs)                     \
	KTK_MOCK_EXPAND_(KTK_MOCK_METHOD_1_I_,                                 \
		(return_type, name, KTK_MOCK_UNPAREN_ args, specs))
#define KTK_MOCK_METHOD_1_I_(return_type, name, a0, specs)                    \
	mutable ::testing::internal::MockMethod<return_type(a0)> ktk_mock_##name##_method; \
	return_type name(a0 value0) KTK_MOCK_SPECS_(specs)                        \
	{ return ktk_mock_##name##_method.Invoke(value0); }                           \
	::testing::internal::MockSpec<return_type(a0)> ktk_mock_##name(               \
		const ::testing::Matcher<a0>& matcher0)                                \
	{ return ktk_mock_##name##_method.Spec(matcher0); }

#define KTK_MOCK_METHOD_2(return_type, name, args, specs)                     \
	KTK_MOCK_EXPAND_(KTK_MOCK_METHOD_2_I_,                                 \
		(return_type, name, KTK_MOCK_UNPAREN_ args, specs))
#define KTK_MOCK_METHOD_2_I_(return_type, name, a0, a1, specs)                \
	mutable ::testing::internal::MockMethod<return_type(a0, a1)> ktk_mock_##name##_method; \
	return_type name(a0 value0, a1 value1) KTK_MOCK_SPECS_(specs)             \
	{ return ktk_mock_##name##_method.Invoke(value0, value1); }                   \
	::testing::internal::MockSpec<return_type(a0, a1)> ktk_mock_##name(           \
		const ::testing::Matcher<a0>& matcher0,                                \
		const ::testing::Matcher<a1>& matcher1)                                \
	{ return ktk_mock_##name##_method.Spec(matcher0, matcher1); }

#define KTK_MOCK_METHOD_3(return_type, name, args, specs)                     \
	KTK_MOCK_EXPAND_(KTK_MOCK_METHOD_3_I_,                                 \
		(return_type, name, KTK_MOCK_UNPAREN_ args, specs))
#define KTK_MOCK_METHOD_3_I_(return_type, name, a0, a1, a2, specs)            \
	mutable ::testing::internal::MockMethod<return_type(a0, a1, a2)> ktk_mock_##name##_method; \
	return_type name(a0 value0, a1 value1, a2 value2) KTK_MOCK_SPECS_(specs)  \
	{ return ktk_mock_##name##_method.Invoke(value0, value1, value2); }           \
	::testing::internal::MockSpec<return_type(a0, a1, a2)> ktk_mock_##name(       \
		const ::testing::Matcher<a0>& matcher0,                                \
		const ::testing::Matcher<a1>& matcher1,                                \
		const ::testing::Matcher<a2>& matcher2)                                \
	{ return ktk_mock_##name##_method.Spec(matcher0, matcher1, matcher2); }

#define KTK_MOCK_METHOD_4(return_type, name, args, specs)                     \
	KTK_MOCK_EXPAND_(KTK_MOCK_METHOD_4_I_,                                 \
		(return_type, name, KTK_MOCK_UNPAREN_ args, specs))
#define KTK_MOCK_METHOD_4_I_(return_type, name, a0, a1, a2, a3, specs)        \
	mutable ::testing::internal::MockMethod<return_type(a0, a1, a2, a3)> ktk_mock_##name##_method; \
	return_type name(a0 value0, a1 value1, a2 value2, a3 value3)               \
		KTK_MOCK_SPECS_(specs)                                                \
	{ return ktk_mock_##name##_method.Invoke(value0, value1, value2, value3); }   \
	::testing::internal::MockSpec<return_type(a0, a1, a2, a3)> ktk_mock_##name(   \
		const ::testing::Matcher<a0>& matcher0,                                \
		const ::testing::Matcher<a1>& matcher1,                                \
		const ::testing::Matcher<a2>& matcher2,                                \
		const ::testing::Matcher<a3>& matcher3)                                \
	{ return ktk_mock_##name##_method.Spec(matcher0, matcher1, matcher2, matcher3); }

#define MOCK_METHOD(return_type, name, args, specs)                            \
	KTK_MOCK_CAT_(KTK_MOCK_METHOD_,                                        \
		KTK_MOCK_ARITY_(KTK_MOCK_IS_EMPTY_ args, KTK_MOCK_NARG_ args))(    \
		return_type, name, args, specs)

#define EXPECT_CALL(object, call)                                              \
	::testing::internal::SetMockSpecMode((object).ktk_mock_##call, __FILE__,       \
		__LINE__, true)
#define ON_CALL(object, call)                                                  \
	::testing::internal::SetMockSpecMode((object).ktk_mock_##call, __FILE__,       \
		__LINE__, false)
#define EXPECT_THAT(value, matcher)                                            \
	KTK_TEST_EXPECT_(::testing::MatchesValue((value), (matcher)),              \
		"EXPECT_THAT(" #value ", " #matcher ")")
#define ASSERT_THAT(value, matcher)                                            \
	KTK_TEST_ASSERT_(::testing::MatchesValue((value), (matcher)),              \
		"ASSERT_THAT(" #value ", " #matcher ")")
