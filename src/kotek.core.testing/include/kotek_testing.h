#pragma once

// kotek.core.testing — bounded native test surface.
// Registration is read-only linker data: no registering constructors, heap
// allocation, STL containers or framework-owned objects at process shutdown.

#include <cmath>
#include <cstdarg>
#include <cstddef>
#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <stdint.h>

#define KOTEK_DEF_TESTING_MAX_TESTS 2048
#define KOTEK_DEF_TESTING_MESSAGE_CAPACITY 768
#define KOTEK_DEF_TESTING_FILTER_CAPACITY 256
#define KOTEK_DEF_TESTING_DESCRIPTOR_MAGIC 0xD15EA5E0C0FFEE42ULL

namespace testing
{
	namespace internal
	{
		enum : uint32_t
		{
			kTestDescriptorParameterized = 1u,
			kTestDescriptorInstantiation = 2u,
			kTestDescriptorTyped = 4u
		};

		struct TestDescriptor
		{
			void (*p_run)(void);
			const char* p_suite;
			const char* p_name;
			const char* p_file;
			uint32_t line;
			uint64_t magic;
			const char* p_prefix;
			uint32_t flags;
			const void* (*p_get_parameter)(uint32_t index);
			uint32_t (*p_get_count)();
		};

#if defined(_WIN32)
		extern const TestDescriptor ktk_test_begin;
		extern const TestDescriptor ktk_test_end;
#endif
	}
}

#if !defined(_WIN32)
// GNU ld defines these symbols only with these exact global, unmangled names.
extern const testing::internal::TestDescriptor __start_ktk_test[];
extern const testing::internal::TestDescriptor __stop_ktk_test[];
#endif

namespace testing
{
	class Sequence;

	namespace internal
	{
		class Runner;

		void SetActiveSequence(Sequence* p_sequence);
		Sequence* ActiveSequence();
		void RecordResult(int result_type, const char* p_file, uint32_t line,
			const char* p_expression, const char* p_message);
		const void* CurrentParameter();
		uint32_t CurrentParameterIndex();
		const void* RegisterTrace(const void* p_trace);
		void UnregisterTrace(const void* p_trace);
		bool FloatEquals(float left, float right);
		bool DoubleEquals(double left, double right);

			// One CRT compatibility point for all test text formatting. The
			// wrappers preserve the existing bounded, always-terminated output.
			inline void VFormatText(char* p_destination, size_t capacity,
				const char* p_format, va_list args)
			{
#if defined(_MSC_VER)
				_vsnprintf(p_destination, capacity, p_format, args);
#else
				vsnprintf(p_destination, capacity, p_format, args);
#endif
				p_destination[capacity - 1] = '\0';
			}

			inline void FormatText(char* p_destination, size_t capacity,
				const char* p_format, ...)
			{
				va_list args;
				va_start(args, p_format);
				VFormatText(p_destination, capacity, p_format, args);
				va_end(args);
			}

			inline void CopyText(char* p_destination, size_t capacity,
				const char* p_text)
			{
				FormatText(p_destination, capacity, "%s", p_text ? p_text : "");
			}

		inline bool CStrEqual(const char* left, const char* right)
		{
			if (left == right)
				return true;
			if (!left || !right)
				return false;
			return std::strcmp(left, right) == 0;
		}

		inline bool CStrNotEqual(const char* left, const char* right)
		{
			return !CStrEqual(left, right);
		}

		template <typename Left, typename Right, typename Tolerance>
		bool Near(const Left& left, const Right& right, const Tolerance& tolerance)
		{
			if (left == right)
				return true;
			const double difference = static_cast<double>(left) -
				static_cast<double>(right);
			return std::fabs(difference) <=
				std::fabs(static_cast<double>(tolerance));
		}

#if defined(_CPPUNWIND) || defined(__EXCEPTIONS)
		template <typename Exception, typename Functor>
		bool ThrowsExpected(Functor functor)
		{
			try
			{
				functor();
			}
			catch (const Exception&)
			{
				return true;
			}
			catch (...)
			{
				return false;
			}
			return false;
		}

