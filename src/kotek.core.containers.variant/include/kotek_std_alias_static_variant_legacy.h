#pragma once

// Native v120 bounded variant. Type lists use aligned storage and recursive
// compile-time dispatch; no heap, exceptions, RTTI, or variable templates.

#include <cassert>
#include <cstddef>
#include <new>
#include <type_traits>
#include <utility>

KOTEK_BEGIN_NAMESPACE_KOTEK
KOTEK_BEGIN_NAMESPACE_KTK

namespace legacy_variant_detail
{
	static const size_t npos = static_cast<size_t>(-1);

	template<typename T, typename... Args>
	struct index_of;

	template<typename T, typename Last>
	struct index_of<T, Last>
	{
		static const size_t value = std::is_same<T, Last>::value ? 0 : npos;
	};

	template<size_t Value>
	struct increment
	{
		static const size_t value = Value + 1;
	};

	template<>
	struct increment<npos>
	{
		static const size_t value = npos;
	};

	template<typename T, typename First, typename... Rest>
	struct index_of<T, First, Rest...>
	{
		static const size_t next = index_of<T, Rest...>::value;
		static const size_t value = std::is_same<T, First>::value ? 0 : increment<next>::value;
	};

	template<size_t Index, typename... Args>
	struct type_at;

	template<typename First, typename... Rest>
	struct type_at<0, First, Rest...>
	{
		using type = First;
	};

	template<size_t Index, typename First, typename... Rest>
	struct type_at<Index, First, Rest...>
	{
		using type = typename type_at<Index - 1, Rest...>::type;
	};

	template<typename... Args>
	struct storage_for;

	template<typename Last>
	struct storage_for<Last>
	{
		static const size_t size = sizeof(Last);
		static const size_t align = std::alignment_of<Last>::value;
	};

	template<typename First, typename... Rest>
	struct storage_for<First, Rest...>
	{
		static const size_t rest_size = storage_for<Rest...>::size;
		static const size_t rest_align = storage_for<Rest...>::align;
		static const size_t size = sizeof(First) > rest_size ? sizeof(First) : rest_size;
		static const size_t align = std::alignment_of<First>::value > rest_align ?
			std::alignment_of<First>::value : rest_align;
	};

	template<size_t Index, typename Variant, bool End = (Index == Variant::arity)>
	struct runtime
	{
		using type = typename Variant::template alternative<Index>;

		static void destroy(Variant& value)
		{
			if (value.m_index == Index)
				reinterpret_cast<type*>(&value.m_storage)->~type();
			else
				runtime<Index + 1, Variant>::destroy(value);
		}

		static void copy(Variant& destination, const Variant& source)
		{
			if (source.m_index == Index)
				new (&destination.m_storage) type(*reinterpret_cast<const type*>(&source.m_storage));
			else
				runtime<Index + 1, Variant>::copy(destination, source);
		}

		static void move(Variant& destination, Variant& source)
		{
			if (source.m_index == Index)
				new (&destination.m_storage) type(std::move(*reinterpret_cast<type*>(&source.m_storage)));
			else
				runtime<Index + 1, Variant>::move(destination, source);
		}
	};

	template<size_t Index, typename Variant>
	struct runtime<Index, Variant, true>
	{
		static void destroy(Variant&) {}
		static void copy(Variant&, const Variant&) {}
		static void move(Variant&, Variant&) {}
	};
}

template<typename... Args>
class static_variant
{
public:
	using types = static_variant<Args...>;
	template<size_t Index>
	using alternative = typename legacy_variant_detail::type_at<Index, Args...>::type;
	static const size_t arity = sizeof...(Args);

	static_variant() : m_index(0)
	{
		using first = alternative<0>;
		new (&m_storage) first();
	}

	static_variant(const static_variant& other) : m_index(other.m_index)
	{
		legacy_variant_detail::runtime<0, types>::copy(*this, other);
	}

	static_variant(static_variant&& other) : m_index(other.m_index)
	{
		legacy_variant_detail::runtime<0, types>::move(*this, other);
	}

	template<typename T>
	static_variant(T&& value) : m_index(
		legacy_variant_detail::index_of<typename std::decay<T>::type, Args...>::value)
	{
		using value_type = typename std::decay<T>::type;
		new (&m_storage) value_type(std::forward<T>(value));
	}

	~static_variant()
	{
		legacy_variant_detail::runtime<0, types>::destroy(*this);
	}

	static_variant& operator=(const static_variant& other)
	{
		if (this != &other)
		{
			legacy_variant_detail::runtime<0, types>::destroy(*this);
			m_index = other.m_index;
			legacy_variant_detail::runtime<0, types>::copy(*this, other);
		}
		return *this;
	}

	static_variant& operator=(static_variant&& other)
	{
		if (this != &other)
		{
			legacy_variant_detail::runtime<0, types>::destroy(*this);
			m_index = other.m_index;
			legacy_variant_detail::runtime<0, types>::move(*this, other);
		}
		return *this;
	}

	template<typename T>
	static_variant& operator=(T&& value)
	{
		legacy_variant_detail::runtime<0, types>::destroy(*this);
		using value_type = typename std::decay<T>::type;
		new (&m_storage) value_type(std::forward<T>(value));
		m_index = legacy_variant_detail::index_of<value_type, Args...>::value;
		return *this;
	}

	size_t index() const noexcept { return m_index; }

