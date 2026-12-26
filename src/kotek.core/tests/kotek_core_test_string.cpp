#include "../include/kotek_core.h"
#include <kotek.core.testing/include/kotek_core_testing.h>

KOTEK_BEGIN_NAMESPACE_KOTEK
KOTEK_BEGIN_NAMESPACE_CORE

#ifdef KOTEK_USE_TESTS
	#ifdef KOTEK_USE_TESTS

TEST(String, format)
{
	auto str = kun_ktk format("{}", 12);
	EXPECT_TRUE(str == "12");
}

TEST(String, static_format)
{
	auto str = kun_ktk static_format("{}", 12);
	EXPECT_TRUE(str == "12");
}

TEST(String, static_format_custom_size)
{
	auto str = kun_ktk static_format<8>("{}", 12);
	EXPECT_TRUE(str == "12");
}

TEST(String, static_format_wrong_size)
{
	auto str = kun_ktk static_format<1>("{}", 12);
	EXPECT_FALSE(str == "12");
}

TEST(String, static_format_exact_size_without_terminated_null) 
{
	auto str = kun_ktk static_format<2>("{}", 12);
	EXPECT_TRUE(str == "12");
}

TEST(String, static_format_wrong_size_2) 
{
	auto str = kun_ktk static_format<1>("{} {}", 13, 14);
	EXPECT_FALSE(str == "13 14");
}

	#endif
#endif

#ifdef KOTEK_USE_TESTS
TEST(String, utf_conversions_use_one_implementation)
{
	const char16_t text16[] = {0x0041, 0x042F, 0};
	const char expected16[] = "A\xD0\xAF";
	auto utf16 = kun_ktk convert_utf16_to_utf8(text16);
	ASSERT_EQ(utf16.size(), sizeof(expected16) - 1);
	EXPECT_EQ(memcmp(utf16.data(), expected16, sizeof(expected16) - 1), 0);

	const char32_t text32[] = {0x0054, 0x1F600, 0};
	const char expected32[] = "T\xF0\x9F\x98\x80";
	auto utf32 = kun_ktk convert_utf32_to_utf8(text32);
	ASSERT_EQ(utf32.size(), sizeof(expected32) - 1);
	EXPECT_EQ(memcmp(utf32.data(), expected32, sizeof(expected32) - 1), 0);

	const char16_t empty16[] = {0};
	const char32_t empty32[] = {0};
	EXPECT_TRUE(kun_ktk convert_utf16_to_utf8(empty16).empty());
	EXPECT_TRUE(kun_ktk convert_utf32_to_utf8(empty32).empty());
}
#endif

void RegisterTests_String_ForModule_Core(void) {}

KOTEK_END_NAMESPACE_CORE KOTEK_END_NAMESPACE_KOTEK

