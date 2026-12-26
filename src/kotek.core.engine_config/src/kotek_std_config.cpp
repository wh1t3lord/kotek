#include "../include/kotek_std_config.h"

KOTEK_BEGIN_NAMESPACE_KOTEK
KOTEK_BEGIN_NAMESPACE_CORE

namespace
{
	void command_line_invalid_value(const char* p_argument) noexcept
	{
		// Parsing runs before the logging module exists. Early diagnostics must
		// therefore use stderr directly instead of disappearing in a null logger.
		fprintf(stderr, "[command-line] invalid value ignored: %s\n",
			p_argument ? p_argument : "(null)");
	}

	bool command_line_parse_u32(const char* p_text, kun_ktk uint32_t maximum,
		kun_ktk uint32_t& result) noexcept
	{
		if (!p_text || p_text[0] == '\0')
			return false;

		kun_ktk uint32_t value = 0;
		for (const char* p_cursor = p_text; *p_cursor; ++p_cursor)
		{
			const char symbol = *p_cursor;
			if (symbol < '0' || symbol > '9')
				return false;

			const kun_ktk uint32_t digit =
				static_cast<kun_ktk uint32_t>(symbol - '0');
			if (digit > maximum || value > (maximum - digit) / 10u)
				return false;
			value = value * 10u + digit;
		}

		result = value;
		return true;
	}

	bool command_line_parse_fixed_step(
		const char* p_text, float& result) noexcept
	{
		if (!p_text || p_text[0] == '\0')
			return false;

		kun_ktk uint32_t whole = 0;
		kun_ktk uint32_t fraction = 0;
		kun_ktk uint32_t scale = 1;
		bool has_digit = false;
		const char* p_cursor = p_text;

		while (*p_cursor >= '0' && *p_cursor <= '9')
		{
			has_digit = true;
			const kun_ktk uint32_t digit =
				static_cast<kun_ktk uint32_t>(*p_cursor - '0');
			if (whole > 10u || (whole == 10u && digit != 0u))
				return false;
			whole = whole * 10u + digit;
			++p_cursor;
		}

		if (*p_cursor == '.')
		{
			++p_cursor;
			while (*p_cursor >= '0' && *p_cursor <= '9')
			{
				// Nine decimal places are ample for a float time step and make
				// conversion independent of locale and CRT strtod behavior.
				if (scale == 1000000000u)
					return false;
				has_digit = true;
				fraction = fraction * 10u +
					static_cast<kun_ktk uint32_t>(*p_cursor - '0');
				scale *= 10u;
				++p_cursor;
			}
		}

		if (!has_digit || *p_cursor != '\0' || whole > 10u)
			return false;

		const double value = static_cast<double>(whole) +
			static_cast<double>(fraction) / static_cast<double>(scale);
		if (value <= 0.0 || value > 10.0)
			return false;

		result = static_cast<float>(value);
		return result > 0.0f;
	}

	bool command_line_parse_log_level(
		const char* p_text, kun_ktk uint8_t& result) noexcept
	{
		if (!p_text)
			return false;
		if (strcmp(p_text, "trace") == 0)
			result = 0;
		else if (strcmp(p_text, "debug") == 0)
			result = 1;
		else if (strcmp(p_text, "info") == 0)
			result = 2;
		else if (strcmp(p_text, "warn") == 0 || strcmp(p_text, "warning") == 0)
			result = 3;
		else if (strcmp(p_text, "error") == 0)
			result = 4;
		else if (strcmp(p_text, "off") == 0)
			result = 5;
		else
			return false;
		return true;
	}

	bool command_line_parse_log_sinks(const char* p_text, bool& console,
		bool& file, bool& debug) noexcept
	{
		if (!p_text || p_text[0] == '\0')
			return false;
		if (strcmp(p_text, "all") == 0)
		{
			console = true;
			file = true;
			debug = true;
			return true;
		}
		if (strcmp(p_text, "none") == 0)
		{
			console = false;
			file = false;
			debug = false;
			return true;
		}

		bool parsed_console = false;
		bool parsed_file = false;
		bool parsed_debug = false;
		const char* p_token = p_text;
		for (;;)
		{
			const char* p_end = p_token;
			while (*p_end && *p_end != ',')
				++p_end;
			const kun_ktk size_t length =
				static_cast<kun_ktk size_t>(p_end - p_token);

			if ((length == 7 && strncmp(p_token, "console", 7) == 0))
				parsed_console = true;
			else if (length == 4 && strncmp(p_token, "file", 4) == 0)
				parsed_file = true;
			else if (length == 5 && strncmp(p_token, "debug", 5) == 0)
				parsed_debug = true;
			else
				return false;

			if (*p_end == '\0')
				break;
			p_token = p_end + 1;
		}

		console = parsed_console;
		file = parsed_file;
		debug = parsed_debug;
		return true;
	}

	bool command_line_valid_debug_group(const char* p_text) noexcept
	{
		if (!p_text)
			return false;

		kun_ktk size_t length = 0;
		for (; p_text[length] &&
			 length <= KOTEK_DEF_COMMAND_LINE_DEBUG_GROUP_MAX_LENGTH; ++length)
		{
			const char symbol = p_text[length];
			const bool alpha_numeric =
				(symbol >= 'a' && symbol <= 'z') ||
				(symbol >= 'A' && symbol <= 'Z') ||
				(symbol >= '0' && symbol <= '9');
			if (!alpha_numeric && symbol != '_' && symbol != '-' && symbol != '.')
				return false;
		}
		return length > 0 &&
			length <= KOTEK_DEF_COMMAND_LINE_DEBUG_GROUP_MAX_LENGTH;
	}
} // namespace

