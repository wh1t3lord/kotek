#pragma once

#include <kotek.core.defines.static.os/include/kotek_core_defines_static_os.h>
#include <kotek.core.defines_dependent.text/include/kotek_core_defines_dependent_text.h>
#include <kotek.core.types.char/include/kotek_core_types_char.h>

/**
 * This section stands for all string constants that could be used by engine
 */
KOTEK_BEGIN_NAMESPACE_KOTEK
/**
 * Use these path's separator only if you don't use boost or std otherwise
 * use std::filesystem::path::preferred_separator
 */
#ifdef KOTEK_PLATFORM_WINDOWS
static const char kPathSeparator = '\\';
#else
static const char kPathSeparator = '/';
#endif

static const char* const kRenderer_OpenGLES_3_Name = "OpenGL ES 3";

/**
 * Constant expresses in string that it is OpenGL version 3.3
 */
static const char* const kRenderer_OpenGL3_3_Name = "OpenGL 3.3";

/**
 * Constant expresses in string that it is OpenGL version 2.0
 */
static const char* const kRenderer_OpenGL2_0_Name = "OpenGL 2.0";

/**
 * Constant expresses in string that it is OpenGL version 4.6
 */
static const char* const kRenderer_OpenGL4_6_Name = "OpenGL 4.6";

/**
 * Constant expresses in string that it is DirectX 7
 */
static const char* const kRenderer_DirectX_7_Name = "DirectX 7";

/**
 * Constant expresses in string that it is DirectX 8
 */
static const char* const kRenderer_DirectX_8_Name = "DirectX 8";

/**
 * Constant expresses in string that it is DirectX 9
 */
static const char* const kRenderer_DirectX_9_Name = "DirectX 9";

/**
 * Constant expresses in string that it is DirectX 10
 */
static const char* const kRenderer_DirectX_10_Name = "DirectX 10";

/**
 * Constant expresses in string that it is DirectX 11
 */
static const char* const kRenderer_DirectX_11_Name = "DirectX 11";

/**
 * Constant expresses in string that it is DirectX 12
 */
static const char* const kRenderer_DirectX_12_Name = "DirectX 12";

/**
 * Constant expresses in string that it is Vulkan
 */
static const char* const kRenderer_Vulkan_Name = "Vulkan";

/**
 * Constant expresses in string that it is Software renderer
 */
static const char* const kRenderer_Software_Name = "Software";

/**
 * Constant expresses in string that it is the bgfx renderer (the
 * backend-switchable raster library; zircon's only built-in raster backend)
 */
static const char* const kRenderer_BGFX_Name = "bgfx";

static const char* const kRenderer_Unknown_Name = "RENDERER_UNKNOWN";

/**
 * Constant expresses in string that it is a flag used in application
 * command argument list. Meaning is we use SDK. There's a difference
 * between SDK and SDK ImGui. If we say just SDK it means we use static
 * application based on OS buttons and UI and etc, but if we say SDK ImGui
 * its UI rendering based on concept of immediate GUI. In our case we use
 * ImGui library for implementing a such UI.
 *
 * It doesn't require to pass anything like logical true or false
 * (yes/no;on/off) (using whitespace). So it forces to use SDK.
 *
 * Syntax: --editor
 *
 * @attention if engine was built without KOTEK_USE_SDK the flag doesn't
 * have any power.
 *
 * @code
 * "--editor"
 * @endcode
 */
static const char* const kConsoleCommandArg_Editor = "--editor";

/**
 * Constant expresses in string that it is a flag used in application
 * command argument list. Meaning is we use SDK. There's a difference
 * between SDK and SDK ImGui. If we say just SDK it means we use static
 * application based on OS buttons and UI and etc, but if we say SDK ImGui
 * its UI rendering based on concept of immediate GUI. In our case we use
 * ImGui library for implementing a such UI.
 *
 * It doesn't require to pass anything like logical true or false
 * (yes/no;on/off) (using whitespace). So it forces to use SDK.
 *
 * Syntax: --editor_imgui
 *
 * @attention if engine was built without KOTEK_USE_SDK_IMGUI the flag
 * doesn't have any power.
 *
 * @code
 * "--editor_imgui"
 * @endcode
 */
static const char* const kConsoleCommandArg_Editor_ImGui = "--editor_imgui";

/// @brief removes splash window on startup of application
static const char* const kConsoleCommandArg_No_Splash = "--no_splash";

/// @brief \~english runs the application for exactly N frames and then exits
/// (smoke testing / CI): "--kotek_frames=300"; absent or 0 means unlimited
static const char* const kConsoleCommandArg_Kotek_Frames = "--kotek_frames=";

