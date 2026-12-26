#pragma once

#include <initializer_list>
#include <tuple>
#include <type_traits>

#define KOTEK_DEF_TESTING_MAX_PARAMETERS 32

namespace testing
{
	namespace internal
	{
		template <typename T>
		class ParamGenerator
		{
		public:
			ParamGenerator() : m_count(0) {}
			ParamGenerator(std::initializer_list<T> values) : m_count(0)
			{
				for (const T& value : values)
					Add(value);
			}

			void Add(const T& value)
			{
				if (m_count < KOTEK_DEF_TESTING_MAX_PARAMETERS)
					m_values[m_count] = value;
				if (m_count <= KOTEK_DEF_TESTING_MAX_PARAMETERS)
					++m_count;
			}
			void SetOverflow() { m_count = KOTEK_DEF_TESTING_MAX_PARAMETERS + 1; }
			uint32_t size() const { return m_count; }
			const T* get(uint32_t index) const
			{
				return index < m_count && index < KOTEK_DEF_TESTING_MAX_PARAMETERS
					? &m_values[index]
					: nullptr;
			}

		private:
			T m_values[KOTEK_DEF_TESTING_MAX_PARAMETERS];
			uint32_t m_count;
		};

		template <typename... Args>
		ParamGenerator<typename std::common_type<Args...>::type> Values(
			const Args&... args)
		{
			typedef typename std::common_type<Args...>::type T;
			return ParamGenerator<T>({args...});
		}

		template <typename Container>
		ParamGenerator<typename Container::value_type> ValuesIn(
			const Container& container)
		{
			ParamGenerator<typename Container::value_type> result;
			for (const auto& value : container)
				result.Add(value);
			return result;
		}

		template <typename T>
		ParamGenerator<T> Range(T begin, T end, T step)
		{
			ParamGenerator<T> result;
			if (step == 0)
				return result;
			if (step > 0)
			{
				for (T value = begin; value < end; value += step)
					result.Add(value);
			}
			else
			{
				for (T value = begin; value > end; value += step)
					result.Add(value);
			}
			return result;
		}

		inline ParamGenerator<bool> Bool() { return Values(false, true); }

		template <typename First, typename Second>
		ParamGenerator<std::tuple<First, Second>> Combine(
			const ParamGenerator<First>& first,
			const ParamGenerator<Second>& second)
		{
			ParamGenerator<std::tuple<First, Second>> result;
			if (first.size() > KOTEK_DEF_TESTING_MAX_PARAMETERS ||
				second.size() > KOTEK_DEF_TESTING_MAX_PARAMETERS ||
				(first.size() != 0 && second.size() >
					KOTEK_DEF_TESTING_MAX_PARAMETERS / first.size()))
			{
				result.SetOverflow();
				return result;
			}
			for (uint32_t i = 0; i < first.size(); ++i)
			{
				const First* p_first = first.get(i);
				if (!p_first)
				{
					result.SetOverflow();
					return result;
				}
				for (uint32_t j = 0; j < second.size(); ++j)
				{
					const Second* p_second = second.get(j);
					if (!p_second)
					{
						result.SetOverflow();
						return result;
					}
					result.Add(std::tuple<First, Second>(*p_first, *p_second));
				}
			}
			return result;
		}
	} // namespace internal

	using internal::Bool;
	using internal::Combine;
	using internal::Range;
	using internal::Values;
	using internal::ValuesIn;
} // namespace testing

#define TEST_P(suite_name, test_name)                                          \
	class suite_name##_##test_name##_Test : public suite_name                  \
	{                                                                         \
	public:                                                                   \
		static void Run()                                                      \
		{                                                                     \
			suite_name##_##test_name##_Test instance;                           \
			instance.SetUp();                                                   \
			instance.TestBody();                                                \
			instance.TearDown();                                                \
		}                                                                     \
		void TestBody();                                                       \
	};                                                                        \
	KTK_TEST_DESCRIPTOR_EX_(suite_name##_##test_name##_desc,                  \
		&suite_name##_##test_name##_Test::Run, suite_name, test_name, nullptr, \
		::testing::internal::kTestDescriptorParameterized, nullptr, nullptr);   \
	void suite_name##_##test_name##_Test::TestBody()

#define INSTANTIATE_TEST_SUITE_P(prefix, suite_name, ...)                     \
	class prefix##_##suite_name##_Instantiation                               \
	{                                                                         \
	public:                                                                   \
		typedef suite_name::ParamType ParamType;                               \
		static const ::testing::internal::ParamGenerator<ParamType>& Generator() \
		{                                                                     \
			static const ::testing::internal::ParamGenerator<ParamType> value =  \
				__VA_ARGS__;                                                   \
			return value;                                                      \
		}                                                                     \
		static uint32_t Count() { return Generator().size(); }                 \
		static const void* Get(uint32_t index) { return Generator().get(index); } \
	};                                                                        \
	KTK_TEST_DESCRIPTOR_EX_(prefix##_##suite_name##_desc, nullptr, suite_name, \
		prefix, #prefix, ::testing::internal::kTestDescriptorInstantiation,     \
		&prefix##_##suite_name##_Instantiation::Get,                           \
		&prefix##_##suite_name##_Instantiation::Count)

#define INSTANTIATE_TEST_CASE_P(prefix, suite_name, ...)                     \
	INSTANTIATE_TEST_SUITE_P(prefix, suite_name, __VA_ARGS__)