ktkFrameworkConfig::ktkFrameworkConfig(void) :
	m_fs_priority_list{}, m_fs_features_flag{}, m_argc{-1},
	m_argv{}, m_is_running{true}, m_frames_limit{0},
	m_plugins_template{false}, m_plugins_modules{false},
	m_help_requested{false}, m_log_file_specified{false}, m_log_file{},
	m_log_level{2}, m_log_console{true}, m_log_file_enabled{true},
	m_log_debug{true}, m_fullscreen{false}, m_vsync{true},
	m_headless{false}, m_monitor_index{0}, m_window_width{0},
	m_window_height{0}, m_seed_specified{false}, m_seed{0},
	m_fixed_time_step{0.0f}, m_exec_commands{}, m_exec_command_count{0},
	m_debug_all{false}, m_debug_groups{}, m_debug_group_count{0},
	m_engine_feature_flags{eEngineFeature::kEngine_Feature_None
    },
	m_engine_feature_render_flags{
		eEngineFeatureRender::  kEngine_Feature_Render_None
	},
	m_engine_feature_sdk_flags{
		eEngineFeatureSDK::kEngine_Feature_SDK_None
	},
	m_engine_feature_renderer_flags{
		eEngineFeatureRenderer::kEngine_Feature_Renderer_None
	},
	m_engine_feature_renderer_vendor_flags{
		eEngineFeatureRendererVendor::kNone
	},
	m_engine_feature_window_flags{
		eEngineFeatureWindow::kEngine_Feature_Window_None
	},
	m_video_memory_for_initialize{}
{
	this->m_user_engine_library_callbacks.resize(
		static_cast<kun_ktk uint8_t>(eUserEngineLibraryCallbacks::kEndOfEnum));
}

ktkFrameworkConfig::~ktkFrameworkConfig(void) {}

void ktkFrameworkConfig::Initialize() {}

void ktkFrameworkConfig::Shutdown(void) {}

bool ktkFrameworkConfig::IsFeatureEnabled(eEngineFeature id
) const noexcept
{
	return (this->m_engine_feature_flags & id) == id;
}

bool ktkFrameworkConfig::IsFeatureEnabled(eEngineFeatureRender id
) const noexcept
{
	return (this->m_engine_feature_render_flags & id) == id;
}

bool ktkFrameworkConfig::IsFeatureEnabled(eEngineFeatureRenderer id
) const noexcept
{
	return (this->m_engine_feature_renderer_flags & id) == id;
}

bool ktkFrameworkConfig::IsFeatureEnabled(eEngineFeatureSDK id
) const noexcept
{
	return (this->m_engine_feature_sdk_flags & id) == id;
}

bool ktkFrameworkConfig::IsFeatureEnabled(eEngineFeatureWindow id
) const noexcept
{
	return (this->m_engine_feature_window_flags & id) == id;
}

bool ktkFrameworkConfig::IsFeatureEnabled(
	eEngineFeatureRendererVendor id
) const noexcept
{
	return (this->m_engine_feature_renderer_vendor_flags & id
	       ) == id;
}

void ktkFrameworkConfig::SetFeatureStatus(
	eEngineFeature id, bool status
) noexcept
{
	if (status)
	{
		this->m_engine_feature_flags |= id;
	}
	else
	{
		this->m_engine_feature_flags &= ~id;
	}
}

void ktkFrameworkConfig::SetFeatureStatus(
	eEngineFeatureRender id, bool status
) noexcept
{
	if (status)
	{
		this->m_engine_feature_render_flags |= id;
	}
	else
	{
		this->m_engine_feature_render_flags &= ~id;
	}
}

void ktkFrameworkConfig::SetFeatureStatus(
	eEngineFeatureRenderer id, bool status
) noexcept
{
	if (status)
	{
		if (eEngineFeatureRenderer::
		        kEngine_Feature_Renderer_None == id)
		{
			this->m_engine_feature_renderer_flags = id;
		}
		else
		{
			this->m_engine_feature_renderer_flags |= id;

			if (id ==
			    eEngineFeatureRenderer::
			        kEngine_Feature_Renderer_OpenGL_Latest)
			{
				this->SetFeatureStatus(
					eEngineSupportedRenderer::kOpenGL_Latest,
					true
				);
			}
			else if (id ==
			         eEngineFeatureRenderer::
			             kEngine_Feature_Renderer_Vulkan_Latest)
			{
				this->SetFeatureStatus(
					eEngineSupportedRenderer::kVulkan_Latest,
					true
				);
			}
			else if (id ==
			         eEngineFeatureRenderer::
			             kEngine_Feature_Renderer_DirectX_Latest)
			{
				this->SetFeatureStatus(
					eEngineSupportedRenderer::kDirectX_Latest,
					true
				);
			}
			else if (id ==
			         eEngineFeatureRenderer::
			             kEngine_Feature_Renderer_OpenGLES_Latest)
			{
				this->SetFeatureStatus(
					eEngineSupportedRenderer::kOpenGLES_Latest,
					true
				);
			}
		}
	}
	else
	{
		this->m_engine_feature_renderer_flags &= ~id;
	}
}

void ktkFrameworkConfig::SetFeatureStatus(
	eEngineFeatureSDK id, bool status
) noexcept
{
	if (status)
	{
		this->m_engine_feature_sdk_flags |= id;
	}
	else
	{
		this->m_engine_feature_sdk_flags &= ~id;
	}
}

void ktkFrameworkConfig::SetFeatureStatus(
	eEngineFeatureWindow id, bool status
) noexcept
{
	if (status)
	{
		this->m_engine_feature_window_flags |= id;
	}
	else
	{
		this->m_engine_feature_window_flags &= ~id;
	}
}

void ktkFrameworkConfig::SetFeatureStatus(
	eEngineSupportedRenderer version, bool status
) noexcept
{
	if (status)
		this->m_version_renderer =
			static_cast<kun_ktk enum_base_t>(version);
	else
		this->m_version_renderer =
			static_cast<kun_ktk enum_base_t>(
				eEngineSupportedRenderer::kUnknown
			);
}

void ktkFrameworkConfig::SetFeatureStatus(
	const ktk_vector<
		eEngineSupportedRenderer,
		KOTEK_DEF_FALLBACK_RENDERERS_VERSIONS_COUNT>&
		fallback_versions
) noexcept
{
	this->m_fallback_renderers_versions = fallback_versions;
}

void ktkFrameworkConfig::SetFeatureStatus(
	const ktk_vector<
		eEngineFeatureRenderer,
		KOTEK_DEF_FALLBACK_RENDERERS_COUNT>& gapis
) noexcept
{
	this->m_fallback_renderers = gapis;
}

void ktkFrameworkConfig::SetFeatureStatus(
	eEngineFeatureRendererVendor vendor, bool status
) noexcept
{
	if (status)
	{
		this->m_engine_feature_renderer_vendor_flags |= vendor;
	}
	else
	{
		this->m_engine_feature_renderer_vendor_flags &= ~vendor;
	}
}

