#pragma once

#include <stddef.h>
#include <stdint.h>

// ETL 20.47's hash implementation triggers a v120 compiler ICE. Keep the
// workaround scoped to that language/toolchain level; C++17 toolsets use
// ETL's normal implementation even though containers remain static-only.
#if KOTEK_USE_CPP_STANDARD <= 11
	#define ETL_HASH_INCLUDED
namespace etl
{
	namespace private_hash
	{
		template<typename T, typename TIterator>
		T generic_hash(TIterator begin, TIterator end)
		{
			uint32_t value = 2166136261u;
			for (; begin != end; ++begin)
			{
				value ^= static_cast<unsigned char>(*begin);
				value *= 16777619u;
			}
			return static_cast<T>(value);
		}
	}

	template<typename T>
	struct hash
	{
		size_t operator()(const T& value) const
		{
			const uint8_t* p_begin = reinterpret_cast<const uint8_t*>(&value);
			return private_hash::generic_hash<size_t>(p_begin, p_begin + sizeof(T));
		}
	};
}
#endif

// Standalone native VS2013 configuration. Static ETL containers are the only
// container category: do not define KOTEK_USE_STD_LIBRARY_DYNAMIC_CONTAINERS
// or KOTEK_USE_STD_LIBRARY_HYBRID_CONTAINERS here.

#define KOTEK_USE_STD_LIBRARY
#define KOTEK_USE_STD_LIBRARY_NAME Standard library
#define KOTEK_USE_NOT_CUSTOM_LIBRARY
#define KOTEK_USE_STD_LIBRARY_STATIC_CONTAINERS
#define KOTEK_USE_LIBRARY_TYPE_EMB
#if defined(KOTEK_OFFLINE_STANDALONE) || defined(KOTEK_OFFLINE_SHARED_GAME)
	// Static framework modules load the separate game-layer module at runtime,
	// just like the default CMake development configuration. A framework-only
	// solution needs no zircon header to compile its executable.
	#define KOTEK_USE_DEVELOPMENT_TYPE_SHARED
#else
	#define KOTEK_USE_DEVELOPMENT_TYPE_STATIC
#endif
#define KOTEK_USE_LINKAGE_STATIC
#define KOTEK_USE_MEMORY_ALLOCATOR_CPU_STD
// The generator defines KOTEK_USE_ASSERT_STDERR_ROUTING only for
// --assert-stderr. An unflagged native solution keeps modal assertions,
// debugger breakpoints and the normal CRT allocation/leak diagnostics.

#define KOTEK_CPP_DISABLE_ALL_WARNINGS_PUSH
#define KOTEK_CPP_DISABLE_ALL_WARNINGS_POP
#if KOTEK_USE_CPP_STANDARD <= 11
	#define KOTEK_CPP_KEYWORD_CONSTEXPR const
	#define KOTEK_CPP_KEYWORD_NOEXCEPT
#else
	#define KOTEK_CPP_KEYWORD_CONSTEXPR constexpr
	#define KOTEK_CPP_KEYWORD_NOEXCEPT noexcept
#endif
#define KOTEK_CPP_KEYWORD_ALIGNAS(value) alignas(value)
#define KOTEK_CPP_KEYWORD_ALIGNOF(value) alignof(value)
#define KOTEK_CPP_KEYWORD_DECLTYPE(expression) decltype(expression)
#define KOTEK_CPP_KEYWORD_STATIC_ASSERT(expression, comment) static_assert(expression, comment)
#define KOTEK_CPP_KEYWORD_THREAD_LOCAL thread_local
#define KOTEK_CPP_KEYWORD_NULLPTR nullptr
#define KOTEK_CPP_KEYWORD_CHAR_16_T char16_t
#define KOTEK_CPP_KEYWORD_CHAR_8_T char

#ifdef KOTEK_MEMORY_LEAK_DETECTION
	#define KOTEK_USE_MEMORY_LEAK_DETECTION
	#define KOTEK_USE_MEMORY_LEAK_DETECTION_CRT
#endif
#ifndef NDEBUG
	#define KOTEK_USE_DEBUG
#endif

