#pragma once

// Minimal v120 test harness for kotek's static-only suites. TEST/TEST_F
// registration uses read-only linker sections: no dynamic allocation, mutable
// globals, static constructors, exceptions or compiler STL containers.
// Assertions are fail-fast and write a precise source location to stderr.

#include <cmath>
#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <stdint.h>
#include <windows.h>

namespace testing
{
	class Test
	{
	public:
		virtual ~Test() {}
		virtual void SetUp() {}
		virtual void TearDown() {}
	};

	struct ktkLegacyTestDesc
	{
		void (*p_run)(void);
		const char* p_suite;
		const char* p_name;
		const char* p_file;
		uint32_t line;
	};

	extern const ktkLegacyTestDesc ktk_legacy_test_begin;
	extern const ktkLegacyTestDesc ktk_legacy_test_end;

	// Only the engine runner TU emits sentinels. Per-test-TU sentinels make
	// linker padding between contributions misalign descriptor iteration.
	// Offline projects also disable incremental linking, whose reserved section
	// padding is not a multiple of the descriptor size.
#if defined(KOTEK_LEGACY_TEST_SENTINELS)
#pragma section(".ktk_test$a", read)
	__declspec(allocate(".ktk_test$a")) const ktkLegacyTestDesc
		ktk_legacy_test_begin = {nullptr, nullptr, nullptr, nullptr, 0};
#pragma section(".ktk_test$z", read)
	__declspec(allocate(".ktk_test$z")) const ktkLegacyTestDesc
		ktk_legacy_test_end = {nullptr, nullptr, nullptr, nullptr, 0};
#endif
#pragma section(".ktk_test$raw", read)

#ifndef KTK_LEGACY_TEST_MAX_COUNT
	#define KTK_LEGACY_TEST_MAX_COUNT 512
#endif

	inline bool ktkIsExecutablePointer(const void* p_address)
	{
		MEMORY_BASIC_INFORMATION info = {};
		return p_address &&
			VirtualQuery(p_address, &info, sizeof(info)) == sizeof(info) &&
			info.State == MEM_COMMIT && (info.Protect & 0xF0u) != 0;
	}

	inline bool ktkIsReadablePointer(const void* p_address)
	{
		MEMORY_BASIC_INFORMATION info = {};
		return p_address &&
			VirtualQuery(p_address, &info, sizeof(info)) == sizeof(info) &&
			info.State == MEM_COMMIT && (info.Protect & 0xEEu) != 0;
	}

	inline bool ktkIsTestDescriptor(const ktkLegacyTestDesc& test)
	{
		// Linker padding can make a read-only string look like a function
		// pointer. Validate all fields before printing or calling anything.
		return ktkIsExecutablePointer(test.p_run) &&
			ktkIsReadablePointer(test.p_suite) &&
			ktkIsReadablePointer(test.p_name) &&
			ktkIsReadablePointer(test.p_file);
	}

	inline int RunAllTests()
	{
		const ktkLegacyTestDesc* tests[KTK_LEGACY_TEST_MAX_COUNT];
		const uint8_t* p_current = reinterpret_cast<const uint8_t*>(
			&ktk_legacy_test_begin + 1);
		const uint8_t* const p_end = reinterpret_cast<const uint8_t*>(
			&ktk_legacy_test_end);
		uint32_t count = 0;
		while (p_current + sizeof(ktkLegacyTestDesc) <= p_end)
		{
			const ktkLegacyTestDesc& candidate =
				*reinterpret_cast<const ktkLegacyTestDesc*>(p_current);
			if (ktkIsTestDescriptor(candidate))
			{
				if (count >= KTK_LEGACY_TEST_MAX_COUNT)
				{
					std::fprintf(stderr, "[legacy tests]: capacity exceeded\n");
					return 1;
				}
				tests[count++] = &candidate;
			}
			p_current += sizeof(void*);
		}

		uint32_t executed = 0;
		for (uint32_t index = 0; index < count; ++index)
		{
			const ktkLegacyTestDesc* const p_test = tests[index];
			std::fprintf(stderr, "[ RUN      ] %s.%s\n",
				p_test->p_suite, p_test->p_name);
			p_test->p_run();
			++executed;
		}
		std::fprintf(stderr, "[legacy tests]: %u passed\n", executed);
		return 0;
	}

	inline void InitGoogleTest(int*, char**) {}
	inline void InitGoogleTest(int*, wchar_t**) {}

	class ktkLegacyCheck
	{
	public:
		ktkLegacyCheck(bool passed, const char* p_expression,
			const char* p_file, uint32_t line) :
			m_passed{passed}, m_p_expression{p_expression},
			m_p_file{p_file}, m_line{line}
		{
		}

		~ktkLegacyCheck()
		{
			if (this->m_passed)
				return;
			std::fprintf(stderr, "[legacy test failure] %s:%u: %s\n",
				this->m_p_file, this->m_line, this->m_p_expression);
			std::exit(1);
		}

		template <typename T>
		ktkLegacyCheck& operator<<(const T&)
		{
			return *this;
		}

		operator void() const {}

	private:
		bool m_passed;
		const char* m_p_expression;
		const char* m_p_file;
		uint32_t m_line;
	};

	class TestInfo
	{
	public:
		const char* name() const { return "legacy"; }
	};

	class UnitTest
	{
	public:
		static UnitTest* GetInstance();
		const TestInfo* current_test_info() const { return &this->m_info; }
	private:
		TestInfo m_info;
	};