eEngineFeature ktkFrameworkConfig::GetEngineFeature(void
) const noexcept
{
	return this->m_engine_feature_flags;
}

eEngineFeatureRender
ktkFrameworkConfig::GetEngineFeatureRender(void) const noexcept
{
	return this->m_engine_feature_render_flags;
}

eEngineFeatureRenderer
ktkFrameworkConfig::GetEngineFeatureRenderer(void) const noexcept
{
	return this->m_engine_feature_renderer_flags;
}

eEngineFeatureSDK ktkFrameworkConfig::GetEngineFeatureSDK(void
) const noexcept
{
	return this->m_engine_feature_sdk_flags;
}

eEngineFeatureWindow
ktkFrameworkConfig::GetEngineFeatureWindow(void) const noexcept
{
	return this->m_engine_feature_window_flags;
}

eEngineSupportedRenderer
ktkFrameworkConfig::GetRendererVersionEnum(void) const noexcept
{
	return static_cast<eEngineSupportedRenderer>(
		this->m_version_renderer
	);
}

kun_ktk enum_base_t ktkFrameworkConfig::GetRendererVersion(void
) const noexcept
{
	return this->m_version_renderer;
}

const ktk_vector<
	eEngineFeatureRenderer,
	KOTEK_DEF_FALLBACK_RENDERERS_COUNT>&
ktkFrameworkConfig::GetFallbackRendereres(void) const noexcept
{
	return this->m_fallback_renderers;
}

const ktk_vector<
	eEngineSupportedRenderer,
	KOTEK_DEF_FALLBACK_RENDERERS_VERSIONS_COUNT>&
ktkFrameworkConfig::GetFallbackRendererVersions(void
) const noexcept
{
	return this->m_fallback_renderers_versions;
}

kun_ktk cstring ktkFrameworkConfig::GetRenderName(void
) const noexcept
{
	return helper::Translate_EngineSupportedRenderer(
		this->GetRendererVersionEnum()
	);
}

/*
eEngineFeature ktkFrameworkConfig::GetRenderFeature(void) const
noexcept
{
    eEngineFeature result =
eEngineFeature::kEngine_Feature_Unknown;

    int validation_count = 0;

    if (this->IsFeatureEnabled(
            eEngineFeature::kEngine_Feature_Renderer_OpenGL3_3))
    {
        ++validation_count;
        result =
eEngineFeature::kEngine_Feature_Renderer_OpenGL3_3;
    }
    else if (this->IsFeatureEnabled(
                 eEngineFeature::kEngine_Feature_Renderer_OpenGL4_6))
    {
        ++validation_count;
        result =
eEngineFeature::kEngine_Feature_Renderer_OpenGL4_6;
    }
    else if (this->IsFeatureEnabled(
                 eEngineFeature::kEngine_Feature_Renderer_Vulkan))
    {
        ++validation_count;
        result =
eEngineFeature::kEngine_Feature_Renderer_Vulkan;
    }
    else if (this->IsFeatureEnabled(
                 eEngineFeature::kEngine_Feature_Renderer_DirectX_12))
    {
        ++validation_count;
        result =
eEngineFeature::kEngine_Feature_Renderer_DirectX_12;
    }
    else if (this->IsFeatureEnabled(
                 eEngineFeature::kEngine_Feature_Renderer_DirectX_11))
    {
        ++validation_count;
        result =
eEngineFeature::kEngine_Feature_Renderer_DirectX_11;
    }
    else if (this->IsFeatureEnabled(
                 eEngineFeature::kEngine_Feature_Renderer_DirectX_10))
    {
        ++validation_count;
        result =
eEngineFeature::kEngine_Feature_Renderer_DirectX_10;
    }
    else if (this->IsFeatureEnabled(
                 eEngineFeature::kEngine_Feature_Renderer_DirectX_9))
    {
        ++validation_count;
        result =
eEngineFeature::kEngine_Feature_Renderer_DirectX_9;
    }
    else if (this->IsFeatureEnabled(
                 eEngineFeature::kEngine_Feature_Renderer_DirectX_8))
    {
        ++validation_count;
        result =
eEngineFeature::kEngine_Feature_Renderer_DirectX_8;
    }
    else if (this->IsFeatureEnabled(
                 eEngineFeature::kEngine_Feature_Renderer_DirectX_7))
    {
        ++validation_count;
        result =
eEngineFeature::kEngine_Feature_Renderer_DirectX_7;
    }
    else if (this->IsFeatureEnabled(
                 eEngineFeature::kEngine_Feature_Renderer_Software))
    {
        ++validation_count;
        result =
eEngineFeature::kEngine_Feature_Renderer_Software;
    }

    KOTEK_ASSERT(
        validation_count > 0, "you must have some initialized
renderer!");

    KOTEK_ASSERT(validation_count == 1,
        "You can't have more than one initialized renderer.");

    return result;
}
*/

bool ktkFrameworkConfig::IsCurrentRenderLegacy(void) const noexcept
{
	return !this->IsCurrentRenderModern();
}

bool ktkFrameworkConfig::IsCurrentRenderModern(void) const noexcept
{
	auto render_type = this->GetEngineFeatureRenderer();

	bool status{};

	switch (this->m_engine_feature_renderer_flags)
	{
	case eEngineFeatureRenderer::
		kEngine_Feature_Renderer_OpenGL_Latest:
	{
		KOTEK_ASSERT(
			this->GetRendererVersionEnum() ==
				eEngineSupportedRenderer::kOpenGL_Latest,
			"something is wrong! Your specified renderer is "
			"OpenGL latest and "
			"your version must be kOpenGL_Latest, but it is "
			"not true!"
		);

		status = true;
	}
	case eEngineFeatureRenderer::
		kEngine_Feature_Renderer_OpenGL_SpecifiedByUser:
	{
		if (this->GetRendererVersionEnum() ==
		    eEngineSupportedRenderer::kOpenGL_Latest)
			status = true;
	}
	case eEngineFeatureRenderer::
		kEngine_Feature_Renderer_DirectX_Latest:
	{
		KOTEK_ASSERT(
			this->GetRendererVersionEnum() ==
				eEngineSupportedRenderer::kDirectX_Latest,
			"something is wrong! your specified renderer is "
			"DirectX latest and "
			"your version must be kDirectX_Latest, but it is "
			"not true!"
		);

		status = true;
	}
	case eEngineFeatureRenderer::
		kEngine_Feature_Renderer_DirectX_SpecifiedByUser:
	{
		if (this->GetRendererVersionEnum() ==
		    eEngineSupportedRenderer::kDirectX_Latest)
			status = true;
	}
	case eEngineFeatureRenderer::
		kEngine_Feature_Renderer_Vulkan_Latest:
	{
		KOTEK_ASSERT(
			this->GetRendererVersionEnum() ==
				eEngineSupportedRenderer::kVulkan_Latest,
			"something is wrong! you specified renderer as "
			"Vulkan Latest and "
			"your version must be kVulkan_Latest but it is not "
			"that!"
		);

		status = true;
	}
	case eEngineFeatureRenderer::
		kEngine_Feature_Renderer_Vulkan_SpecifiedByUser:
	{
		if (this->GetRendererVersionEnum() ==
		    eEngineSupportedRenderer::kVulkan_Latest)
			status = true;
	}
	}

	return status;
}