#define KOTEK_USE_NAMESPACE_KOTEK Kotek::
#define KOTEK_USE_NAMESPACE_CORE Core::
#define KOTEK_USE_NAMESPACE_KTK ktk::
#define KOTEK_USE_NAMESPACE_RENDER Render::
#define KOTEK_USE_NAMESPACE_UI UI::
#define KOTEK_USE_NAMESPACE_MATH math::
#define KOTEK_USE_NAMESPACE_GAME Game::
#define KOTEK_USE_NAMESPACE_ENGINE Engine::
#define KOTEK_USE_NAMESPACE_ECS ecs::
#define KOTEK_USE_NAMESPACE_ECS_FRONTEND frontend::
#define KOTEK_USE_NAMESPACE_ECS_BACKEND backend::
#define KOTEK_USE_NAMESPACE_MT mt::
#define KOTEK_USE_NAMESPACE_FILESYSTEM filesystem::
#define KOTEK_USE_NAMESPACE_RENDER_GL gl::
#define KOTEK_USE_NAMESPACE_RENDER_BGFX bgfx::
#define KOTEK_USE_NAMESPACE_RENDER_NRI nri::
#define KOTEK_USE_NAMESPACE_RENDER_VK vk::
#define KOTEK_USE_NAMESPACE_RENDER_DX dx::
#define KOTEK_USE_NAMESPACE_SOUND Sound::

#define KOTEK_BEGIN_NAMESPACE_KOTEK namespace Kotek {
#define KOTEK_END_NAMESPACE_KOTEK }
#define KOTEK_BEGIN_NAMESPACE_CORE namespace Core {
#define KOTEK_END_NAMESPACE_CORE }
#define KOTEK_BEGIN_NAMESPACE_KTK namespace ktk {
#define KOTEK_END_NAMESPACE_KTK }
#define KOTEK_BEGIN_NAMESPACE_RENDER namespace Render {
#define KOTEK_END_NAMESPACE_RENDER }
#define KOTEK_BEGIN_NAMESPACE_UI namespace UI {
#define KOTEK_END_NAMESPACE_UI }
#define KOTEK_BEGIN_NAMESPACE_MATH namespace math {
#define KOTEK_END_NAMESPACE_MATH }
#define KOTEK_BEGIN_NAMESPACE_GAME namespace Game {
#define KOTEK_END_NAMESPACE_GAME }
#define KOTEK_BEGIN_NAMESPACE_ENGINE namespace Engine {
#define KOTEK_END_NAMESPACE_ENGINE }
#define KOTEK_BEGIN_NAMESPACE_ECS namespace ecs {
#define KOTEK_END_NAMESPACE_ECS }
#define KOTEK_BEGIN_NAMESPACE_ECS_FRONTEND namespace frontend {
#define KOTEK_END_NAMESPACE_ECS_FRONTEND }
#define KOTEK_BEGIN_NAMESPACE_ECS_BACKEND namespace backend {
#define KOTEK_END_NAMESPACE_ECS_BACKEND }
#define KOTEK_BEGIN_NAMESPACE_MT namespace mt {
#define KOTEK_END_NAMESPACE_MT }
#define KOTEK_BEGIN_NAMESPACE_FILESYSTEM namespace filesystem {
#define KOTEK_END_NAMESPACE_FILESYSTEM }
#define KOTEK_BEGIN_NAMESPACE_RENDER_GL namespace gl {
#define KOTEK_END_NAMESPACE_RENDER_GL }
#define KOTEK_BEGIN_NAMESPACE_RENDER_BGFX namespace bgfx {
#define KOTEK_END_NAMESPACE_RENDER_BGFX }
#define KOTEK_BEGIN_NAMESPACE_RENDER_NRI namespace nri {
#define KOTEK_END_NAMESPACE_RENDER_NRI }
#define KOTEK_BEGIN_NAMESPACE_RENDER_VK namespace vk {
#define KOTEK_END_NAMESPACE_RENDER_VK }
#define KOTEK_BEGIN_NAMESPACE_RENDER_DX namespace dx {
#define KOTEK_END_NAMESPACE_RENDER_DX }
#define KOTEK_BEGIN_NAMESPACE_SOUND namespace Sound {
#define KOTEK_END_NAMESPACE_SOUND }
#define KOTEK_BEGIN_NAMESPACE_JSON namespace json {
#define KOTEK_END_NAMESPACE_JSON }

