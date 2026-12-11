#pragma once

#if defined(KOTEK_USE_TBB) && !defined(KOTEK_USE_LEGACY_COMPILER)
	#include <oneapi/tbb.h>
#endif
