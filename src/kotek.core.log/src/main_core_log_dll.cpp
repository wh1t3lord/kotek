#include "../include/kotek_core_log.h"
#include <kotek.core.main_manager/include/kotek_core_main_manager.h>
#include <kotek.core.api/include/kotek_api.h>

#if defined(KOTEK_USE_LOG_LIBRARY_BOOST) && defined(KOTEK_USE_BOOST_LIBRARY)
	#include <boost/log/utility/setup.hpp>
	#include <boost/log/core/core.hpp>
	#include <boost/log/trivial.hpp>
	#include <boost/log/expressions.hpp>
	#ifdef KOTEK_USE_PLATFORM_WINDOWS
		#include <boost/log/sinks/sync_frontend.hpp>
		#include <boost/log/sinks/debug_output_sink.hpp>
	#endif
#endif

KOTEK_BEGIN_NAMESPACE_KOTEK
KOTEK_BEGIN_NAMESPACE_CORE
namespace
{
	ktk_filesystem_path resolve_log_path(ktkMainManager* p_manager)
	{
		ktk_filesystem_path path;
		p_manager->GetFileSystem()->Make_Path(
			path, eFolderIndex::kFolderIndex_DataUser);

		const ktkIFrameworkConfig* p_config = p_manager->Get_EngineConfig();
		if (p_config && p_config->Is_LogFileSpecified())
		{
			const char* p_log_file = p_config->Get_LogFile();
			if (strchr(p_log_file, ':') || strchr(p_log_file, '/') ||
				strchr(p_log_file, '\\'))
				path = p_log_file;
			else
				path /= p_log_file;
		}
		else
		{
			path /= KOTEK_USE_LOG_OUTPUT_FILE_NAME;
		}
		return path;
	}
} // namespace
KOTEK_END_NAMESPACE_CORE
KOTEK_END_NAMESPACE_KOTEK

#ifdef KOTEK_USE_LOG_LIBRARY_BOOST
#elif defined(KOTEK_USE_LOG_LIBRARY_SPDLOG)
	#ifdef KOTEK_USE_PLATFORM_WINDOWS
		#include <spdlog/sinks/msvc_sink.h>
using ktk_spdlog_console_sink_t = spdlog::sinks::wincolor_stdout_sink_mt;
using ktk_spdlog_debug_sink_t = spdlog::sinks::msvc_sink_mt;
	#else
		#include <spdlog/sinks/ansicolor_sink.h>
using ktk_spdlog_console_sink_t = spdlog::sinks::ansicolor_stdout_sink_mt;
using ktk_spdlog_debug_sink_t = spdlog::sinks::ansicolor_stdout_sink_mt;
	#endif

KOTEK_BEGIN_NAMESPACE_KOTEK
KOTEK_BEGIN_NAMESPACE_CORE
ktkLogger::ktkLogger(void) {}

ktkLogger::~ktkLogger(void) {}

void ktkLogger::Initialize(void) {}

void ktkLogger::Shutdown(void) {}

void* ktkLogger::Get(const char* p_logger_name)
{
	if (!strcmp(p_logger_name, kLoggerMainName))
	{
		return static_cast<void*>(m_pLoggerMain);
	}
	else if (!strcmp(p_logger_name, kLoggerMsvcOutputWindowName))
	{
		return static_cast<void*>(m_pLoggerMsvc);
	}

	return static_cast<void*>(nullptr);
}

void ktkLogger::Set(spdlog::logger* p_logger, const char* p_logger_name)
{
	if (!strcmp(p_logger_name, kLoggerMainName))
	{
		if (!m_pLoggerMain)
		{
			m_pLoggerMain = p_logger;
		}
	}
	else if (!strcmp(p_logger_name, kLoggerMsvcOutputWindowName))
	{
		if (!m_pLoggerMsvc)
		{
			m_pLoggerMsvc = p_logger;
		}
	}
}
void ktkLogger::Flush_All(void)
{
	#ifdef KOTEK_USE_LOG_LIBRARY_BOOST
	#elif defined(KOTEK_USE_LOG_LIBRARY_SPDLOG)
	if (m_pLoggerMain)
	{
		m_pLoggerMain->flush();
	}
	#endif
}
KOTEK_END_NAMESPACE_CORE

