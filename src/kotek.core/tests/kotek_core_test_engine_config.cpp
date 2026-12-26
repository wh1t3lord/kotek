#include "../include/kotek_core.h"

#include <kotek.core.defines.static.tests/include/kotek_core_defines_static_tests.h>

#if defined(KOTEK_USE_TESTS)
	#include <kotek.core.testing/include/kotek_core_testing.h>
	#include <kotek.core.log/include/kotek_custom_log.h>
	#include <cstdio>
	#if defined(KOTEK_USE_PLATFORM_WINDOWS)
		#include <process.h>
	#else
		#include <unistd.h>
	#endif
#endif

KOTEK_BEGIN_NAMESPACE_KOTEK
KOTEK_BEGIN_NAMESPACE_CORE

#if defined(KOTEK_USE_TESTS)

// K23 functional proofs: one bounded parser, deterministic defaults and
// conflict rules, malformed-input recovery, repeatable parsing, ordered exec
// commands, user-extensible debug groups and static-capacity protection.
namespace
{
	void parse_args(ktkFrameworkConfig& config,
		const char* const* p_arguments, int count) noexcept
	{
		char* mutable_arguments[KOTEK_DEF_COMMAND_LINE_ARGUMENTS_COUNT + 4];
		for (int i = 0; i < count; ++i)
			mutable_arguments[i] = const_cast<char*>(p_arguments[i]);

		config.SetARGC(count);
		config.SetARGV(mutable_arguments);
	}
} // namespace

TEST(EngineConfig, RuntimeFlagDefaultsAndRepeatedParseReset)
{
	ktkFrameworkConfig config;
	const char* arguments[] = {"kotek.exe"};
	parse_args(config, arguments, 1);

	EXPECT_EQ(config.Get_FramesLimit(), 0u);
	EXPECT_FALSE(config.Is_HelpRequested());
	EXPECT_FALSE(config.Is_LogFileSpecified());
	EXPECT_EQ(config.Get_LogLevel(), 2);
	EXPECT_TRUE(config.Is_LogConsoleEnabled());
	EXPECT_TRUE(config.Is_LogFileEnabled());
	EXPECT_TRUE(config.Is_LogDebugEnabled());
	EXPECT_FALSE(config.Is_FullscreenMode());
	EXPECT_TRUE(config.Is_VSyncEnabled());
	EXPECT_FALSE(config.Is_Headless());
	EXPECT_EQ(config.Get_MonitorIndex(), 0);
	EXPECT_EQ(config.Get_WindowWidth(), 0);
	EXPECT_EQ(config.Get_WindowHeight(), 0);
	EXPECT_FALSE(config.Is_SeedSpecified());
	EXPECT_EQ(config.Get_Seed(), 0u);
	EXPECT_FLOAT_EQ(config.Get_FixedTimeStep(), 0.0f);
	EXPECT_FALSE(config.Is_DebugGroupEnabled("render"));
	EXPECT_EQ(config.Get_ExecCommandCount(), 0);

	const char* populated[] = {"kotek.exe", "--width=640", "--headless",
		"--log_level=off", "--log_sinks=none", "--seed=42",
		"--fixed_step=0.25", "--debug=render", "--exec=first"};
	parse_args(config, populated, 9);
	parse_args(config, arguments, 1);

	EXPECT_EQ(config.Get_WindowWidth(), 0);
	EXPECT_FALSE(config.Is_Headless());
	EXPECT_EQ(config.Get_LogLevel(), 2);
	EXPECT_TRUE(config.Is_LogConsoleEnabled());
	EXPECT_TRUE(config.Is_LogFileEnabled());
	EXPECT_TRUE(config.Is_LogDebugEnabled());
	EXPECT_FALSE(config.Is_SeedSpecified());
	EXPECT_FLOAT_EQ(config.Get_FixedTimeStep(), 0.0f);
	EXPECT_FALSE(config.Is_DebugGroupEnabled("render"));
	EXPECT_EQ(config.Get_ExecCommandCount(), 0);
}

