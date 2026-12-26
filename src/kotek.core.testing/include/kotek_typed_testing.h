#pragma once

#include <typeinfo>

namespace testing
{
	namespace internal
	{
		template <typename... Types>
		struct TypeList;

		template <typename Head, typename... Tail>
		struct TypeList<Head, Tail...>
		{
			typedef Head HeadType;
			typedef TypeList<Tail...> TailType;
		};
		template <>
		struct TypeList<>
		{
		};

		template <typename List>
		struct TypeListSize;
		template <typename Head, typename... Tail>
		struct TypeListSize<TypeList<Head, Tail...>>
		{
			static uint32_t Value() { return 1u + TypeListSize<TypeList<Tail...>>::Value(); }
		};
		template <>
		struct TypeListSize<TypeList<>>
		{
			static uint32_t Value() { return 0u; }
		};

		template <typename List>
		struct TypeNameAt;
		template <typename Head, typename... Tail>
		struct TypeNameAt<TypeList<Head, Tail...>>
		{
			static const void* Get(uint32_t index)
			{
				return index == 0 ? static_cast<const void*>(typeid(Head).name())
					: TypeNameAt<TypeList<Tail...>>::Get(index - 1);
			}
		};
		template <>
		struct TypeNameAt<TypeList<>>
		{
			static const void* Get(uint32_t) { return nullptr; }
		};

		template <typename List, template <typename> class TestClass, uint32_t Index>
		struct TypedDispatch
		{
			static void Run(uint32_t index)
			{
				if (index == Index)
					TestClass<typename List::HeadType>::RunType();
				else
					TypedDispatch<typename List::TailType, TestClass, Index + 1>::Run(
						index);
			}
		};

		template <template <typename> class TestClass, uint32_t Index>
		struct TypedDispatch<TypeList<>, TestClass, Index>
		{
			static void Run(uint32_t) {}
		};
	} // namespace internal

	template <typename... TypeParameters>
	using Types = internal::TypeList<TypeParameters...>;
} // namespace testing

#define TYPED_TEST_SUITE(suite_name, ...)                                     \
	typedef __VA_ARGS__ suite_name##_Types

#define TYPED_TEST(suite_name, test_name)                                     \
	template <typename ktk_test_TypeParam_>                                      \
	class suite_name##_##test_name##_Test : public suite_name<ktk_test_TypeParam_> \
	{                                                                         \
	public:                                                                   \
		typedef ktk_test_TypeParam_ TypeParam;                                    \
		static void RunType()                                                  \
		{                                                                     \
			suite_name##_##test_name##_Test instance;                           \
			instance.SetUp();                                                   \
			instance.TestBody();                                                \
			instance.TearDown();                                                \
		}                                                                     \
		void TestBody();                                                       \
	};                                                                        \
	class suite_name##_##test_name##_Runner                                   \
	{                                                                         \
	public:                                                                   \
		static void Run()                                                      \
		{                                                                     \
			::testing::internal::TypedDispatch<suite_name##_Types,             \
				suite_name##_##test_name##_Test, 0>::Run(                       \
				::testing::internal::CurrentParameterIndex());                 \
		}                                                                     \
	};                                                                        \
	KTK_TEST_DESCRIPTOR_EX_(suite_name##_##test_name##_desc,                  \
		&suite_name##_##test_name##_Runner::Run, suite_name, test_name,        \
		nullptr, ::testing::internal::kTestDescriptorTyped,                    \
		&::testing::internal::TypeNameAt<suite_name##_Types>::Get,             \
		&::testing::internal::TypeListSize<suite_name##_Types>::Value);        \
	template <typename ktk_test_TypeParam_>                                      \
	void suite_name##_##test_name##_Test<ktk_test_TypeParam_>::TestBody()

#define TYPED_TEST_CASE(suite_name, ...) TYPED_TEST_SUITE(suite_name, __VA_ARGS__)