		template <typename Functor>
		bool ThrowsAnything(Functor functor)
		{
			try
			{
				functor();
			}
			catch (...)
			{
				return true;
			}
			return false;
		}

		template <typename Functor>
		bool ThrowsNothing(Functor functor)
		{
			try
			{
				functor();
			}
			catch (...)
			{
				return false;
			}
			return true;
		}
#else
		template <typename Exception, typename Functor>
		bool ThrowsExpected(Functor functor)
		{
			functor();
			return false;
		}
		template <typename Functor>
		bool ThrowsAnything(Functor functor)
		{
			functor();
			return false;
		}
		template <typename Functor>
		bool ThrowsNothing(Functor functor)
		{
			functor();
			return true;
		}
#endif
	} // namespace internal

	class TestPartResult
	{
	public:
		enum Type
		{
			kSuccess,
			kNonFatalFailure,
			kFatalFailure,
			kSkip
		};
	};

	class Message
	{
	public:
		Message() : m_length(0) { m_text[0] = '\0'; }

		const char* c_str() const { return m_text; }

		Message& operator<<(const char* p_text)
		{
			Append(p_text ? p_text : "(null)");
			return *this;
		}
		Message& operator<<(char* p_text)
		{
			return (*this) << static_cast<const char*>(p_text);
		}
		template <size_t N>
		Message& operator<<(const char (&text)[N])
		{
			Append(text);
			return *this;
		}
		Message& operator<<(char value)
		{
			AppendFormat("%c", value);
			return *this;
		}
		Message& operator<<(bool value)
		{
			Append(value ? "true" : "false");
			return *this;
		}
		Message& operator<<(short value)
		{
			AppendFormat("%d", static_cast<int>(value));
			return *this;
		}
		Message& operator<<(unsigned short value)
		{
			AppendFormat("%u", static_cast<unsigned int>(value));
			return *this;
		}
		Message& operator<<(int value)
		{
			AppendFormat("%d", value);
			return *this;
		}
		Message& operator<<(unsigned int value)
		{
			AppendFormat("%u", value);
			return *this;
		}
		Message& operator<<(long value)
		{
			AppendFormat("%ld", value);
			return *this;
		}
		Message& operator<<(unsigned long value)
		{
			AppendFormat("%lu", value);
			return *this;
		}
		Message& operator<<(long long value)
		{
			AppendFormat("%lld", value);
			return *this;
		}
		Message& operator<<(unsigned long long value)
		{
			AppendFormat("%llu", value);
			return *this;
		}
		Message& operator<<(float value)
		{
			AppendFormat("%.9g", static_cast<double>(value));
			return *this;
		}
		Message& operator<<(double value)
		{
			AppendFormat("%.17g", value);
			return *this;
		}
		Message& operator<<(const void* p_value)
		{
			AppendFormat("%p", p_value);
			return *this;
		}
		Message& operator<<(void* p_value)
		{
			return (*this) << static_cast<const void*>(p_value);
		}

		template <typename T>
		Message& operator<<(const T& value)
		{
			if (!AppendCString(value, 0))
				Append("<unprintable>");
			return *this;
		}

	private:
		void Append(const char* p_text)
		{
			if (!p_text)
				return;
			const size_t length = std::strlen(p_text);
			const size_t available =
				(KOTEK_DEF_TESTING_MESSAGE_CAPACITY - 1) - m_length;
			const size_t count = length < available ? length : available;
			if (count)
				std::memcpy(m_text + m_length, p_text, count);
			m_length += count;
			m_text[m_length] = '\0';
		}

		void AppendFormat(const char* p_format, ...)
		{
			va_list args;
			va_start(args, p_format);
			const size_t available =
				KOTEK_DEF_TESTING_MESSAGE_CAPACITY - m_length;
			internal::VFormatText(m_text + m_length, available, p_format, args);
			va_end(args);
			m_text[KOTEK_DEF_TESTING_MESSAGE_CAPACITY - 1] = '\0';
			m_length += std::strlen(m_text + m_length);
			if (m_length >= KOTEK_DEF_TESTING_MESSAGE_CAPACITY)
				m_length = KOTEK_DEF_TESTING_MESSAGE_CAPACITY - 1;
		}