spdlog::logger* _pLoggerMain{};
spdlog::logger* _pLoggerMsvcOutput{};

spdlog::logger* Get_LoggerMain()
{
	return _pLoggerMain;
}

spdlog::logger* Get_LoggerMsvcOutput()
{
	return _pLoggerMsvcOutput;
}

void Set_LoggerMain(void* p_logger)
{
	_pLoggerMain = static_cast<spdlog::logger*>(p_logger);
}

void Set_LoggerMsvcOutput(void* p_logger)
{
	_pLoggerMsvcOutput = static_cast<spdlog::logger*>(p_logger);
}

KOTEK_END_NAMESPACE_KOTEK

#elif defined(KOTEK_USE_LOG_LIBRARY_CUSTOM)

KOTEK_BEGIN_NAMESPACE_KOTEK
KOTEK_BEGIN_NAMESPACE_CORE
ktkLogger::ktkLogger(void) {}

ktkLogger::~ktkLogger(void) {}

void ktkLogger::Initialize(void) {}

void ktkLogger::Shutdown(void) {}

void* ktkLogger::Get(const char* p_logger_name)
{
	if (!strcmp(p_logger_name, kLoggerMainName))
	{
		return static_cast<void*>(m_pLoggerMain);
	}
	else if (!strcmp(p_logger_name, kLoggerMsvcOutputWindowName))
	{
		return static_cast<void*>(m_pLoggerMsvc);
	}

	return static_cast<void*>(nullptr);
}

void ktkLogger::Set(ktkCustomLogger* p_logger, const char* p_logger_name)
{
	if (!strcmp(p_logger_name, kLoggerMainName))
	{
		if (!m_pLoggerMain)
		{
			m_pLoggerMain = p_logger;
		}
	}
	else if (!strcmp(p_logger_name, kLoggerMsvcOutputWindowName))
	{
		if (!m_pLoggerMsvc)
		{
			m_pLoggerMsvc = p_logger;
		}
	}
}
void ktkLogger::Flush_All(void)
{
	if (m_pLoggerMain)
	{
		m_pLoggerMain->flush();
	}
}
KOTEK_END_NAMESPACE_CORE

KUN_CORE ktkCustomLogger* _pLoggerMain{};
KUN_CORE ktkCustomLogger* _pLoggerMsvcOutput{};

KUN_CORE ktkCustomLogger* Get_LoggerMain()
{
	return _pLoggerMain;
}

KUN_CORE ktkCustomLogger* Get_LoggerMsvcOutput()
{
	return _pLoggerMsvcOutput;
}

void Set_LoggerMain(void* p_logger)
{
	_pLoggerMain = static_cast<KUN_CORE ktkCustomLogger*>(p_logger);
}

void Set_LoggerMsvcOutput(void* p_logger)
{
	_pLoggerMsvcOutput = static_cast<KUN_CORE ktkCustomLogger*>(p_logger);
}

KOTEK_END_NAMESPACE_KOTEK

#else
// provide your some additional headers for log library
#endif

#include <kotek.core.defines_dependent.assert/include/kotek_core_defines_dependent_assert.h>
#include <kotek.core.main_manager/include/kotek_core_main_manager.h>

KOTEK_BEGIN_NAMESPACE_KOTEK
KOTEK_BEGIN_NAMESPACE_CORE