	// Read-only storage is the documented exception to mutable static state.
	static const UnitTest ktk_legacy_unit_test_instance = {};
	inline UnitTest* UnitTest::GetInstance()
	{
		return const_cast<UnitTest*>(&ktk_legacy_unit_test_instance);
	}
}

#define KTK_LEGACY_TEST_CHECK(passed, expression) \
	::testing::ktkLegacyCheck((passed), (expression), __FILE__, __LINE__)
#define EXPECT_TRUE(value) KTK_LEGACY_TEST_CHECK(!!(value), "EXPECT_TRUE(" #value ")")
#define ASSERT_TRUE(value) EXPECT_TRUE(value)
#define EXPECT_FALSE(value) KTK_LEGACY_TEST_CHECK(!(value), "EXPECT_FALSE(" #value ")")
#define ASSERT_FALSE(value) EXPECT_FALSE(value)
#define EXPECT_EQ(a, b) KTK_LEGACY_TEST_CHECK((a) == (b), "EXPECT_EQ(" #a ", " #b ")")
#define ASSERT_EQ(a, b) EXPECT_EQ(a, b)
#define EXPECT_NE(a, b) KTK_LEGACY_TEST_CHECK((a) != (b), "EXPECT_NE(" #a ", " #b ")")
#define ASSERT_NE(a, b) EXPECT_NE(a, b)
#define EXPECT_LT(a, b) KTK_LEGACY_TEST_CHECK((a) < (b), "EXPECT_LT(" #a ", " #b ")")
#define ASSERT_LT(a, b) EXPECT_LT(a, b)
#define EXPECT_LE(a, b) KTK_LEGACY_TEST_CHECK((a) <= (b), "EXPECT_LE(" #a ", " #b ")")
#define ASSERT_LE(a, b) EXPECT_LE(a, b)
#define EXPECT_GT(a, b) KTK_LEGACY_TEST_CHECK((a) > (b), "EXPECT_GT(" #a ", " #b ")")
#define ASSERT_GT(a, b) EXPECT_GT(a, b)
#define EXPECT_GE(a, b) KTK_LEGACY_TEST_CHECK((a) >= (b), "EXPECT_GE(" #a ", " #b ")")
#define ASSERT_GE(a, b) EXPECT_GE(a, b)
#define EXPECT_STREQ(a, b) KTK_LEGACY_TEST_CHECK( \
	((a) && (b) && std::strcmp((a), (b)) == 0), "EXPECT_STREQ(" #a ", " #b ")")
#define ASSERT_STREQ(a, b) EXPECT_STREQ(a, b)
#define EXPECT_STRNE(a, b) KTK_LEGACY_TEST_CHECK( \
	(!(a) || !(b) || std::strcmp((a), (b)) != 0), "EXPECT_STRNE(" #a ", " #b ")")
#define ASSERT_STRNE(a, b) EXPECT_STRNE(a, b)
#define EXPECT_FLOAT_EQ(a, b) KTK_LEGACY_TEST_CHECK( \
	(std::fabs(static_cast<double>(a) - static_cast<double>(b)) <= 0.00001), \
		"EXPECT_FLOAT_EQ")
#define ASSERT_FLOAT_EQ(a, b) EXPECT_FLOAT_EQ(a, b)
#define EXPECT_DOUBLE_EQ(a, b) KTK_LEGACY_TEST_CHECK( \
	(std::fabs(static_cast<double>(a) - static_cast<double>(b)) <= 0.000000001), \
		"EXPECT_DOUBLE_EQ")
#define ASSERT_DOUBLE_EQ(a, b) EXPECT_DOUBLE_EQ(a, b)
#define EXPECT_NEAR(a, b, tolerance) KTK_LEGACY_TEST_CHECK( \
	(std::fabs(static_cast<double>(a) - static_cast<double>(b)) <= \
		static_cast<double>(tolerance)), "EXPECT_NEAR")
#define ASSERT_NEAR(a, b, tolerance) EXPECT_NEAR(a, b, tolerance)
#define FAIL() KTK_LEGACY_TEST_CHECK(false, "FAIL()")
#define SUCCEED() ((void)0)
#define SCOPED_TRACE(value) ((void)(value))
#define GTEST_SKIP() if (true) return; else KTK_LEGACY_TEST_CHECK(true, "GTEST_SKIP")
#define RUN_ALL_TESTS() ::testing::RunAllTests()

#define TEST(suite, name) \
	static void suite##_##name(void); \
	__declspec(allocate(".ktk_test$raw")) extern const ::testing::ktkLegacyTestDesc \
		suite##_##name##_desc = {&suite##_##name, #suite, #name, __FILE__, __LINE__}; \
	static void suite##_##name(void)

#define TEST_F(fixture, name) \
	class fixture##_##name : public fixture \
	{ \
	public: \
		void TestBody(); \
		static void Run(fixture##_##name* p_test) \
		{ \
			p_test->SetUp(); \
			p_test->TestBody(); \
			p_test->TearDown(); \
		} \
	}; \
	static void fixture##_##name##_run(void) \
	{ \
		fixture##_##name instance; \
		fixture##_##name::Run(&instance); \
	} \
	__declspec(allocate(".ktk_test$raw")) extern const ::testing::ktkLegacyTestDesc \
		fixture##_##name##_desc = {&fixture##_##name##_run, #fixture, #name, \
		__FILE__, __LINE__}; \
	void fixture##_##name::TestBody(void)