#define kun_kotek Kotek::
#define kun_core Core::
#define kun_ktk ktk::
#define kun_render Render::
#define kun_ui UI::
#define kun_math math::
#define kun_game Game::
#define kun_engine Engine::
#define kun_mt mt::
#define kun_filesystem filesystem::
#define kun_render_gl gl::
#define kun_render_bgfx bgfx::
#define kun_render_nri nri::
#define kun_render_vk vk::
#define kun_render_dx dx::
#define kun_sound Sound::
#define kun_json json::
#define kn_kotek Kotek
#define kn_core Core
#define kn_ktk ktk
#define kn_render Render
#define kn_ui UI
#define kn_math math
#define kn_game Game
#define kn_engine Engine
#define kn_filesystem filesystem
#define kn_render_gl gl
#define kn_render_bgfx bgfx
#define kn_render_nri nri
#define kn_render_vk vk
#define kn_render_dx dx
#define kn_sound Sound
#define kn_json json

#define KUN_KOTEK Kotek::
#define KUN_CORE Core::
#define KUN_KTK ktk::
#define KUN_RENDER Render::
#define KUN_UI UI::
#define KUN_MATH math::
#define KUN_GAME Game::
#define KUN_ENGINE Engine::
#define KUN_MT mt::
#define KUN_FILESYSTEM filesystem::
#define KUN_RENDER_GL gl::
#define KUN_RENDER_BGFX bgfx::
#define KUN_RENDER_NRI nri::
#define KUN_RENDER_VK vk::
#define KUN_RENDER_DX dx::
#define KUN_SOUND Sound::
#define KUN_JSON json::
#define KN_KOTEK Kotek
#define KN_CORE Core
#define KN_KTK ktk
#define KN_RENDER Render
#define KN_UI UI
#define KN_MATH math
#define KN_GAME Game
#define KN_ENGINE Engine
#define KN_FILESYSTEM filesystem
#define KN_RENDER_GL gl
#define KN_RENDER_BGFX bgfx
#define KN_RENDER_NRI nri
#define KN_RENDER_VK vk
#define KN_RENDER_DX dx
#define KN_SOUND Sound
#define KN_JSON json

#define KOTEK_USE_PLATFORM_WINDOWS
#define KOTEK_USE_WINDOW_LIBRARY_GLFW
#define KOTEK_WINDOW_LIBRARY_NAME GLFW
#define WIN32_LEAN_AND_MEAN
#define VK_USE_PLATFORM_WIN32_KHR
#define VK_USE_64_BIT_PTR_DEFINES 1
#define IMGUI_DEFINE_MATH_OPERATORS
#define ImTextureID void*
#define SOKOL_IMGUI_NO_SOKOL_APP
#define KOTEK_USE_OPENGL
#define KOTEK_USE_OPENGL_MODERN_VERSION 3
#define KOTEK_USE_OPENGL_LEGACY_VERSION 3
#define KOTEK_USE_GAME_OUTPUT_LIBRARY_NAME "game.ktk"
#define KOTEK_USE_LOG_OUTPUT_FILE_NAME "all.log"
#define KOTEK_USE_USER_DATA_CONFIG_NAME "settings"
#define KOTEK_USE_WINDOW_CONSOLE_STRING_VIEW_SIZE 3072
#define KOTEK_USE_STRING_CONFIGURATION_OPTIMIZED
#define KOTEK_USE_STRING_CONFIGURATION_CHAR_TYPE char
#define KOTEK_USE_STRING_CONFIGURATION_CHAR_TYPE_AS_NUMBER 1
#define KOTEK_USE_STARTUP_RENDERER kEngine_Feature_Renderer_OpenGLES_SpecifiedByUser
#define KOTEK_USE_STARTUP_RENDERER_VERSION kOpenGLES_3_1
#define KOTEK_USE_STARTUP_RENDERER_VENDOR kBGFX
#define KOTEK_USE_LOG_LIBRARY_CUSTOM
#define KOTEK_USE_JSON_LIBRARY_KOTEK_OWN
#define KOTEK_USE_FILESYSTEM_FEATURE_VFM
#define KOTEK_USE_FILESYSTEM_TYPE_NATIVE
#define KOTEK_USE_FILESYSTEM_TYPE_ZLIB
#define KOTEK_USE_FILESYSTEM_TYPE_PACK
#define KOTEK_USE_RENDER_OPENGL
#define KOTEK_USE_RENDER_SOKOL
#define KOTEK_DEF_RENDER_BGFX_RENDER_GRAPH_SIMPLIFIED_MAX_PASS_COUNT 32
#define KOTEK_USE_VIDEO_DECODER_DAV1D
#define KOTEK_USE_SDK_IMGUI
#define KOTEK_USE_UI_IMGUI_LIBRARY_IMGUI
#define KOTEK_USE_RMLUI_LIBRARY_NAME RmlUi