int ktkFrameworkConfig::GetARGC(void) const noexcept
{
	return this->m_argc;
}

void ktkFrameworkConfig::SetARGC(int count_of_arguments) noexcept
{
	this->m_argc = count_of_arguments;
}

char** ktkFrameworkConfig::GetARGV(void) const noexcept
{
	return this->m_argv;
}

void ktkFrameworkConfig::SetARGV(char** p_char) noexcept
{
	this->m_argv = p_char;
	this->Parse_CommandLine();
}

bool ktkFrameworkConfig::IsContainsConsoleCommandLineArgument(
	const kun_ktk cstring& your_argument
) const noexcept
{
	/* TODO: delete this because it was for vector
	return
	std::find_if(this->m_parsed_command_line_arguments.begin(),
	           this->m_parsed_command_line_arguments.end(),
	           [your_argument](const kun_ktk cstring& argument)
	-> bool
	           {
	               kun_ktk cstring_view wrapped_argument =
	your_argument.c_str(); return argument == wrapped_argument;
	           }) !=
	this->m_parsed_command_line_arguments.end();*/

	return this->m_parsed_command_line_arguments.find(
			   your_argument
		   ) != this->m_parsed_command_line_arguments.end();
}

bool ktkFrameworkConfig::IsUserSpecifiedValidRenderer(void
) const noexcept
{
	kun_ktk size_t validation{0};
	for (const auto& argument :
	     this->m_parsed_command_line_arguments)
	{
		if (argument.starts_with(KOTEK_TEXTU("--render_")))
		{
			++validation;
		}
	}

	KOTEK_ASSERT(
		validation <= 1,
		"something is wrong and your command line contains "
		"more than one "
		"--render_renderername_verison or "
		"--render_renderernameversion_subversion"
	);

	return validation <= 1;
}

bool ktkFrameworkConfig::
	IsUserSpecifiedRendererOpenGLInCommandLine(void
    ) const noexcept
{
	KOTEK_ASSERT(
		this->IsUserSpecifiedValidRenderer(), "bad user! bad!"
	);

	bool result{};

	for (const auto& argument :
	     this->m_parsed_command_line_arguments)
	{
		if (argument.starts_with(KOTEK_TEXTU("--render_gl")))
		{
			result = true;
			break;
		}
	}

	return result;
}

bool ktkFrameworkConfig::
	IsUserSpecifiedRendererDirectXInCommandLine(void
    ) const noexcept
{
	KOTEK_ASSERT(
		this->IsUserSpecifiedValidRenderer(), "bad user! bad!"
	);

	bool result{};

	for (const auto& argument :
	     this->m_parsed_command_line_arguments)
	{
		if (argument.starts_with(KOTEK_TEXTU("--render_dx")))
		{
			result = true;
			break;
		}
	}

	return result;
}

bool ktkFrameworkConfig::
	IsUserSpecifiedRendererVulkanInCommandLine(void
    ) const noexcept
{
	KOTEK_ASSERT(
		this->IsUserSpecifiedValidRenderer(), "bad user! bad!"
	);

	bool result{};

	for (const auto& argument :
	     this->m_parsed_command_line_arguments)
	{
		if (argument.starts_with(KOTEK_TEXTU("--render_vk")))
		{
			result = true;
			break;
		}
	}

	return result;
}