		template <typename T>
		auto AppendCString(const T& value, int)
			-> decltype(static_cast<const char*>(value.c_str()), bool())
		{
			Append(static_cast<const char*>(value.c_str()));
			return true;
		}
		template <typename T>
		bool AppendCString(const T&, long)
		{
			return false;
		}

		char m_text[KOTEK_DEF_TESTING_MESSAGE_CAPACITY];
		size_t m_length;
	};

	class AssertHelper
	{
	public:
		AssertHelper(TestPartResult::Type type, const char* p_file, uint32_t line,
			const char* p_expression) :
			m_type(type), m_p_file(p_file), m_line(line),
			m_p_expression(p_expression)
		{
		}

		void operator=(const Message& message) const
		{
			internal::RecordResult(static_cast<int>(m_type), m_p_file, m_line,
				m_p_expression, message.c_str());
		}

	private:
		TestPartResult::Type m_type;
		const char* m_p_file;
		uint32_t m_line;
		const char* m_p_expression;
	};

	class ScopedTrace
	{
	public:
		ScopedTrace(const char* p_file, uint32_t line, const Message& message) :
			m_p_file(p_file), m_line(line), m_message(message),
			m_p_previous(static_cast<const ScopedTrace*>(
				internal::RegisterTrace(this)))
		{
		}
		~ScopedTrace() { internal::UnregisterTrace(this); }

		const char* file() const { return m_p_file; }
		uint32_t line() const { return m_line; }
		const char* text() const { return m_message.c_str(); }
		const ScopedTrace* previous() const { return m_p_previous; }

	private:
		const char* m_p_file;
		uint32_t m_line;
		Message m_message;
		const ScopedTrace* m_p_previous;
	};

	class Test
	{
	public:
		virtual ~Test() {}

	protected:
		virtual void SetUp() {}
		virtual void TearDown() {}
	};

	template <typename T>
	class TestWithParam : public Test
	{
	public:
		typedef T ParamType;
		static const ParamType& GetParam()
		{
			return *static_cast<const ParamType*>(internal::CurrentParameter());
		}
	};

	class TestInfo
	{
	public:
		TestInfo() : m_p_descriptor(nullptr), m_p_display_suite(nullptr),
			m_p_display_name(nullptr) {}
		const char* name() const
		{
			if (m_p_display_name)
				return m_p_display_name;
			return m_p_descriptor ? m_p_descriptor->p_name : "";
		}
		const char* test_suite_name() const
		{
			if (m_p_display_suite)
				return m_p_display_suite;
			return m_p_descriptor ? m_p_descriptor->p_suite : "";
		}
		const char* test_case_name() const { return test_suite_name(); }
		const char* file() const
		{
			return m_p_descriptor ? m_p_descriptor->p_file : "";
		}
		int line() const
		{
			return m_p_descriptor ? static_cast<int>(m_p_descriptor->line) : 0;
		}

		const internal::TestDescriptor* m_p_descriptor;
		const char* m_p_display_suite;
		const char* m_p_display_name;
	};

	class TestFilter
	{
	public:
		TestFilter() { set("*"); }
		TestFilter& operator=(const char* p_text)
		{
			set(p_text);
			return *this;
		}
		bool operator==(const char* p_text) const
		{
			return std::strcmp(m_text, p_text) == 0;
		}
		bool operator!=(const char* p_text) const { return !(*this == p_text); }
		const char* c_str() const { return m_text; }

	private:
		void set(const char* p_text)
		{
			if (!p_text)
				p_text = "*";
			internal::CopyText(m_text, sizeof(m_text), p_text);
		}
		char m_text[KOTEK_DEF_TESTING_FILTER_CAPACITY];
	};

