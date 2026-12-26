#pragma once

#include <kotek.core.defines.static.string/include/kotek_std_preprocessors.h>
#include <kotek.core.defines.static.cpp/include/kotek_core_defines_static_cpp.h>

// Shared by native legacy projects and standalone C++17 host tools.
#ifndef KOTEK_DEF_LEGACY_STRING_CAPACITY
	#define KOTEK_DEF_LEGACY_STRING_CAPACITY 256
#endif

KOTEK_BEGIN_NAMESPACE_KOTEK
KOTEK_BEGIN_NAMESPACE_CORE

class ktkMainManager;

KOTEK_END_NAMESPACE_CORE
KOTEK_END_NAMESPACE_KOTEK

KOTEK_BEGIN_NAMESPACE_KOTEK
KOTEK_BEGIN_NAMESPACE_CORE

bool InitializeModule_Core_Defines_Static_String(ktkMainManager*);
bool ShutdownModule_Core_Defines_Static_String(ktkMainManager*);
bool SerializeModule_Core_Defines_Static_String(ktkMainManager*);
bool DeserializeModule_Core_Defines_Static_String(ktkMainManager*);

KOTEK_END_NAMESPACE_CORE
KOTEK_END_NAMESPACE_KOTEK