eEngineSupportedRenderer
ktkFrameworkConfig::GetRendererVersionFromCommandLine(void
) const noexcept
{
	KOTEK_ASSERT(
		this->IsUserSpecifiedValidRenderer(),
		"you must specify only one renderer or only one "
		"version for that "
		"renderer"
	);

	eEngineSupportedRenderer result{
		eEngineSupportedRenderer::kUnknown
	};

	kun_ktk size_t validation{};

	if (this->m_parsed_command_line_arguments.find(
			kConsoleCommandArg_Render_Vulkan1_0
		) != this->m_parsed_command_line_arguments.end())
	{
		++validation;
		result = eEngineSupportedRenderer::kVulkan_1_0;
	}
	else if (this->m_parsed_command_line_arguments.find(
				 kConsoleCommandArg_Render_Vulkan1_1
			 ) != this->m_parsed_command_line_arguments.end())
	{
		++validation;
		result = eEngineSupportedRenderer::kVulkan_1_1;
	}
	else if (this->m_parsed_command_line_arguments.find(
				 kConsoleCommandArg_Render_Vulkan1_2
			 ) != this->m_parsed_command_line_arguments.end())
	{
		++validation;
		result = eEngineSupportedRenderer::kVulkan_1_2;
	}
	else if (this->m_parsed_command_line_arguments.find(
				 kConsoleCommandArg_Render_Vulkan1_3
			 ) != this->m_parsed_command_line_arguments.end())
	{
		++validation;
		result = eEngineSupportedRenderer::kVulkan_1_3;
	}
	else if (this->m_parsed_command_line_arguments.find(
				 kConsoleCommandArg_Render_Vulkan_Latest
			 ) != this->m_parsed_command_line_arguments.end())
	{
		++validation;
		result = eEngineSupportedRenderer::kVulkan_Latest;
	}
	else if (this->m_parsed_command_line_arguments.find(
				 kConsoleCommandArg_Render_OpenGL3_3
			 ) != this->m_parsed_command_line_arguments.end())
	{
		++validation;
		result = eEngineSupportedRenderer::kOpenGL_3_3;
	}
	else if (this->m_parsed_command_line_arguments.find(
				 kConsoleCommandArg_Render_OpenGL4_6
			 ) != this->m_parsed_command_line_arguments.end())
	{
		++validation;
		result = eEngineSupportedRenderer::kOpenGL_4_6;
	}
	else if (this->m_parsed_command_line_arguments.find(
				 kConsoleCommandArg_Render_OpenGL_Latest
			 ) != this->m_parsed_command_line_arguments.end())
	{
		++validation;
		result = eEngineSupportedRenderer::kOpenGL_Latest;
	}
	else if (this->m_parsed_command_line_arguments.find(
				 kConsoleCommandArg_Render_DirectX12
			 ) != this->m_parsed_command_line_arguments.end())
	{
		++validation;
		result = eEngineSupportedRenderer::kDirectX_12;
	}
	else if (this->m_parsed_command_line_arguments.find(
				 kConsoleCommandArg_Render_DirectX11
			 ) != this->m_parsed_command_line_arguments.end())
	{
		++validation;
		result = eEngineSupportedRenderer::kDirectX_11;
	}
	else if (this->m_parsed_command_line_arguments.find(
				 kConsoleCommandArg_Render_DirectX10
			 ) != this->m_parsed_command_line_arguments.end())
	{
		++validation;
		result = eEngineSupportedRenderer::kDirectX_10;
	}
	else if (this->m_parsed_command_line_arguments.find(
				 kConsoleCommandArg_Render_DirectX9
			 ) != this->m_parsed_command_line_arguments.end())
	{
		++validation;
		result = eEngineSupportedRenderer::kDirectX_9;
	}
	else if (this->m_parsed_command_line_arguments.find(
				 kConsoleCommandArg_Render_DirectX8
			 ) != this->m_parsed_command_line_arguments.end())
	{
		++validation;
		result = eEngineSupportedRenderer::kDirectX_8;
	}
	else if (this->m_parsed_command_line_arguments.find(
				 kConsoleCommandArg_Render_DirectX7
			 ) != this->m_parsed_command_line_arguments.end())
	{
		++validation;
		result = eEngineSupportedRenderer::kDirectX_7;
	}
	else if (this->m_parsed_command_line_arguments.find(
				 kConsoleCommandArg_Render_DirectX_Latest
			 ) != this->m_parsed_command_line_arguments.end())
	{
		++validation;
		result = eEngineSupportedRenderer::kDirectX_Latest;
	}
	else if (this->m_parsed_command_line_arguments.find(
				 kConsoleCommandArg_Render_OpenGLES1_0
			 ) != this->m_parsed_command_line_arguments.end())
	{
		++validation;
		result = eEngineSupportedRenderer::kOpenGLES_1;
	}
	else if (this->m_parsed_command_line_arguments.find(
				 kConsoleCommandArg_Render_OpenGLES2_0
			 ) != this->m_parsed_command_line_arguments.end())
	{
		++validation;
		result = eEngineSupportedRenderer::kOpenGLES_2;
	}
	else if (this->m_parsed_command_line_arguments.find(
				 kConsoleCommandArg_Render_OpenGLES3_0
			 ) != this->m_parsed_command_line_arguments.end())
	{
		++validation;
		result = eEngineSupportedRenderer::kOpenGLES_3_0;
	}
	else if (this->m_parsed_command_line_arguments.find(
				 kConsoleCommandArg_Render_OpenGLES3_1
			 ) != this->m_parsed_command_line_arguments.end())
	{
		++validation;
		result = eEngineSupportedRenderer::kOpenGLES_3_1;
	}
	else if (this->m_parsed_command_line_arguments.find(
				 kConsoleCommandArg_Render_OpenGLES3_2
			 ) != this->m_parsed_command_line_arguments.end())
	{
		++validation;
		result = eEngineSupportedRenderer::kOpenGLES_3_2;
	}
	else if (this->m_parsed_command_line_arguments.find(
				 kConsoleCommandArg_Render_OpenGLES_Latest
			 ) != this->m_parsed_command_line_arguments.end())
	{
		++validation;
		result = eEngineSupportedRenderer::kOpenGLES_Latest;
	}

	KOTEK_ASSERT(
		validation <= 1,
		"something is terribly wrong and you have more than "
		"one renderer or "
		"renderer versions"
	);

	return result;
}

bool ktkFrameworkConfig::IsApplicationWorking(void) const noexcept
{
	return this->m_is_running;
}

kun_ktk uint32_t ktkFrameworkConfig::Get_FramesLimit(void) const noexcept
{
	return this->m_frames_limit;
}

bool ktkFrameworkConfig::Is_PluginsTemplateRequested(void) const noexcept
{
	return this->m_plugins_template;
}

bool ktkFrameworkConfig::Is_PluginsModulesRequested(void) const noexcept
{
	return this->m_plugins_modules;
}

bool ktkFrameworkConfig::Is_HelpRequested(void) const noexcept
{
	return this->m_help_requested;
}

bool ktkFrameworkConfig::Is_LogFileSpecified(void) const noexcept
{
	return this->m_log_file_specified;
}

const char* ktkFrameworkConfig::Get_LogFile(void) const noexcept
{
	return this->m_log_file.c_str();
}

kun_ktk uint8_t ktkFrameworkConfig::Get_LogLevel(void) const noexcept
{
	return this->m_log_level;
}

bool ktkFrameworkConfig::Is_LogConsoleEnabled(void) const noexcept
{
	return this->m_log_console;
}

bool ktkFrameworkConfig::Is_LogFileEnabled(void) const noexcept
{
	return this->m_log_file_enabled;
}

bool ktkFrameworkConfig::Is_LogDebugEnabled(void) const noexcept
{
	return this->m_log_debug;
}

kun_ktk uint8_t ktkFrameworkConfig::Get_ExecCommandCount(void) const noexcept
{
	return this->m_exec_command_count;
}

const char* ktkFrameworkConfig::Get_ExecCommand(
	kun_ktk uint8_t index) const noexcept
{
	if (index >= this->m_exec_command_count)
	{
		return "";
	}

	return this->m_exec_commands[index].c_str();
}

bool ktkFrameworkConfig::Is_FullscreenMode(void) const noexcept
{
	return this->m_fullscreen;
}