TEST(EngineConfig, RuntimeFlagDisplayLoggingAndDeterminism)
{
	ktkFrameworkConfig config;
	const char* arguments[] = {"kotek.exe", "--width=640", "--height=480",
		"--monitor=1", "--fullscreen", "--windowed", "--novsync", "--vsync",
		"--headless", "--log_file=custom.log", "--log_level=debug",
		"--log_sinks=console,debug", "--seed=4294967295",
		"--fixed_step=0.016666667", "--debug=render", "--debug=ui",
		"--exec=first command", "--exec=second command"};
	parse_args(config, arguments, 18);

	EXPECT_EQ(config.Get_WindowWidth(), 640);
	EXPECT_EQ(config.Get_WindowHeight(), 480);
	EXPECT_EQ(config.Get_MonitorIndex(), 1);
	EXPECT_FALSE(config.Is_FullscreenMode()); // windowed wins the conflict
	EXPECT_TRUE(config.Is_VSyncEnabled());    // explicit vsync wins too
	EXPECT_TRUE(config.Is_Headless());
	EXPECT_TRUE(config.Is_LogFileSpecified());
	EXPECT_EQ(strcmp(config.Get_LogFile(), "custom.log"), 0);
	EXPECT_EQ(config.Get_LogLevel(), 1);
	EXPECT_TRUE(config.Is_LogConsoleEnabled());
	EXPECT_FALSE(config.Is_LogFileEnabled());
	EXPECT_TRUE(config.Is_LogDebugEnabled());
	EXPECT_TRUE(config.Is_SeedSpecified());
	EXPECT_EQ(config.Get_Seed(), 0xFFFFFFFFu);
	EXPECT_FLOAT_EQ(config.Get_FixedTimeStep(), 0.016666667f);
	EXPECT_TRUE(config.Is_DebugGroupEnabled("render"));
	EXPECT_TRUE(config.Is_DebugGroupEnabled("ui"));
	EXPECT_FALSE(config.Is_DebugGroupEnabled("audio"));
	ASSERT_EQ(config.Get_ExecCommandCount(), 2);
	EXPECT_EQ(strcmp(config.Get_ExecCommand(0), "first command"), 0);
	EXPECT_EQ(strcmp(config.Get_ExecCommand(1), "second command"), 0);
	EXPECT_EQ(strcmp(config.Get_ExecCommand(2), ""), 0);
}

TEST(EngineConfig, RuntimeFlagMalformedValuesKeepSafeDefaults)
{
	ktkFrameworkConfig config;
	const char* arguments[] = {"kotek.exe", "--kotek_frames=-2",
		"--width=0", "--height=abc", "--monitor=256", "--seed=4294967296",
		"--fixed_step=0", "--fixed_step=nan", "--fixed_step=0.1234567891",
		"--log_file=", "--log_level=verbose", "--log_sinks=file,printer",
		"--exec=", "--debug=", "--debug=abcdefghijklmnopqrstuvwxyzABCDEFG"};
	parse_args(config, arguments, 15);

	EXPECT_EQ(config.Get_FramesLimit(), 0u);
	EXPECT_EQ(config.Get_WindowWidth(), 0);
	EXPECT_EQ(config.Get_WindowHeight(), 0);
	EXPECT_EQ(config.Get_MonitorIndex(), 0);
	EXPECT_FALSE(config.Is_SeedSpecified());
	EXPECT_FLOAT_EQ(config.Get_FixedTimeStep(), 0.0f);
	EXPECT_FALSE(config.Is_LogFileSpecified());
	EXPECT_EQ(config.Get_LogLevel(), 2);
	EXPECT_TRUE(config.Is_LogConsoleEnabled());
	EXPECT_TRUE(config.Is_LogFileEnabled());
	EXPECT_TRUE(config.Is_LogDebugEnabled());
	EXPECT_EQ(config.Get_ExecCommandCount(), 0);
	EXPECT_FALSE(config.Is_DebugGroupEnabled("render"));
}

TEST(EngineConfig, RuntimeFlagDebugGroupResetAndOutputDisable)
{
	ktkFrameworkConfig config;
	const char* arguments[] = {"kotek.exe", "--fullscreen", "--novsync",
		"--log_level=off", "--log_sinks=none", "--debug=all",
		"--debug=none", "--debug=custom.group-1"};
	parse_args(config, arguments, 8);

	EXPECT_TRUE(config.Is_FullscreenMode());
	EXPECT_FALSE(config.Is_VSyncEnabled());
	EXPECT_EQ(config.Get_LogLevel(), 5);
	EXPECT_FALSE(config.Is_LogConsoleEnabled());
	EXPECT_FALSE(config.Is_LogFileEnabled());
	EXPECT_FALSE(config.Is_LogDebugEnabled());
	EXPECT_TRUE(config.Is_DebugGroupEnabled("custom.group-1"));
	EXPECT_FALSE(config.Is_DebugGroupEnabled("render"));
	EXPECT_FALSE(config.Is_DebugGroupEnabled(nullptr));
	EXPECT_FALSE(config.Is_DebugGroupEnabled(""));
}

