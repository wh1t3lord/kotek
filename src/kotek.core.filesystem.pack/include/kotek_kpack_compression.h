#pragma once

#include <zstd.h>

/// Narrow zstd backend surface for engine-side bounded streaming. No
/// allocation, exception or zstd type crosses the consumer boundary.
KOTEK_BEGIN_NAMESPACE_KOTEK
KOTEK_BEGIN_NAMESPACE_CORE

inline kun_ktk size_t zstd_compressBound(kun_ktk size_t raw_size) noexcept
{
	return ZSTD_compressBound(raw_size);
}

const int zstd_CLEVEL_DEFAULT = ZSTD_CLEVEL_DEFAULT;

inline kun_ktk size_t zstd_compress(void* p_destination,
	kun_ktk size_t destination_capacity, const void* p_source,
	kun_ktk size_t source_size,
	int compression_level = zstd_CLEVEL_DEFAULT) noexcept
{
	return ZSTD_compress(p_destination, destination_capacity, p_source,
		source_size, compression_level);
}

inline kun_ktk size_t zstd_decompress(void* p_destination,
	kun_ktk size_t destination_capacity, const void* p_source,
	kun_ktk size_t compressed_size) noexcept
{
	return ZSTD_decompress(p_destination, destination_capacity, p_source,
		compressed_size);
}

inline bool zstd_isError(kun_ktk size_t code) noexcept
{
	return ZSTD_isError(code) != 0;
}

inline const char* zstd_getErrorName(kun_ktk size_t code) noexcept
{
	return ZSTD_getErrorName(code);
}

KOTEK_END_NAMESPACE_CORE
KOTEK_END_NAMESPACE_KOTEK