bool ktkFrameworkConfig::Is_VSyncEnabled(void) const noexcept
{
	return this->m_vsync;
}

bool ktkFrameworkConfig::Is_Headless(void) const noexcept
{
	return this->m_headless;
}

kun_ktk uint8_t ktkFrameworkConfig::Get_MonitorIndex(void) const noexcept
{
	return this->m_monitor_index;
}

kun_ktk uint16_t ktkFrameworkConfig::Get_WindowWidth(void) const noexcept
{
	return this->m_window_width;
}

kun_ktk uint16_t ktkFrameworkConfig::Get_WindowHeight(void) const noexcept
{
	return this->m_window_height;
}

bool ktkFrameworkConfig::Is_SeedSpecified(void) const noexcept
{
	return this->m_seed_specified;
}

kun_ktk uint32_t ktkFrameworkConfig::Get_Seed(void) const noexcept
{
	return this->m_seed;
}

float ktkFrameworkConfig::Get_FixedTimeStep(void) const noexcept
{
	return this->m_fixed_time_step;
}

bool ktkFrameworkConfig::Is_DebugGroupEnabled(
	const char* p_group) const noexcept
{
	if (!p_group || p_group[0] == '\0')
		return false;
	if (this->m_debug_all)
		return true;

	for (kun_ktk uint8_t i = 0; i < this->m_debug_group_count; ++i)
	{
		if (strcmp(this->m_debug_groups[i].c_str(), p_group) == 0)
			return true;
	}
	return false;
}

void ktkFrameworkConfig::SetApplicationWorking(bool status
) noexcept
{
	this->m_is_running = status;
}

void ktkFrameworkConfig::Set_UserLibrary(
	const ktk_filesystem_path& path_to_library
) noexcept
{
	this->m_user_dll =
		kun_ktk dll::shared_library(path_to_library.c_str());
}

void* ktkFrameworkConfig::Get_UserLibrary(void) noexcept
{
	return &this->m_user_dll;
}

// TODO: finish this
kun_ktk size_t ktkFrameworkConfig::Get_VideoMemoryTotal(void
) const noexcept
{
	return 0;
}

kun_ktk size_t ktkFrameworkConfig::Get_VideoMemoryForInitialize(
	void
) const noexcept
{
	return this->m_video_memory_for_initialize;
}

void ktkFrameworkConfig::Set_VideoMemoryForInitialize(
	kun_ktk size_t value
) noexcept
{
	this->m_video_memory_for_initialize = value;
}

