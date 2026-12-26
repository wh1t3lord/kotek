#pragma once

#include <kotek.core.defines.static.os/include/kotek_core_defines_static_os.h>

// WRL requires the Windows 8 SDK; XP builds do not expose a WRL/DirectX backend.
#if defined(KOTEK_PLATFORM_WINDOWS) && !defined(KOTEK_USE_WINDOWS_XP)
	#include <wrl.h>
#endif

KOTEK_BEGIN_NAMESPACE_KOTEK
KOTEK_BEGIN_NAMESPACE_KTK

#if defined(KOTEK_PLATFORM_WINDOWS) && !defined(KOTEK_USE_WINDOWS_XP)
template <typename T>
using comptr_t = Microsoft::WRL::ComPtr<T>;
#endif

KOTEK_END_NAMESPACE_KTK

#if defined(KOTEK_PLATFORM_WINDOWS) && !defined(KOTEK_USE_WINDOWS_XP)
template <typename Type>
using comptr_t = KUN_KOTEK KUN_KTK comptr_t<Type>;
#endif

KOTEK_END_NAMESPACE_KOTEK