bool InitializeModule_Core_Log(ktkMainManager* p_manager)
{
	if (p_manager->Get_Splash())
	{
		p_manager->Get_Splash()->Set_Text("[core]: init [log]");
		p_manager->Get_Splash()->Set_Progress();
	}

#ifdef KOTEK_USE_LOG_LIBRARY_BOOST
	#ifdef KOTEK_USE_BOOST_LIBRARY
	KOTEK_ASSERT(p_manager, "you pass an invalid main manager");
	KOTEK_ASSERT(p_manager->GetFileSystem(),
		"you must initialize filesystem before initializing this module!");

	const auto* p_config = p_manager->Get_EngineConfig();
	const auto path = resolve_log_path(p_manager);
	if (p_config->Is_LogFileEnabled())
	{
		boost::log::add_file_log(
			reinterpret_cast<const char*>(path.u8string().c_str()));
	}
	if (p_config->Is_LogConsoleEnabled())
		boost::log::add_console_log();

	if (p_config->Is_LogDebugEnabled())
	{
	#ifdef KOTEK_USE_PLATFORM_WINDOWS
		using debug_sink_t = boost::log::sinks::synchronous_sink<
			boost::log::sinks::debug_output_backend>;
		boost::shared_ptr<debug_sink_t> p_sink(new debug_sink_t());
		boost::log::core::get()->add_sink(p_sink);
	#else
		// Boost's debugger sink is Windows-only. On other hosts the debug
		// destination aliases the console; avoid a duplicate when it is on.
		if (!p_config->Is_LogConsoleEnabled())
			boost::log::add_console_log();
	#endif
	}

	boost::log::trivial::severity_level severity = boost::log::trivial::info;
	switch (p_config->Get_LogLevel())
	{
	case 0: severity = boost::log::trivial::trace; break;
	case 1: severity = boost::log::trivial::debug; break;
	case 2: severity = boost::log::trivial::info; break;
	case 3: severity = boost::log::trivial::warning; break;
	case 4: severity = boost::log::trivial::error; break;
	default: break;
	}
	boost::log::core::get()->set_logging_enabled(p_config->Get_LogLevel() != 5);
	boost::log::core::get()->set_filter(
		boost::log::trivial::severity >= severity);
	#endif
#elif defined(KOTEK_USE_LOG_LIBRARY_SPDLOG)
	KOTEK_ASSERT(p_manager, "you pass an invalid main manager");
	KOTEK_ASSERT(p_manager->GetFileSystem(),
		"you must initialize filesystem before initializing this module!");

	const auto* p_config = p_manager->Get_EngineConfig();
	const auto path = resolve_log_path(p_manager);
	std::shared_ptr<spdlog::logger> logger_main;

	if (p_config->Is_LogFileEnabled())
	{
		logger_main = spdlog::basic_logger_mt(kLoggerMainName,
			reinterpret_cast<const char*>(path.u8string().c_str()), true);
	}
	else
	{
		logger_main = std::make_shared<spdlog::logger>(kLoggerMainName);
		spdlog::initialize_logger(logger_main);
	}

	if (p_config->Is_LogConsoleEnabled())
		logger_main->sinks().push_back(
			std::make_shared<ktk_spdlog_console_sink_t>());

	if (p_config->Is_LogDebugEnabled())
	{
	#ifdef KOTEK_USE_PLATFORM_WINDOWS
		logger_main->sinks().push_back(
			std::make_shared<ktk_spdlog_debug_sink_t>());
	#else
		// The non-Windows debug sink already aliases the console sink; only
		// add it when it is the sole way to keep messages visible.
		if (!p_config->Is_LogConsoleEnabled())
			logger_main->sinks().push_back(
				std::make_shared<ktk_spdlog_debug_sink_t>());
	#endif
	}

	spdlog::level::level_enum level = spdlog::level::level_enum::info;
	switch (p_config->Get_LogLevel())
	{
	case 0: level = spdlog::level::level_enum::trace; break;
	case 1: level = spdlog::level::level_enum::debug; break;
	case 2: level = spdlog::level::level_enum::info; break;
	case 3: level = spdlog::level::level_enum::warn; break;
	case 4: level = spdlog::level::level_enum::err; break;
	case 5: level = spdlog::level::level_enum::off; break;
	default: break;
	}
	logger_main->set_level(level);

	// Both historical logger names now share the selected sink set. The
	// facade remains unchanged, while file/console/debug flags apply equally
	// to normal messages and KOTEK_TRACE output.
	auto logger_msvc = std::make_shared<spdlog::logger>(
		kLoggerMsvcOutputWindowName, logger_main->sinks().begin(),
		logger_main->sinks().end());
	spdlog::initialize_logger(logger_msvc);
	logger_msvc->set_level(level);

	ktkLogger* p_logger_manager = new ktkLogger();
	p_manager->Set_Logger(p_logger_manager);

	if (p_manager->Get_Logger())
	{
		p_logger_manager->Set(logger_main.get(), kLoggerMainName);
		p_logger_manager->Set(logger_msvc.get(), kLoggerMsvcOutputWindowName);
	}

	Set_LoggerMain(logger_main.get());
	Set_LoggerMsvcOutput(logger_msvc.get());
#elif defined(KOTEK_USE_LOG_LIBRARY_CUSTOM)
	// The OWN backend shares one actual logger between both historical names:
	// two OS handles cannot append to the same file with restrictive sharing,
	// and one owner also keeps shutdown and runtime memory trivial.
	KOTEK_ASSERT(p_manager, "you pass an invalid main manager");
	KOTEK_ASSERT(p_manager->GetFileSystem(),
		"you must initialize filesystem before initializing this module!");

	const auto* p_config = p_manager->Get_EngineConfig();
	const auto path = resolve_log_path(p_manager);
	const char* p_file_path = p_config->Is_LogFileEnabled()
		? reinterpret_cast<const char*>(path.u8string().c_str()) : nullptr;
	ktkCustomLogger* p_logger_main = new ktkCustomLogger(p_file_path,
		p_config->Is_LogDebugEnabled(), p_config->Is_LogConsoleEnabled(),
		p_config->Get_LogLevel());

	ktkLogger* p_logger_manager = new ktkLogger();
	p_manager->Set_Logger(p_logger_manager);

	if (p_manager->Get_Logger())
	{
		p_logger_manager->Set(p_logger_main, kLoggerMainName);
		p_logger_manager->Set(p_logger_main, kLoggerMsvcOutputWindowName);
	}

	Set_LoggerMain(p_logger_main);
	Set_LoggerMsvcOutput(p_logger_main);
#else
#endif

	return true;
}