void ktkFrameworkConfig::Parse_CommandLine(void) noexcept
{
	KOTEK_ASSERT(this->m_argc >= 0,
		"you must set a non-negative argc before calling SetARGV");
	if (this->m_argc < 0 || (this->m_argc > 0 && !this->m_argv))
		return;

	// SetARGV is a repeatable parse operation, not an append operation. Reset
	// every derived field so a second parse cannot leak values from the first.
	this->m_frames_limit = 0;
	this->m_plugins_template = false;
	this->m_plugins_modules = false;
	this->m_help_requested = false;
	this->m_log_file_specified = false;
	this->m_log_file.clear();
	this->m_log_level = 2;
	this->m_log_console = true;
	this->m_log_file_enabled = true;
	this->m_log_debug = true;
	this->m_fullscreen = false;
	this->m_vsync = true;
	this->m_headless = false;
	this->m_monitor_index = 0;
	this->m_window_width = 0;
	this->m_window_height = 0;
	this->m_seed_specified = false;
	this->m_seed = 0;
	this->m_fixed_time_step = 0.0f;
	this->m_exec_command_count = 0;
	this->m_debug_all = false;
	this->m_debug_group_count = 0;
	this->m_parsed_command_line_arguments.clear();

	int bounded_argc = this->m_argc;
	if (bounded_argc > KOTEK_DEF_COMMAND_LINE_ARGUMENTS_COUNT)
	{
		bounded_argc = KOTEK_DEF_COMMAND_LINE_ARGUMENTS_COUNT;
		fprintf(stderr,
			"[command-line] exact-flag lookup is limited to the first %u arguments\n",
			static_cast<unsigned>(KOTEK_DEF_COMMAND_LINE_ARGUMENTS_COUNT));
	}

	for (int i = 0; i < bounded_argc; ++i)
	{
		// The legacy exact-lookup container stores cstring<256>. Overlong
		// values still go through their bounded typed parsers below, but must
		// not trip the static string's assignment assert during set insertion.
		if (this->m_argv[i] &&
			strlen(this->m_argv[i]) <=
				KOTEK_DEF_COMMAND_LINE_EXACT_ARGUMENT_MAX_LENGTH)
			this->m_parsed_command_line_arguments.insert(this->m_argv[i]);
	}

	this->m_plugins_template =
		this->m_parsed_command_line_arguments.find(
			kConsoleCommandArg_Kotek_Plugins_Template) !=
		this->m_parsed_command_line_arguments.end();
	this->m_plugins_modules =
		this->m_parsed_command_line_arguments.find(
			kConsoleCommandArg_Kotek_Plugins_Modules) !=
		this->m_parsed_command_line_arguments.end();
	this->m_help_requested =
		this->m_parsed_command_line_arguments.find(
			kConsoleCommandArg_Kotek_Help) !=
		this->m_parsed_command_line_arguments.end();

	// Conflict resolution is deterministic and independent of argument order:
	// explicit windowed and explicit vsync win their respective conflicts.
	this->m_fullscreen =
		this->m_parsed_command_line_arguments.find(
			kConsoleCommandArg_Fullscreen) !=
			this->m_parsed_command_line_arguments.end() &&
		this->m_parsed_command_line_arguments.find(
			kConsoleCommandArg_Windowed) ==
			this->m_parsed_command_line_arguments.end();
	this->m_vsync =
		this->m_parsed_command_line_arguments.find(
			kConsoleCommandArg_NoVSync) ==
			this->m_parsed_command_line_arguments.end() ||
		this->m_parsed_command_line_arguments.find(
			kConsoleCommandArg_VSync) !=
			this->m_parsed_command_line_arguments.end();
	this->m_headless =
		this->m_parsed_command_line_arguments.find(
			kConsoleCommandArg_Headless) !=
		this->m_parsed_command_line_arguments.end();

	// --render_nri_dx12 maps onto the DirectX feature slot before the CMake
	// startup default is applied by the engine-config module initializer.
	if (this->m_parsed_command_line_arguments.find(
			kConsoleCommandArg_Render_NRI_DX12) !=
		this->m_parsed_command_line_arguments.end())
	{
		this->SetFeatureStatus(
			eEngineFeatureRenderer::kEngine_Feature_Renderer_DirectX_SpecifiedByUser,
			true);
		this->SetFeatureStatus(eEngineSupportedRenderer::kDirectX_Latest, true);
	}

	for (int i = 0; i < this->m_argc; ++i)
	{
		const char* p_argument = this->m_argv[i];
		if (!p_argument)
			continue;

		kun_ktk uint32_t unsigned_value = 0;
		if (strncmp(p_argument, "--kotek_frames=", 15) == 0)
		{
			if (command_line_parse_u32(p_argument + 15, 0xFFFFFFFFu,
					unsigned_value))
				this->m_frames_limit = unsigned_value;
			else
				command_line_invalid_value(p_argument);
			continue;
		}
		if (strncmp(p_argument, "--width=", 8) == 0)
		{
			if (command_line_parse_u32(p_argument + 8, 65535u, unsigned_value) &&
				unsigned_value > 0)
				this->m_window_width =
					static_cast<kun_ktk uint16_t>(unsigned_value);
			else
				command_line_invalid_value(p_argument);
			continue;
		}
		if (strncmp(p_argument, "--height=", 9) == 0)
		{
			if (command_line_parse_u32(p_argument + 9, 65535u, unsigned_value) &&
				unsigned_value > 0)
				this->m_window_height =
					static_cast<kun_ktk uint16_t>(unsigned_value);
			else
				command_line_invalid_value(p_argument);
			continue;
		}
		if (strncmp(p_argument, "--monitor=", 10) == 0)
		{
			if (command_line_parse_u32(p_argument + 10, 255u, unsigned_value))
				this->m_monitor_index =
					static_cast<kun_ktk uint8_t>(unsigned_value);
			else
				command_line_invalid_value(p_argument);
			continue;
		}
		if (strncmp(p_argument, "--seed=", 7) == 0)
		{
			if (command_line_parse_u32(p_argument + 7, 0xFFFFFFFFu,
					unsigned_value))
			{
				this->m_seed = unsigned_value;
				this->m_seed_specified = true;
			}
			else
				command_line_invalid_value(p_argument);
			continue;
		}
		if (strncmp(p_argument, "--fixed_step=", 13) == 0)
		{
			float fixed_step = 0.0f;
			if (command_line_parse_fixed_step(p_argument + 13, fixed_step))
				this->m_fixed_time_step = fixed_step;
			else
				command_line_invalid_value(p_argument);
			continue;
		}
		if (strncmp(p_argument, "--log_file=", 11) == 0)
		{
			const char* p_path = p_argument + 11;
			const kun_ktk size_t length = strlen(p_path);
			if (length > 0 &&
				length <= KOTEK_DEF_COMMAND_LINE_LOG_PATH_MAX_LENGTH)
			{
				this->m_log_file = p_path;
				this->m_log_file_specified = true;
			}
			else
				command_line_invalid_value(p_argument);
			continue;
		}
		if (strncmp(p_argument, "--log_level=", 12) == 0)
		{
			kun_ktk uint8_t level = 2;
			if (command_line_parse_log_level(p_argument + 12, level))
				this->m_log_level = level;
			else
				command_line_invalid_value(p_argument);
			continue;
		}
		if (strncmp(p_argument, "--log_sinks=", 12) == 0)
		{
			bool console = true;
			bool file = true;
			bool debug = true;
			if (command_line_parse_log_sinks(
					p_argument + 12, console, file, debug))
			{
				this->m_log_console = console;
				this->m_log_file_enabled = file;
				this->m_log_debug = debug;
			}
			else
				command_line_invalid_value(p_argument);
			continue;
		}
		if (strncmp(p_argument, "--exec=", 7) == 0)
		{
			const char* p_command = p_argument + 7;
			const kun_ktk size_t length = strlen(p_command);
			if (length == 0 ||
				length > KOTEK_DEF_COMMAND_LINE_EXEC_COMMAND_MAX_LENGTH)
			{
				command_line_invalid_value(p_argument);
			}
			else if (this->m_exec_command_count <
				KOTEK_DEF_COMMAND_LINE_ARGUMENTS_COUNT)
			{
				this->m_exec_commands[this->m_exec_command_count] = p_command;
				++this->m_exec_command_count;
			}
			else
			{
				fprintf(stderr, "[command-line] --exec capacity reached: %s\n",
					p_argument);
			}
			continue;
		}
		if (strncmp(p_argument, "--debug=", 8) == 0)
		{
			const char* p_group = p_argument + 8;
			if (!command_line_valid_debug_group(p_group))
			{
				command_line_invalid_value(p_argument);
			}
			else if (strcmp(p_group, "none") == 0)
			{
				this->m_debug_all = false;
				this->m_debug_group_count = 0;
			}
			else if (strcmp(p_group, "all") == 0)
			{
				this->m_debug_all = true;
				this->m_debug_group_count = 0;
			}
			else if (!this->m_debug_all)
			{
				bool duplicate = false;
				for (kun_ktk uint8_t group = 0;
					 group < this->m_debug_group_count; ++group)
				{
					if (strcmp(this->m_debug_groups[group].c_str(), p_group) == 0)
					{
						duplicate = true;
						break;
					}
				}

				if (!duplicate &&
					this->m_debug_group_count <
						KOTEK_DEF_COMMAND_LINE_ARGUMENTS_COUNT)
				{
					this->m_debug_groups[this->m_debug_group_count] = p_group;
					++this->m_debug_group_count;
				}
				else if (!duplicate)
				{
					fprintf(stderr, "[command-line] --debug capacity reached: %s\n",
						p_argument);
				}
			}
		}
	}
}

eEngineFeatureRendererVendor
ktkFrameworkConfig::GetEngineFeatureRendererVendor(void
) const noexcept
{
	return this->m_engine_feature_renderer_vendor_flags;
}

const kun_ktk uint8_t* ktkFrameworkConfig::Get_FS_PriorityList(void
) const noexcept
{
	return m_fs_priority_list;
}