TEST(EngineConfig, RuntimeFlagFixedStepRepeatIsDeterministic)
{
	ktkFrameworkConfig config;
	const char* arguments[] = {
		"kotek.exe", "--seed=42", "--fixed_step=.008333333"};
	parse_args(config, arguments, 3);
	const float first = config.Get_FixedTimeStep();
	parse_args(config, arguments, 3);

	EXPECT_EQ(config.Get_Seed(), 42u);
	EXPECT_FLOAT_EQ(first, 0.008333333f);
	EXPECT_FLOAT_EQ(config.Get_FixedTimeStep(), first);
}

TEST(EngineConfig, CustomLoggerHonorsLevelAndRealFileSink)
{
	char path[256]{};
#if defined(KOTEK_USE_PLATFORM_WINDOWS)
	const unsigned process_id = static_cast<unsigned>(::_getpid());
#else
	const unsigned process_id = static_cast<unsigned>(::getpid());
#endif
	KOTEK_CUSTOM_LOG_SNPRINTF(path, sizeof(path),
		"data_user/k23_custom_logger_%u.log", process_id);
	std::remove(path);

	{
		ktkCustomLogger logger(path, false, false, 3);
		logger.trace("hidden trace");
		logger.debug("hidden debug");
		logger.info("hidden info");
		logger.warn("visible warning");
		logger.error("visible error");
		logger.flush();
	}

	char first_content[4096]{};
	FILE* p_file = std::fopen(path, "rb");
	ASSERT_TRUE(p_file != nullptr);
	ASSERT_EQ(std::fseek(p_file, 0, SEEK_END), 0);
	const long first_length = std::ftell(p_file);
	ASSERT_TRUE(first_length >= 0 && first_length < 4095);
	ASSERT_EQ(std::fseek(p_file, 0, SEEK_SET), 0);
	EXPECT_EQ(std::fread(first_content, 1,
		static_cast<size_t>(first_length), p_file),
		static_cast<size_t>(first_length));
	std::fclose(p_file);

	EXPECT_TRUE(std::strstr(first_content, "visible warning") != nullptr);
	EXPECT_TRUE(std::strstr(first_content, "visible error") != nullptr);
	EXPECT_TRUE(std::strstr(first_content, "hidden trace") == nullptr);
	EXPECT_TRUE(std::strstr(first_content, "hidden debug") == nullptr);
	EXPECT_TRUE(std::strstr(first_content, "hidden info") == nullptr);

	{
		ktkCustomLogger logger(path, false, false, 5);
		logger.error("off must not write");
	}

	char second_content[4096]{};
	p_file = std::fopen(path, "rb");
	ASSERT_TRUE(p_file != nullptr);
	ASSERT_EQ(std::fseek(p_file, 0, SEEK_END), 0);
	const long second_length = std::ftell(p_file);
	ASSERT_EQ(second_length, first_length);
	ASSERT_EQ(std::fseek(p_file, 0, SEEK_SET), 0);
	EXPECT_EQ(std::fread(second_content, 1,
		static_cast<size_t>(second_length), p_file),
		static_cast<size_t>(second_length));
	std::fclose(p_file);
	EXPECT_EQ(std::strcmp(first_content, second_content), 0);
	EXPECT_TRUE(std::strstr(second_content, "off must not write") == nullptr);

	std::remove(path);
}

TEST(EngineConfig, RuntimeFlagArgumentAndExecCapacityAreBounded)
{
	ktkFrameworkConfig config;
	const char* arguments[KOTEK_DEF_COMMAND_LINE_ARGUMENTS_COUNT + 2];
	arguments[0] = "kotek.exe";
	for (int i = 1; i < KOTEK_DEF_COMMAND_LINE_ARGUMENTS_COUNT + 2; ++i)
		arguments[i] = "--exec=pwd";

	parse_args(config, arguments, KOTEK_DEF_COMMAND_LINE_ARGUMENTS_COUNT + 2);

	EXPECT_EQ(config.Get_ExecCommandCount(),
		KOTEK_DEF_COMMAND_LINE_ARGUMENTS_COUNT);
	EXPECT_EQ(strcmp(config.Get_ExecCommand(0), "pwd"), 0);
	EXPECT_EQ(strcmp(config.Get_ExecCommand(
		KOTEK_DEF_COMMAND_LINE_ARGUMENTS_COUNT), ""),
		0);
}

#endif

// Static-library link anchor; the test descriptors live in this TU.
void RegisterTests_EngineConfig_ForModule_Core(void) {}

KOTEK_END_NAMESPACE_CORE
KOTEK_END_NAMESPACE_KOTEK
