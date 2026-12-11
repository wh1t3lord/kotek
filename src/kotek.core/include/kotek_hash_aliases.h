#pragma once

#include <kotek.core.containers.hash/include/kotek_core_containers_hash.h>

#ifdef KOTEK_USE_STD_LIBRARY

namespace std
{
	#ifdef KOTEK_USE_STD_LIBRARY_STATIC_CONTAINERS
	template <size_t StrSize>
	struct hash<KUN_KOTEK KUN_KTK static_cstring<StrSize>>
	{
		size_t operator()(
			const KUN_KOTEK KUN_KTK static_cstring<StrSize>& str
		) const
		{
			return hash<KUN_KOTEK KUN_KTK cstring_view>()(
				str.c_str()
			);
		}
	};

	template <>
	struct hash<KUN_KOTEK KUN_KTK static_cstring_view>
	{
		size_t operator()(
			const KUN_KOTEK KUN_KTK static_cstring_view& view
		) const
		{
			#if defined(KOTEK_USE_CPP_STANDARD) && (KOTEK_USE_CPP_STANDARD >= 20)
			static_assert(
				std::is_same<
					KUN_KOTEK KUN_KTK cstring_view,
					KUN_KOTEK KUN_KTK static_cstring_view>::value ==
					false,
				"supposed to be different, try to make own "
			    "type otherwise you broke something"
			);
			#endif
			return hash<KUN_KOTEK KUN_KTK cstring_view>()(
				view.data()
			);
		}
	};
	#endif
} // namespace std

#elif defined(KOTEK_USE_BOOST_LIBRARY)
#else
#endif