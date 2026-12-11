#pragma once

#include <kotek.core.types.numerics/include/kotek_core_types_numerics.h>
#include <limits>

#undef max
#undef min

KOTEK_BEGIN_NAMESPACE_KOTEK
KOTEK_BEGIN_NAMESPACE_KTK
static const ktk::uint64_t kMax_UINT64 = std::numeric_limits<ktk::uint64_t>::max();
static const ktk::uint32_t kMax_UINT32 = std::numeric_limits<ktk::uint32_t>::max();
static const ktk::uint16_t kMax_UINT16 = std::numeric_limits<ktk::uint16_t>::max();
static const ktk::uint8_t kMax_UINT8 = std::numeric_limits<ktk::uint8_t>::max();

static const ktk::int64_t kMax_INT64 = std::numeric_limits<ktk::int64_t>::max();
static const ktk::int32_t kMax_INT32 = std::numeric_limits<ktk::int32_t>::max();
static const ktk::int16_t kMax_INT16 = std::numeric_limits<ktk::int16_t>::max();
static const ktk::int8_t kMax_INT8 = std::numeric_limits<ktk::int8_t>::max();

static const ktk::uint64_t kMin_UINT64 = std::numeric_limits<ktk::uint64_t>::min();
static const ktk::uint32_t kMin_UINT32 = std::numeric_limits<ktk::uint32_t>::min();
static const ktk::uint16_t kMin_UINT16 = std::numeric_limits<ktk::uint16_t>::min();
static const ktk::uint8_t kMin_UINT8 = std::numeric_limits<ktk::uint8_t>::min();

static const ktk::int64_t kMin_INT64 = std::numeric_limits<ktk::int64_t>::min();
static const ktk::int32_t kMin_INT32 = std::numeric_limits<ktk::int32_t>::min();
static const ktk::int16_t kMin_INT16 = std::numeric_limits<ktk::int16_t>::min();
static const ktk::int8_t kMin_INT8 = std::numeric_limits<ktk::int8_t>::min();

static const ktk::float_t kMin_Float = std::numeric_limits<ktk::float_t>::min();
static const ktk::float_t kMax_Float = std::numeric_limits<ktk::float_t>::max();

static const ktk::double_t kMin_Double = std::numeric_limits<ktk::double_t>::min();
static const ktk::double_t kMax_Double = std::numeric_limits<ktk::double_t>::max();

static const ktk::long_double_t kMin_Long_Double =
	std::numeric_limits<ktk::long_double_t>::min();
static const ktk::long_double_t kMax_Long_Double =
	std::numeric_limits<ktk::long_double_t>::max();

static const uint32_t kMemoryConvertValueDenominator_Gigabytes = 1073741824;


static const uint32_t kMemoryConvertValueDenominator_Megabytes = 1048576;

static const uint32_t kMemoryConvertValueDenominator_Kilobytes = 1024;
KOTEK_END_NAMESPACE_KTK
KOTEK_END_NAMESPACE_KOTEK