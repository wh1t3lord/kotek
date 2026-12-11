#pragma once

#include <kotek.core.constants.math/include/kotek_core_constants_math.h>
#include "kotek_std_utility_variant.h"
#include "kotek_std_utility_function.h"
#include "kotek_std_utility_hash.h"
#include <kotek.core.containers.queue/include/kotek_core_containers_queue.h>

#include <algorithm>
#include <iterator>
#include <limits>
#include <new>
#include <random>
#include <type_traits>
#include <utility>

KOTEK_BEGIN_NAMESPACE_KOTEK
KOTEK_BEGIN_NAMESPACE_KTK

#ifdef KOTEK_USE_NOT_CUSTOM_LIBRARY
using std::advance;
using std::clamp;
using std::forward;
#if defined(KOTEK_USE_CPP_STANDARD) && (KOTEK_USE_CPP_STANDARD >= 20)
using std::is_constant_evaluated;
#else
// C++17 lacks this C++20 query; the value is always false at runtime.
inline bool is_constant_evaluated() noexcept { return false; }
#endif
using std::find_if;
using std::make_pair;
using std::max;
using std::min;
using std::move;
using std::mt19937_64;
using std::next;
using std::nothrow;
using std::numeric_limits;
using std::sort;
using std::swap;
#if defined(KOTEK_USE_LEGACY_COMPILER)
template <typename T>
using underlying_type_t = typename std::underlying_type<T>::type;
#else
using std::underlying_type_t;
#endif
using std::unique;
#endif

template <typename T>
T align_up(T val, T alignment) KOTEK_CPP_KEYWORD_NOEXCEPT
{
	return (val + alignment - (T)1) & ~(alignment - (T)1);
}

template <typename T>
T align_down(T val, T alignment) KOTEK_CPP_KEYWORD_NOEXCEPT
{
	return val & ~(alignment - (T)1);
}

/// @brief \~english use this for generating ids when you deallocated something
/// you also need to release that id to pool
/// no dynamic memory allocation except for constructor (fills queue from
/// 0..254) the invalid value of this will be uint8_t::max your pool of possible
/// ids from 0 to 254 (for performance critical resource management that's
/// enough)
class ktkUint8GeneratorID
{
public:
	ktkUint8GeneratorID(kun_ktk uint8_t max_size)
	{
		for (kun_ktk uint8_t i = 0; i < max_size; ++i)
		{
			this->m_storage.push(i);
		}
	}

	ktkUint8GeneratorID()
	{
		const kun_ktk uint8_t _kMaxSize =
			std::numeric_limits<kun_ktk uint8_t>::max();

		for (kun_ktk uint8_t i = 0; i < _kMaxSize; ++i)
		{
			this->m_storage.push(i);
		}
	}

	~ktkUint8GeneratorID() {}

	inline kun_ktk uint8_t allocate(void) KOTEK_CPP_KEYWORD_NOEXCEPT
	{
		const kun_ktk uint8_t _kMaxSize =
			std::numeric_limits<kun_ktk uint8_t>::max();

		kun_ktk uint8_t result = _kMaxSize;
		if (this->m_storage.empty())
		{
			KOTEK_ASSERT(
				false, "you try to allocate new id but you wasted all!");
			return result;
		}

		result = this->m_storage.front();
		this->m_storage.pop();

		return result;
	}

	inline void deallocate(kun_ktk uint8_t id) KOTEK_CPP_KEYWORD_NOEXCEPT
	{
		const kun_ktk uint8_t _kMaxSize =
			std::numeric_limits<kun_ktk uint8_t>::max();

		if (id < _kMaxSize)
		{
			this->m_storage.push(id);
		}
	}

private:
	ktk_queue<kun_ktk uint8_t, 255>
		m_storage;
};

bool is_equal(
	float a, float b, float relative_difference_factor = kun_ktk kMin_Float)
	KOTEK_CPP_KEYWORD_NOEXCEPT;

bool is_equal(
	double a, double b, double relative_difference_factor = kun_ktk kMin_Double)
	KOTEK_CPP_KEYWORD_NOEXCEPT;

bool is_equal(long double a, long double b,
	long double relative_difference_factor = kun_ktk kMin_Long_Double)
	KOTEK_CPP_KEYWORD_NOEXCEPT;

template <std::size_t N>
struct ktkFixedStringTemplateWrapper
{
	char str[N];

	inline constexpr ktkFixedStringTemplateWrapper(const char (&s)[N])
	{
		for (std::size_t i = 0; i < N; ++i)
			str[i] = s[i];
	}

	// Equality operator for if constexpr comparisons.
	inline constexpr bool operator==(
		const ktkFixedStringTemplateWrapper& other) const
	{
		for (std::size_t i = 0; i < N; ++i)
		{
			if (str[i] != other.str[i])
				return false;
		}
		return true;
	}
};

/// @brief not for user
void __set_thread_name(unsigned int thread_id, const char* p_name);

/// @brief you must call this inside scope of thread's function execution
/// @param name passed string that will be copied internally, string must be
/// valid
void set_thread_name(const char* name);

KOTEK_END_NAMESPACE_KTK

template <std::size_t Length>
using templated_constexpr_string_t =
	kun_ktk ktkFixedStringTemplateWrapper<Length>;

KOTEK_END_NAMESPACE_KOTEK