kun_ktk uint8_t ktkFrameworkConfig::Get_FS_PriorityListSize(void
) const noexcept
{
	kun_ktk uint8_t result = 0;

	for (kun_ktk uint8_t i = 0;
	     i < static_cast<kun_ktk uint8_t>(
				 eFileSystemPriorityType::kEndOfEnum
			 );
	     ++i)
	{
		if (this->m_fs_priority_list[i] ==
		    static_cast<kun_ktk uint8_t>(
				eFileSystemPriorityType::kAuto
			))
		{
			break;
		}

		++result;
	}

	return result;
}

kun_ktk uint16_t ktkFrameworkConfig::Get_FS_FeaturesFlag(void
) const noexcept
{
	return this->m_fs_features_flag;
}

const char* ktkFrameworkConfig::Get_UserLibrary_CallbackName(
	eUserEngineLibraryCallbacks callback_id
) const noexcept
{
	return this
		->m_user_engine_library_callbacks
			[static_cast<kun_ktk uint8_t>(callback_id)]
		.c_str();
}

const char* ktkFrameworkConfig::Get_UserLibrary_Name(void
) const noexcept
{
	return this->m_user_dll_name.c_str();
}

void ktkFrameworkConfig::Set_FS_PriorityList(
	const kun_ktk uint8_t (&arr)[static_cast<
		kun_ktk uint8_t>(eFileSystemPriorityType::kEndOfEnum)]
)
{
	// the list is DENSE from index 0 and kAuto-terminated; the pre-B2a
	// code counted entries != kAuto && != kEndOfEnum across the whole
	// array, and because kEndOfEnum aliased kZlib every kZlib entry was
	// silently dropped (the K25-documented sentinel collision) — with the
	// real sentinel the count is simply the prefix up to the first kAuto.
	// The WHOLE array is copied (not just the prefix) so a shorter new
	// list can never leave stale entries from a previous longer one —
	// Get_FS_PriorityListSize stops at the first kAuto.
#ifdef KOTEK_DEBUG
	bool was_terminated = false;

	for (kun_ktk uint8_t i = 0;
	     i < static_cast<kun_ktk uint8_t>(
				 eFileSystemPriorityType::kEndOfEnum
			 );
	     ++i)
	{
		if (arr[i] ==
		    static_cast<kun_ktk uint8_t>(eFileSystemPriorityType::kAuto))
		{
			was_terminated = true;
		}
		else
		{
			KOTEK_ASSERT(
				was_terminated == false,
				"the FS priority list must be dense and kAuto-terminated "
				"(zero-initialize the array and write entries from "
				"index 0)"
			);
		}
	}
#endif

	std::memcpy(
		this->m_fs_priority_list, arr, sizeof(this->m_fs_priority_list)
	);
}

void ktkFrameworkConfig::Set_FS_FeaturesFlag(kun_ktk uint16_t
                                              features)
{
	this->m_fs_features_flag = features;
}

void ktkFrameworkConfig::Set_UserLibrary_CallbackName(
	eUserEngineLibraryCallbacks callback_id,
	const ktk_cstring<
		KOTEK_DEF_USER_ENGINE_LIBRARY_CALLBACK_NAME_LENGTH>&
		name
)
{
	this->m_user_engine_library_callbacks
		[static_cast<kun_ktk uint8_t>(callback_id)] = name;
}

void ktkFrameworkConfig::Set_UserLibrary_Name(
	const ktk_cstring<
		KOTEK_DEF_USER_ENGINE_LIBRARY_NAME_LENGTH>& name
)
{
	this->m_user_dll_name = name;
}

void ktkPrintCommandLineHelp(void) noexcept
{
	// curated, living registry — add new flags here in the same commit that
	// adds their constant to kotek_std_constants.h (docs die when they drift)
	fprintf(stdout, "kotek command line flags:\n");
	fprintf(stdout, "  --editor                      start in editor mode (wxWidgets UI)\n");
	fprintf(stdout, "  --editor_imgui                start in editor mode (Dear ImGui UI)\n");
	fprintf(stdout, "  --no_splash                   skip the splash window on startup\n");
	fprintf(stdout, "  --kotek_frames=N              run exactly N frames then exit (0/absent = unlimited)\n");
	fprintf(stdout, "  --kotek_plugins_template      write plugins/plugins.template.json and exit 0\n");
	fprintf(stdout, "  --kotek_plugins_modules       write plugins/plugins.modules.json and exit 0\n");
	fprintf(stdout, "  --exec=\"<console command>\"    run after console registration; repeatable and ordered\n");
	fprintf(stdout, "  --kotek_help                  print this list and exit 0\n");
	fprintf(stdout, "  --log_file=<path>             log file (bare name = inside data_user)\n");
	fprintf(stdout, "  --log_level=<level>           trace, debug, info, warn, error or off (default info)\n");
	fprintf(stdout, "  --log_sinks=<set>             comma list: file,console,debug; aliases all and none\n");
	fprintf(stdout, "  --fullscreen                  start fullscreen on --monitor (default 0)\n");
	fprintf(stdout, "  --windowed                    start windowed; wins over --fullscreen\n");
	fprintf(stdout, "  --vsync                       enable vsync; default and wins over --novsync\n");
	fprintf(stdout, "  --novsync                     disable vsync\n");
	fprintf(stdout, "  --headless                    hide the main window; rendering and logic still run\n");
	fprintf(stdout, "  --monitor=N                   zero-based monitor index (default 0 = primary)\n");
	fprintf(stdout, "  --width=N                     window width in pixels (absent = monitor native)\n");
	fprintf(stdout, "  --height=N                    window height in pixels (absent = monitor native)\n");
	fprintf(stdout, "  --seed=N                      deterministic unsigned 32-bit seed for the game layer\n");
	fprintf(stdout, "  --fixed_step=SECONDS          fixed frame delta, e.g. 0.016666667 (absent = real time)\n");
	fprintf(stdout, "  --debug=GROUP                 enable a debug group; repeatable; all/none are special\n");
	fprintf(stdout, "  --render_<api>_<version>      renderer selection through the --render_* family\n");
	fprintf(stdout, "  --render_nri_dx12             use the NRI backend with D3D12\n");
}

KOTEK_END_NAMESPACE_CORE
KOTEK_END_NAMESPACE_KOTEK
