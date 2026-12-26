#if defined(KOTEK_USE_LEGACY_TEST_HARNESS) && !defined(KOTEK_TEST_SENTINELS)
	#define KOTEK_TEST_SENTINELS
#endif
#include <kotek.core.testing/include/kotek_core_testing.h>

void RegisterTests_Testing_ForModule_Core(void);

int main(int argc, char** argv)
{
	::testing::InitKotekTesting(&argc, argv);
	RegisterTests_Testing_ForModule_Core();
	return RUN_ALL_TESTS();
}