/// @brief \~english writes plugins/plugins.template.json (every known module
/// name with an empty dll field, ready to be filled as plugins.json —
/// plugin override registration variant B, task K21), prints a message and
/// exits with code 0; works in every linkage mode
static const char* const kConsoleCommandArg_Kotek_Plugins_Template =
	"--kotek_plugins_template";

/// @brief \~english writes plugins/plugins.modules.json (a plain json array
/// of the known module names — codegen output for tooling, task K21),
/// prints a message and exits with code 0; works in every linkage mode
static const char* const kConsoleCommandArg_Kotek_Plugins_Modules =
	"--kotek_plugins_modules";

/// @brief \~english executes one console command after the engine and its
/// console commands are initialized (task K23); REPEATABLE — every
/// occurrence queues one command in order. Example:
/// "--exec=create_world test --exec=load_world test"
static const char* const kConsoleCommandArg_Exec = "--exec=";

/// @brief \~english prints every supported command line flag with its
/// meaning and exits with code 0 (task K23; runtime counterpart of the
/// cmake-side KOTEK_HELP option registry)
static const char* const kConsoleCommandArg_Kotek_Help = "--kotek_help";

/// @brief \~english redirects the engine log output to the given file
/// instead of the default (task K23): "--log_file=path/to/file.log"
static const char* const kConsoleCommandArg_Log_File = "--log_file=";

/// @brief \~english starts the application with a fullscreen main window
/// (task K23; default is windowed)
static const char* const kConsoleCommandArg_Fullscreen = "--fullscreen";

/// @brief \~english starts the application with a windowed (not fullscreen)
/// main window (task K23; explicit default, wins over --fullscreen when both
/// are passed)
static const char* const kConsoleCommandArg_Windowed = "--windowed";

/// @brief \~english enables vertical synchronization (task K23; bgfx
/// BGFX_RESET_VSYNC — already the implicit default)
static const char* const kConsoleCommandArg_VSync = "--vsync";

/// @brief \~english disables vertical synchronization (task K23; removes
/// BGFX_RESET_VSYNC from the swapchain reset flags)
static const char* const kConsoleCommandArg_NoVSync = "--novsync";

/// @brief \~english starts with the main window hidden (task K23; rendering
/// and logic keep running — smoke tests and CI on machines without a
/// desktop)
static const char* const kConsoleCommandArg_Headless = "--headless";

/// Display size is expressed in pixels; zero/absent selects the monitor's
/// native extent. Monitor indices are zero-based (0 = primary).
static const char* const kConsoleCommandArg_Width = "--width=";
static const char* const kConsoleCommandArg_Height = "--height=";
static const char* const kConsoleCommandArg_Monitor = "--monitor=";

/// Logging level and comma-separated output sink set (file, console, debug;
/// or the aliases all/none).
static const char* const kConsoleCommandArg_Log_Level = "--log_level=";
static const char* const kConsoleCommandArg_Log_Sinks = "--log_sinks=";

/// Deterministic simulation inputs and repeatable, user-extensible debug
/// groups. fixed_step is seconds per frame; zero/absent uses real frame time.
static const char* const kConsoleCommandArg_Seed = "--seed=";
static const char* const kConsoleCommandArg_Fixed_Step = "--fixed_step=";
static const char* const kConsoleCommandArg_Debug_Group = "--debug=";

/**
 * Constant expresses that we specify what renderer the engine will use. If
 * you passed this argument engine will force run with OpenGL renderer
 * version 3.3.
 *
 * Syntax: --render_gl3_3
 *
 * @attention if the engine doesn't support the chosen renderer or engine
 * wasn't compiled with a such sources it means the flag doesn't have any
 * power.
 *
 * @code
 * "--render_gl3_3"
 * @endcode
 */
static const char* const kConsoleCommandArg_Render_OpenGL3_3 = "--render_gl3_3";

/**
 * Constant expresses that we specify what renderer the engine will use. If
 * you passed this argument engine will force run with OpenGL renderer
 * version 4.6.
 *
 * Syntax: --render_gl4_6
 *
 * @attention if the engine doesn't support the chosen renderer or engine
 * wasn't compiled with a such sources it means the flag doesn't have any
 * power.
 *
 * @code
 * "--render_gl4_6"
 * @endcode
 */
static const char* const kConsoleCommandArg_Render_OpenGL4_6 = "--render_gl4_6";

static const char* const kConsoleCommandArg_Render_OpenGL_Latest =
	"--render_gl_latest";

static const char* const kConsoleCommandArg_Render_OpenGLES1_0 =
	"--render_gles1_0";
static const char* const kConsoleCommandArg_Render_OpenGLES2_0 =
	"--render_gles2_0";
static const char* const kConsoleCommandArg_Render_OpenGLES3_0 =
	"--render_gles3_0";
static const char* const kConsoleCommandArg_Render_OpenGLES3_1 =
	"--render_gles3_1";