bool SerializeModule_Core_Log(ktkMainManager* p_manager)
{
	return true;
}

bool DeserializeModule_Core_Log(ktkMainManager* p_manager)
{
	return true;
}

bool ShutdownModule_Core_Log(ktkMainManager* p_manager)
{
	if (!p_manager)
		return false;

	ktkILogger* p_logger_manager = p_manager->Get_Logger();
	if (p_logger_manager)
	{
		p_logger_manager->Flush_All();
		p_logger_manager->Shutdown();
	}

	#if defined(KOTEK_USE_LOG_LIBRARY_CUSTOM)
	// Both names usually share one OWN logger; destroy that owner exactly once.
	auto* p_main_logger = Get_LoggerMain();
	auto* p_tracer_logger = Get_LoggerMsvcOutput();
	if (p_tracer_logger != p_main_logger)
		delete p_tracer_logger;
	delete p_main_logger;
	#endif

	#if defined(KOTEK_USE_LOG_LIBRARY_SPDLOG) || \
		defined(KOTEK_USE_LOG_LIBRARY_CUSTOM)
	Set_LoggerMain(nullptr);
	Set_LoggerMsvcOutput(nullptr);
	#endif

	p_manager->Set_Logger(nullptr);
	delete p_logger_manager;

	#if defined(KOTEK_USE_LOG_LIBRARY_SPDLOG)
	// Drops the registry's shared_ptr copies and flushes remaining sinks before
	// the process-wide leak checkpoint; no engine log call follows this module.
	spdlog::shutdown();
	#endif

	return true;
}

KOTEK_END_NAMESPACE_CORE
KOTEK_END_NAMESPACE_KOTEK
