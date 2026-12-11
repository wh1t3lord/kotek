#pragma once

#include <kotek.core.defines.static.cpp/include/kotek_core_defines_static_cpp.h>
#include <kotek.core.containers.json/include/kotek_core_containers_json.h>
#include <kotek.core.containers.vector/include/kotek_core_containers_vector.h>

#ifdef KOTEK_USE_NOT_CUSTOM_LIBRARY

KOTEK_BEGIN_NAMESPACE_KOTEK
KOTEK_BEGIN_NAMESPACE_CORE

template <typename Type>
void tag_invoke(const KUN_KTK KUN_JSON value_from_tag&, KUN_KTK KUN_JSON value& write_to,
	const ktk_vector<Type, 64>& data)
{
	KUN_KTK KUN_JSON array temp;

	for (const auto& element : data)
	{
		temp.push_back(element);
	}

	write_to = temp;
}

KOTEK_END_NAMESPACE_CORE
KOTEK_END_NAMESPACE_KOTEK

#endif