	extern bool FLAGS_ktk_test_catch_exceptions;
	extern bool FLAGS_ktk_test_break_on_failure;
	extern bool FLAGS_ktk_test_throw_on_failure;
	extern bool FLAGS_ktk_test_print_time;
	extern bool FLAGS_ktk_test_list_tests;
	extern bool FLAGS_ktk_test_shuffle;
	extern bool FLAGS_ktk_test_also_run_disabled_tests;
	extern int FLAGS_ktk_test_repeat;
	extern int FLAGS_ktk_test_random_seed;
	extern TestFilter FLAGS_ktk_test_filter;

	class UnitTest
	{
	public:
		static UnitTest* GetInstance();
		const TestInfo* current_test_info() const;
		int Run();
		int total_test_count() const;
		int successful_test_count() const;
		int failed_test_count() const;
		int skipped_test_count() const;
	};

	void InitKotekTesting(int* p_argc, char** p_argv);
	void InitKotekTesting(int* p_argc, wchar_t** p_argv);
	inline int RunAllTests() { return UnitTest::GetInstance()->Run(); }
} // namespace testing

#define KTK_TEST_FLAG(name) FLAGS_ktk_test_##name

#define KTK_TEST_CONCAT_INNER_(left, right) left##right
#define KTK_TEST_CONCAT_(left, right) KTK_TEST_CONCAT_INNER_(left, right)

#if defined(_WIN32)
#if defined(KOTEK_TEST_SENTINELS)
namespace testing
{
	namespace internal
	{
#pragma section(".ktk_test$a", read)
		__declspec(allocate(".ktk_test$a")) const TestDescriptor ktk_test_begin =
			{nullptr, nullptr, nullptr, nullptr, 0};
#pragma section(".ktk_test$z", read)
		__declspec(allocate(".ktk_test$z")) const TestDescriptor ktk_test_end =
			{nullptr, nullptr, nullptr, nullptr, 0};
	}
}
#endif
#pragma section(".ktk_test$raw", read)
#define KTK_TEST_DESCRIPTOR_(name, runner, suite_name, test_name)             \
	__declspec(allocate(".ktk_test$raw")) extern const                         \
		::testing::internal::TestDescriptor name =                             \
		{&runner, #suite_name, #test_name, __FILE__, __LINE__,                 \
			KOTEK_DEF_TESTING_DESCRIPTOR_MAGIC}
#else
#define KTK_TEST_DESCRIPTOR_(name, runner, suite_name, test_name)             \
	extern const ::testing::internal::TestDescriptor name                      \
		__attribute__((section("ktk_test"), used)) =                          \
		{&runner, #suite_name, #test_name, __FILE__, __LINE__,                 \
			KOTEK_DEF_TESTING_DESCRIPTOR_MAGIC}
#endif

#if defined(_WIN32)
#define KTK_TEST_DESCRIPTOR_EX_(name, runner, suite_name, test_name, prefix,   \
	flags, get_parameter, get_count)                                          \
	__declspec(allocate(".ktk_test$raw")) extern const                         \
		::testing::internal::TestDescriptor name =                             \
		{runner, #suite_name, #test_name, __FILE__, __LINE__,                  \
			KOTEK_DEF_TESTING_DESCRIPTOR_MAGIC, prefix, flags, get_parameter,   \
			get_count}
#else
#define KTK_TEST_DESCRIPTOR_EX_(name, runner, suite_name, test_name, prefix,   \
	flags, get_parameter, get_count)                                          \
	extern const ::testing::internal::TestDescriptor name                      \
		__attribute__((section("ktk_test"), used)) =                          \
		{runner, #suite_name, #test_name, __FILE__, __LINE__,                  \
			KOTEK_DEF_TESTING_DESCRIPTOR_MAGIC, prefix, flags, get_parameter,   \
			get_count}
#endif