static const char* const kConsoleCommandArg_Render_OpenGLES3_2 =
	"--render_gles3_2";
static const char* const kConsoleCommandArg_Render_OpenGLES_Latest =
	"--render_gles_latest";

/**
 * Constant expresses that we specify what renderer the engine will use. If
 * you passed this argument engine will force run with Vulkan renderer.
 *
 * Syntax: --render_vk
 *
 * @attention if the engine doesn't support the chosen renderer or engine
 * wasn't compiled with a such sources it means the flag doesn't have any
 * power.
 *
 * @code
 * "--render_vk"
 * @endcode
 */
static const char* const kConsoleCommandArg_Render_Vulkan1_0 = "--render_vk1_0";

static const char* const kConsoleCommandArg_Render_Vulkan1_1 = "--render_vk1_1";

static const char* const kConsoleCommandArg_Render_Vulkan1_2 = "--render_vk1_2";

static const char* const kConsoleCommandArg_Render_Vulkan1_3 = "--render_vk1_3";

static const char* const kConsoleCommandArg_Render_Vulkan_Latest =
	"--render_vk_latest";

/**
 * Constant expresses that we specify what renderer the engine will use. If
 * you passed this argument engine will force run with DirectX 7 renderer.
 *
 * Syntax: --render_dx_7
 *
 * @attention if the engine doesn't support the chosen renderer or engine
 * wasn't compiled with a such sources it means the flag doesn't have any
 * power.
 *
 * @code
 * "--render_dx_7"
 * @endcode
 */
static const char* const kConsoleCommandArg_Render_DirectX7 = "--render_dx_7";

/**
 * Constant expresses that we specify what renderer the engine will use. If
 * you passed this argument engine will force run with DirectX 8 renderer.
 *
 * Syntax: --render_dx_8
 *
 * @attention if the engine doesn't support the chosen renderer or engine
 * wasn't compiled with a such sources it means the flag doesn't have any
 * power.
 *
 * @code
 * "--render_dx_8"
 * @endcode
 */
static const char* const kConsoleCommandArg_Render_DirectX8 = "--render_dx_8";

/**
 * Constant expresses that we specify what renderer the engine will use. If
 * you passed this argument engine will force run with DirectX 9 renderer.
 *
 * Syntax: --render_dx_9
 *
 * @attention if the engine doesn't support the chosen renderer or engine
 * wasn't compiled with a such sources it means the flag doesn't have any
 * power.
 *
 * @code
 * "--render_dx_9"
 * @endcode
 */
static const char* const kConsoleCommandArg_Render_DirectX9 = "--render_dx_9";

/**
 * Constant expresses that we specify what renderer the engine will use. If
 * you passed this argument engine will force run with DirectX 10 renderer.
 *
 * Syntax: --render_dx_10
 *
 * @attention if the engine doesn't support the chosen renderer or engine
 * wasn't compiled with a such sources it means the flag doesn't have any
 * power.
 *
 * @code
 * "--render_dx_10"
 * @endcode
 */
static const char* const kConsoleCommandArg_Render_DirectX10 = "--render_dx_10";

/**
 * Constant expresses that we specify what renderer the engine will use. If
 * you passed this argument engine will force run with DirectX 11 renderer.
 *
 * Syntax: --render_dx_11
 *
 * @attention if the engine doesn't support the chosen renderer or engine
 * wasn't compiled with a such sources it means the flag doesn't have any
 * power.
 *
 * @code
 * "--render_dx_11"
 * @endcode
 */
static const char* const kConsoleCommandArg_Render_DirectX11 = "--render_dx_11";

/**
 * Constant expresses that we specify what renderer the engine will use. If
 * you passed this argument engine will force run with DirectX 12 renderer.
 *
 * Syntax: --render_dx_12
 *
 * @attention if the engine doesn't support the chosen renderer or engine
 * wasn't compiled with a such sources it means the flag doesn't have any
 * power.
 *
 * @code
 * "--render_dx_12"
 * @endcode
 */
static const char* const kConsoleCommandArg_Render_DirectX12 = "--render_dx_12";

static const char* const kConsoleCommandArg_Render_DirectX_Latest =
	"--render_dx_latest";

/**
 * Constant expresses that we specify the NRI backend with its D3D12
 * renderer (task K11). It maps onto the DirectX feature slot
 * (kEngine_Feature_Renderer_DirectX_SpecifiedByUser + version
 * kDirectX_Latest), so the render dispatcher routes it to
 * kotek.render.nri. When this flag is absent the CMake-time startup
 * renderer stays in power (bgfx today).
 *
 * Syntax: --render_nri_dx12
 *
 * @code
 * "--render_nri_dx12"
 * @endcode
 */
static const char* const kConsoleCommandArg_Render_NRI_DX12 =
	"--render_nri_dx12";

KOTEK_END_NAMESPACE_KOTEK