#define KOTEK_CHECK_FLAG(flags, flag) ((flags) & (flag)) == (flag)
#define KOTEK_SET_FLAG(flags, flag) (flags) |= (flag)
#define KOTEK_REMOVE_FLAG(flags, flag) (flags) &= ~(flag)
#define KOTEK_IMPLEMENTATION_ENUM_FLAG_OPERATORS(your_type, underlying_type) \
	inline your_type operator|(your_type left, your_type right) { return static_cast<your_type>(static_cast<underlying_type>(left) | static_cast<underlying_type>(right)); } \
	inline your_type operator&(your_type left, your_type right) { return static_cast<your_type>(static_cast<underlying_type>(left) & static_cast<underlying_type>(right)); } \
	inline your_type operator~(your_type value) { return static_cast<your_type>(~static_cast<underlying_type>(value)); } \
	inline your_type& operator|=(your_type& left, your_type right) { return left = your_type(left | right); } \
	inline your_type& operator&=(your_type& left, your_type right) { return left = your_type(left & right); }

#define KOTEK_DEF_FALLBACK_RENDERERS_COUNT 4
#define KOTEK_DEF_FALLBACK_RENDERERS_VERSIONS_COUNT 16
#define KOTEK_DEF_COMMAND_LINE_ARGUMENTS_COUNT 8
#define KOTEK_DEF_COMMAND_CONSOLE_COMMAND_STORAGE_COUNT 512
#define KOTEK_DEF_CONSOLE_FUNCTION_MAX_ARGUMENT_COUNT 8
#define KOTEK_DEF_TEXT_RESOURCE_LOADERS_COUNT 2
#define KOTEK_DEF_JSON_RESOURCE_LOADERS_COUNT 2
#define KOTEK_DEF_TEXT_RESOURCE_SAVERS_COUNT 2
#define KOTEK_DEF_JSON_RESOURCE_SAVERS_COUNT 2
#define KOTEK_DEF_RESOURCE_LOADERS_TYPE_MAX_COUNT 16
#define KOTEK_DEF_RESOURCE_SAVER_MANAGER_FILE_POOL_COUNT 10
#define KOTEK_DEF_RESOURCE_SAVERS_TYPE_MAX_COUNT 16
#define KOTEK_DEF_CONSOLE_MAX_QUEUE_SIZE 64
#define KOTEK_DEF_RESOURCE_STREAMING_CHUNK_SIZE 4096
#define KOTEK_DEF_FILESYSTEM_FSTREAM_POOL_SIZE 8
#define KOTEK_DEF_FILESYSTEM_STREAM_STEP_SIZE 4096
#define KOTEK_DEF_FILESYSTEM_MAX_OPENED_FILES 8
#define KOTEK_DEF_FILESYSTEM_STORAGE_MAX_FILES_COUNT 512
#define KOTEK_DEF_FILESYSTEM_VFM_STREAM_CHUNK_SIZE 65536
#define KOTEK_DEF_FILESYSTEM_PACK_BLOCK_SIZE 65536
#define KOTEK_DEF_FILESYSTEM_PACK_DATA_ALIGNMENT 4096
#define KOTEK_DEF_FILESYSTEM_PACK_MAX_PACKED_BLOCK_SIZE 65920
#define KOTEK_DEF_FILESYSTEM_PACK_MAX_ENTRIES 4096
#define KOTEK_DEF_FILESYSTEM_PACK_MAX_BLOCKS_PER_ENTRY 4096
#define KOTEK_DEF_FILESYSTEM_PACK_MAX_BLOCKS_TOTAL 65536
#define KOTEK_DEF_FILESYSTEM_PACK_MAX_MOUNTED_PACKS 8
#define KOTEK_DEF_FILESYSTEM_PACK_ENUMERATION_MAX_CANDIDATES 64
#define KOTEK_DEF_USER_ENGINE_LIBRARY_CALLBACK_NAME_LENGTH 32
#define KOTEK_DEF_RESOURCE_TEXT_FILENAME_LENGTH 16
#define KOTEK_DEF_RESOURCE_TEXT_KEY_FIELD_NAME_LENGTH 32
#define KOTEK_DEF_USER_ENGINE_LIBRARY_NAME_LENGTH 16
#define KOTEK_DEF_CONSOLE_TYPE_FOR_ARGUMENT_COUNT unsigned char
#define KOTEK_DEF_LEGACY_STRING_CAPACITY 256