	template<size_t Index>
	alternative<Index>& get_at()
	{
		using type = alternative<Index>;
		assert(m_index == Index);
		return *reinterpret_cast<type*>(&m_storage);
	}

	template<size_t Index>
	const alternative<Index>& get_at() const
	{
		using type = alternative<Index>;
		assert(m_index == Index);
		return *reinterpret_cast<const type*>(&m_storage);
	}

private:
	template<size_t Index, typename Variant, bool End>
	friend struct legacy_variant_detail::runtime;

	typename std::aligned_storage<
		legacy_variant_detail::storage_for<Args...>::size,
		legacy_variant_detail::storage_for<Args...>::align>::type m_storage;
	size_t m_index;
};

template<typename Type, typename... Args>
bool holds_alternative(const static_variant<Args...>& value) noexcept
{
	return value.index() == legacy_variant_detail::index_of<Type, Args...>::value;
}

template<typename Type, typename... Args>
Type& get(static_variant<Args...>& value) noexcept
{
	return value.template get_at<legacy_variant_detail::index_of<Type, Args...>::value>();
}

template<typename Type, typename... Args>
const Type& get(const static_variant<Args...>& value) noexcept
{
	return value.template get_at<legacy_variant_detail::index_of<Type, Args...>::value>();
}

template<typename Type, typename... Args>
Type* get_if(static_variant<Args...>* p_value) noexcept
{
	return p_value && holds_alternative<Type>(*p_value) ? &get<Type>(*p_value) : nullptr;
}

template<typename Type, typename... Args>
const Type* get_if(const static_variant<Args...>* p_value) noexcept
{
	return p_value && holds_alternative<Type>(*p_value) ? &get<Type>(*p_value) : nullptr;
}

namespace legacy_variant_detail
{
	template<size_t Index, typename Variant, typename Visitor,
		bool End = (Index == Variant::arity)>
	struct visit_runtime
	{
		using result_type = decltype(std::declval<Visitor&>()(
			std::declval<Variant&>().template get_at<0>()));

		static result_type apply(Variant& value, Visitor& visitor)
		{
			if (value.index() == Index)
				return visitor(value.template get_at<Index>());
			return visit_runtime<Index + 1, Variant, Visitor>::apply(value, visitor);
		}
	};

	template<size_t Index, typename Variant, typename Visitor>
	struct visit_runtime<Index, Variant, Visitor, true>
	{
		using result_type = decltype(std::declval<Visitor&>()(
			std::declval<Variant&>().template get_at<0>()));

		static result_type apply(Variant&, Visitor&)
		{
			return result_type();
		}
	};
}

template<typename Visitor, typename... Args>
auto visit(Visitor&& visitor, static_variant<Args...>& value)
	-> decltype(visitor(value.template get_at<0>()))
{
	return legacy_variant_detail::visit_runtime<0, static_variant<Args...>, Visitor>::apply(
		value, visitor);
}

template<typename Visitor, typename... Args>
auto visit(Visitor&& visitor, const static_variant<Args...>& value)
	-> decltype(visitor(value.template get_at<0>()))
{
	return legacy_variant_detail::visit_runtime<0, const static_variant<Args...>, Visitor>::apply(
		value, visitor);
}

KOTEK_END_NAMESPACE_KTK
KOTEK_END_NAMESPACE_KOTEK

// std::variant call sites keep their existing spelling in the legacy build.
namespace std
{
	struct monostate
	{
	};

	template<typename... Args>
	using variant = KUN_KOTEK KUN_KTK static_variant<Args...>;

	template<typename Type, typename... Args>
	bool holds_alternative(const KUN_KOTEK KUN_KTK static_variant<Args...>& value)
	{
		return KUN_KOTEK KUN_KTK holds_alternative<Type>(value);
	}

	template<typename Type, typename... Args>
	Type& get(KUN_KOTEK KUN_KTK static_variant<Args...>& value)
	{
		return KUN_KOTEK KUN_KTK get<Type>(value);
	}

	template<typename Type, typename... Args>
	const Type& get(const KUN_KOTEK KUN_KTK static_variant<Args...>& value)
	{
		return KUN_KOTEK KUN_KTK get<Type>(value);
	}

	template<typename Type, typename... Args>
	Type* get_if(KUN_KOTEK KUN_KTK static_variant<Args...>* p_value)
	{
		return KUN_KOTEK KUN_KTK get_if<Type>(p_value);
	}

	template<typename Type, typename... Args>
	const Type* get_if(const KUN_KOTEK KUN_KTK static_variant<Args...>* p_value)
	{
		return KUN_KOTEK KUN_KTK get_if<Type>(p_value);
	}

	template<typename Visitor, typename... Args>
	auto visit(Visitor&& visitor, KUN_KOTEK KUN_KTK static_variant<Args...>& value)
		-> decltype(KUN_KOTEK KUN_KTK visit(std::forward<Visitor>(visitor), value))
	{
		return KUN_KOTEK KUN_KTK visit(std::forward<Visitor>(visitor), value);
	}

	template<typename Visitor, typename... Args>
	auto visit(Visitor&& visitor, const KUN_KOTEK KUN_KTK static_variant<Args...>& value)
		-> decltype(KUN_KOTEK KUN_KTK visit(std::forward<Visitor>(visitor), value))
	{
		return KUN_KOTEK KUN_KTK visit(std::forward<Visitor>(visitor), value);
	}
}