#define KTK_TEST_REGISTER_(suite_name, test_name, parent_class)                \
	class suite_name##_##test_name##_Test : public parent_class                \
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
	KTK_TEST_DESCRIPTOR_(suite_name##_##test_name##_desc,                     \
		suite_name##_##test_name##_Test::Run, suite_name, test_name);          \
	void suite_name##_##test_name##_Test::TestBody()

#define TEST(suite_name, test_name) KTK_TEST_REGISTER_(suite_name, test_name, ::testing::Test)
#define TEST_F(fixture, test_name) KTK_TEST_REGISTER_(fixture, test_name, fixture)

#define KTK_TEST_EXPECT_(condition, expression)                               \
	if (condition)                                                            \
	{                                                                         \
	}                                                                         \
	else                                                                      \
		::testing::AssertHelper(::testing::TestPartResult::kNonFatalFailure,   \
			__FILE__, __LINE__, expression) = ::testing::Message()

#define KTK_TEST_ASSERT_(condition, expression)                               \
	if (condition)                                                            \
	{                                                                         \
	}                                                                         \
	else                                                                      \
		return ::testing::AssertHelper(::testing::TestPartResult::kFatalFailure,\
			__FILE__, __LINE__, expression) = ::testing::Message()

#define EXPECT_TRUE(value) KTK_TEST_EXPECT_(!!(value), "EXPECT_TRUE(" #value ")")
#define ASSERT_TRUE(value) KTK_TEST_ASSERT_(!!(value), "ASSERT_TRUE(" #value ")")
#define EXPECT_FALSE(value) KTK_TEST_EXPECT_(!(value), "EXPECT_FALSE(" #value ")")
#define ASSERT_FALSE(value) KTK_TEST_ASSERT_(!(value), "ASSERT_FALSE(" #value ")")
#define EXPECT_EQ(a, b) KTK_TEST_EXPECT_((a) == (b), "EXPECT_EQ(" #a ", " #b ")")
#define ASSERT_EQ(a, b) KTK_TEST_ASSERT_((a) == (b), "ASSERT_EQ(" #a ", " #b ")")
#define EXPECT_NE(a, b) KTK_TEST_EXPECT_((a) != (b), "EXPECT_NE(" #a ", " #b ")")
#define ASSERT_NE(a, b) KTK_TEST_ASSERT_((a) != (b), "ASSERT_NE(" #a ", " #b ")")
#define EXPECT_LT(a, b) KTK_TEST_EXPECT_((a) < (b), "EXPECT_LT(" #a ", " #b ")")
#define ASSERT_LT(a, b) KTK_TEST_ASSERT_((a) < (b), "ASSERT_LT(" #a ", " #b ")")
#define EXPECT_LE(a, b) KTK_TEST_EXPECT_((a) <= (b), "EXPECT_LE(" #a ", " #b ")")
#define ASSERT_LE(a, b) KTK_TEST_ASSERT_((a) <= (b), "ASSERT_LE(" #a ", " #b ")")
#define EXPECT_GT(a, b) KTK_TEST_EXPECT_((a) > (b), "EXPECT_GT(" #a ", " #b ")")
#define ASSERT_GT(a, b) KTK_TEST_ASSERT_((a) > (b), "ASSERT_GT(" #a ", " #b ")")
#define EXPECT_GE(a, b) KTK_TEST_EXPECT_((a) >= (b), "EXPECT_GE(" #a ", " #b ")")
#define ASSERT_GE(a, b) KTK_TEST_ASSERT_((a) >= (b), "ASSERT_GE(" #a ", " #b ")")
#define EXPECT_STREQ(a, b) KTK_TEST_EXPECT_(::testing::internal::CStrEqual((a), (b)), "EXPECT_STREQ(" #a ", " #b ")")
#define ASSERT_STREQ(a, b) KTK_TEST_ASSERT_(::testing::internal::CStrEqual((a), (b)), "ASSERT_STREQ(" #a ", " #b ")")
#define EXPECT_STRNE(a, b) KTK_TEST_EXPECT_(::testing::internal::CStrNotEqual((a), (b)), "EXPECT_STRNE(" #a ", " #b ")")
#define ASSERT_STRNE(a, b) KTK_TEST_ASSERT_(::testing::internal::CStrNotEqual((a), (b)), "ASSERT_STRNE(" #a ", " #b ")")
#define EXPECT_FLOAT_EQ(a, b) KTK_TEST_EXPECT_(::testing::internal::FloatEquals((a), (b)), "EXPECT_FLOAT_EQ(" #a ", " #b ")")
#define ASSERT_FLOAT_EQ(a, b) KTK_TEST_ASSERT_(::testing::internal::FloatEquals((a), (b)), "ASSERT_FLOAT_EQ(" #a ", " #b ")")
#define EXPECT_DOUBLE_EQ(a, b) KTK_TEST_EXPECT_(::testing::internal::DoubleEquals((a), (b)), "EXPECT_DOUBLE_EQ(" #a ", " #b ")")
#define ASSERT_DOUBLE_EQ(a, b) KTK_TEST_ASSERT_(::testing::internal::DoubleEquals((a), (b)), "ASSERT_DOUBLE_EQ(" #a ", " #b ")")
#define EXPECT_NEAR(a, b, tolerance) KTK_TEST_EXPECT_(::testing::internal::Near((a), (b), (tolerance)), "EXPECT_NEAR(" #a ", " #b ", " #tolerance ")")
#define ASSERT_NEAR(a, b, tolerance) KTK_TEST_ASSERT_(::testing::internal::Near((a), (b), (tolerance)), "ASSERT_NEAR(" #a ", " #b ", " #tolerance ")")

#define EXPECT_THROW(statement, exception)                                    \
	KTK_TEST_EXPECT_(::testing::internal::ThrowsExpected<exception>([&]() { statement; }), "EXPECT_THROW(" #statement ", " #exception ")")
#define ASSERT_THROW(statement, exception)                                    \
	KTK_TEST_ASSERT_(::testing::internal::ThrowsExpected<exception>([&]() { statement; }), "ASSERT_THROW(" #statement ", " #exception ")")
#define EXPECT_ANY_THROW(statement)                                           \
	KTK_TEST_EXPECT_(::testing::internal::ThrowsAnything([&]() { statement; }), "EXPECT_ANY_THROW(" #statement ")")
#define ASSERT_ANY_THROW(statement)                                           \
	KTK_TEST_ASSERT_(::testing::internal::ThrowsAnything([&]() { statement; }), "ASSERT_ANY_THROW(" #statement ")")
#define EXPECT_NO_THROW(statement)                                            \
	KTK_TEST_EXPECT_(::testing::internal::ThrowsNothing([&]() { statement; }), "EXPECT_NO_THROW(" #statement ")")
#define ASSERT_NO_THROW(statement)                                            \
	KTK_TEST_ASSERT_(::testing::internal::ThrowsNothing([&]() { statement; }), "ASSERT_NO_THROW(" #statement ")")

#define FAIL() return ::testing::AssertHelper(                                \
	::testing::TestPartResult::kFatalFailure, __FILE__, __LINE__, "FAIL()")   \
	= ::testing::Message()
#define SUCCEED() ::testing::AssertHelper(                                    \
	::testing::TestPartResult::kSuccess, __FILE__, __LINE__, "SUCCEED()")      \
	= ::testing::Message()
#define KTK_TEST_SKIP() return ::testing::AssertHelper(                          \
	::testing::TestPartResult::kSkip, __FILE__, __LINE__, "KTK_TEST_SKIP()")      \
	= ::testing::Message()
#define SCOPED_TRACE(value)                                                   \
	::testing::ScopedTrace KTK_TEST_CONCAT_(ktk_scoped_trace_, __LINE__)(      \
		__FILE__, __LINE__, ::testing::Message() << value)
#define RUN_ALL_TESTS() ::testing::RunAllTests()

#include "kotek_parameterized_testing.h"
#include "kotek_typed_testing.h"
#include "kotek_death_testing.h"