// C++11 standard-library surface used by the legacy source compatibility path.
// C++17 toolchains already provide these declarations; duplicating them would
// collide with the platform STL even though kotek containers stay ETL-static.
#if KOTEK_USE_CPP_STANDARD <= 11
#include <array>
#include <etl/string_view.h>
#include <tuple>
#include <type_traits>

namespace std
{
	using string_view = etl::string_view;
	using u8string_view = etl::u8string_view;
	using u16string_view = etl::u16string_view;
	using u32string_view = etl::u32string_view;
	using wstring_view = etl::wstring_view;

	using ::int8_t;
	using ::uint8_t;
	using ::int16_t;
	using ::uint16_t;
	using ::int32_t;
	using ::uint32_t;
	using ::int64_t;
	using ::uint64_t;

	template<size_t Index, typename T>
	using tuple_element_t = typename tuple_element<Index, T>::type;
	template<typename...>
	using void_t = void;

	template<size_t... Indices>
	struct index_sequence
	{
	};

	template<size_t Count, size_t... Indices>
	struct make_index_sequence_impl
	{
		using type = typename make_index_sequence_impl<Count - 1, Count - 1, Indices...>::type;
	};

	template<size_t... Indices>
	struct make_index_sequence_impl<0, Indices...>
	{
		using type = index_sequence<Indices...>;
	};

	template<size_t Count>
	using make_index_sequence = typename make_index_sequence_impl<Count>::type;

	template<typename... Args>
	using index_sequence_for = make_index_sequence<sizeof...(Args)>;

	template<typename... Traits>
	struct disjunction;

	template<>
	struct disjunction<> : false_type
	{
	};

	template<typename Last>
	struct disjunction<Last> : Last
	{
	};

	template<typename First, typename... Rest>
	struct disjunction<First, Rest...>
		: conditional<First::value, First, disjunction<Rest...>>::type
	{
	};

	template<typename... Traits>
	struct conjunction;

	template<>
	struct conjunction<> : true_type
	{
	};

	template<typename Last>
	struct conjunction<Last> : Last
	{
	};

	template<typename First, typename... Rest>
	struct conjunction<First, Rest...>
		: conditional<First::value, conjunction<Rest...>, First>::type
	{
	};
}


namespace std
{
	template<typename Function, typename Tuple, size_t... Indices>
	auto legacy_apply_impl(Function&& function, Tuple&& tuple, index_sequence<Indices...>)
		-> decltype(std::forward<Function>(function)(std::get<Indices>(std::forward<Tuple>(tuple))...))
	{
		return std::forward<Function>(function)(std::get<Indices>(std::forward<Tuple>(tuple))...);
	}

	template<typename Function, typename Tuple>
	auto apply(Function&& function, Tuple&& tuple)
		-> decltype(legacy_apply_impl(std::forward<Function>(function),
			std::forward<Tuple>(tuple), make_index_sequence<tuple_size<decay_t<Tuple>>::value>{}))
	{
		return legacy_apply_impl(std::forward<Function>(function),
			std::forward<Tuple>(tuple), make_index_sequence<tuple_size<decay_t<Tuple>>::value>{});
	}
}


namespace std
{
	template<typename T>
	const T& clamp(const T& value, const T& low, const T& high)
	{
		return value < low ? low : high < value ? high : value;
	}

	inline bool is_constant_evaluated()
	{
		return false;
	}
}
#endif


#include <cstdio>
namespace std
{
	using ::_snprintf;
}
