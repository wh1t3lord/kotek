#pragma once

#include <kotek.core.containers.variant/include/kotek_core_containers_variant.h>
#include <kotek.core.containers.filesystem.path/include/kotek_core_containers_filesystem_path.h>
#include <kotek.core.ecs/include/kotek_core_ecs.h>

#include <algorithm>
#include <cstdlib>
#include <limits>
#include <tuple>
#include <type_traits>

KOTEK_BEGIN_NAMESPACE_KOTEK
KOTEK_BEGIN_NAMESPACE_KTK

template<typename T, typename Variant>
struct is_in_variant;

template<typename T, typename... Args>
struct is_in_variant<T, static_variant<Args...>>
{
	static const bool value =
		legacy_variant_detail::index_of<T, Args...>::value != legacy_variant_detail::npos;
};

template<typename T>
struct is_variant : std::false_type
{
};

template<typename... Args>
struct is_variant<static_variant<Args...>> : std::true_type
{
};

template<typename T>
struct is_tuple : std::false_type
{
};

template<typename... Args>
struct is_tuple<std::tuple<Args...>> : std::true_type
{
};

template<typename Tuple, typename Variant>
struct args_in_variant;

template<typename... Args, typename Variant>
struct args_in_variant<std::tuple<Args...>, Variant>
{
	static const bool value = std::conjunction<is_in_variant<Args, Variant>...>::value;
};

template<typename Tuple, typename Variant>
bool are_args_in_variant()
{
	return args_in_variant<Tuple, Variant>::value;
}

template<typename TypeFromTuple, typename VariantType>
bool variant_holds_alternative(const VariantType& value)
{
	return std::holds_alternative<TypeFromTuple>(value);
}

template<typename ArgTuple, typename Container, size_t... Indices>
bool check_args_impl(const Container& args, std::index_sequence<Indices...>)
{
	bool result = args.size() == sizeof...(Indices);
	const bool checks[] = {true,
		(std::holds_alternative<std::tuple_element_t<Indices, ArgTuple>>(args[Indices]) &&
			result)...};
	for (size_t i = 1; i < sizeof...(Indices) + 1; ++i)
		result = result && checks[i];
	return result;
}

template<typename ArgTuple, typename Container>
bool check_args(const Container& args)
{
	return check_args_impl<ArgTuple>(args,
		std::make_index_sequence<std::tuple_size<ArgTuple>::value>{});
}

template<typename T>
std::string_view type_name()
{
	std::string_view signature = __FUNCSIG__;
	const std::string_view prefix = "type_name<";
	const std::string_view suffix = ">(void)";
	const size_t begin = signature.find(prefix);
	if (begin == std::string_view::npos)
		return "unknown";
	const size_t name_begin = begin + prefix.size();
	const size_t end = signature.find(suffix, name_begin);
	return signature.substr(name_begin, end - name_begin);
}

template<typename Tuple, size_t Count>
struct tuple_type_info_writer
{
	static void append(static_cstring<512>& output)
	{
		tuple_type_info_writer<Tuple, Count - 1>::append(output);
		const auto name = type_name<std::tuple_element_t<Count - 1, Tuple>>();
		output.append(name.data(), name.size());
		if (Count > 1)
			output.append(", ");
	}
};

template<typename Tuple>
struct tuple_type_info_writer<Tuple, 0>
{
	static void append(static_cstring<512>&) {}
};

template<typename Tuple>
static_cstring<512> get_tuple_type_info()
{
	static_cstring<512> output;
	tuple_type_info_writer<Tuple, std::tuple_size<Tuple>::value>::append(output);
	return output;
}

struct variant_type_info_visitor
{
	explicit variant_type_info_visitor(static_cstring<512>& output) : m_output(output) {}

	template<typename T>
	void operator()(const T&)
	{
		const auto name = type_name<T>();
		m_output.append(name.data(), name.size());
	}

	static_cstring<512>& m_output;
};

template<typename Container>
static_cstring<512> get_variant_container_types(const Container& container)
{
	static_cstring<512> output;
	for (size_t i = 0; i < container.size(); ++i)
	{
		variant_type_info_visitor visitor(output);
		std::visit(visitor, container[i]);
		if (i + 1 < container.size())
			output.append(", ");
	}
	return output;
}

template<typename T>
struct is_char_array : std::false_type
{
	static const bool is_fs = false;
	static const bool is_static_cstring = false;
	static const size_t size = 0;
};

template<size_t Size>
struct is_char_array<std::array<char, Size>> : std::true_type
{
	static const bool is_fs = false;
	static const bool is_static_cstring = false;
	static const size_t size = Size;
};

template<size_t Size>
struct is_char_array<static_cstring<Size>> : std::true_type
{
	static const bool is_fs = false;
	static const bool is_static_cstring = true;
	static const size_t size = Size;
};

template<size_t Size>
struct is_char_array<KUN_FILESYSTEM static_path<Size>> : std::true_type
{
	static const bool is_fs = true;
	static const bool is_static_cstring = false;
	static const size_t size = Size;
};

struct bool_tag {};
struct integral_tag {};
struct floating_tag {};
struct char_array_tag {};
struct string_tag {};
struct char_string_pointer_tag {};
struct custom_tag {};

template<typename T>
struct dependent_false : std::false_type
{
};

template<typename T>
struct select_integral_tag
{
	using type = typename std::conditional<is_char_array<T>::value,
		char_array_tag, integral_tag>::type;
};

template<typename T>
struct select_tag
{
	using type = typename std::conditional<is_char_array<T>::value,
		char_array_tag,
		typename std::conditional<std::is_integral<T>::value,
			integral_tag,
			typename std::conditional<std::is_floating_point<T>::value,
				floating_tag,
				typename std::conditional<std::is_same<T, const char*>::value,
					char_string_pointer_tag, custom_tag>::type>::type>::type>::type;
};

template<>
struct select_tag<bool>
{
	using type = bool_tag;
};

template<typename T>
T convert_impl(std::string_view str, bool& status, bool_tag)
{
	if (str == "true" || str == "1" || str == "on")
		return static_cast<T>(true);
	if (str == "false" || str == "0" || str == "off")
		return static_cast<T>(false);
	status = false;
	return static_cast<T>(false);
}

inline bool legacy_copy_conversion_text(std::string_view str,
	static_cstring<128>& output)
{
	if (str.size() >= output.capacity())
		return false;
	output.assign(str.data(), str.size());
	return true;
}

template<typename T>
T convert_impl(std::string_view str, bool& status, integral_tag)
{
	static_cstring<128> text;
	if (!legacy_copy_conversion_text(str, text))
	{
		status = false;
		return T();
	}
	char* p_end = nullptr;
	if (std::is_unsigned<T>::value)
	{
		const unsigned long long value = _strtoui64(text.c_str(), &p_end, 10);
		if (!p_end || *p_end != '\0' || value > std::numeric_limits<T>::max())
		{
			status = false;
			return T();
		}
		return static_cast<T>(value);
	}
	const long long value = _strtoi64(text.c_str(), &p_end, 10);
	if (!p_end || *p_end != '\0' || value < std::numeric_limits<T>::lowest() ||
		value > std::numeric_limits<T>::max())
	{
		status = false;
		return T();
	}
	return static_cast<T>(value);
}

template<typename T>
T convert_impl(std::string_view str, bool& status, floating_tag)
{
	static_cstring<128> text;
	if (!legacy_copy_conversion_text(str, text))
	{
		status = false;
		return T();
	}
	char* p_end = nullptr;
	const double value = strtod(text.c_str(), &p_end);
	if (!p_end || *p_end != '\0' || value < std::numeric_limits<T>::lowest() ||
		value > std::numeric_limits<T>::max())
	{
		status = false;
		return T();
	}
	return static_cast<T>(value);
}

template<typename T>
T convert_impl(std::string_view str, bool& status, char_array_tag)
{
	T output{};
	if (str.size() > is_char_array<T>::size)
	{
		status = false;
		return output;
	}
	output = str;
	return output;
}

template<typename T>
T convert_impl(std::string_view str, bool&, string_tag)
{
	return T(str);
}

template<typename T>
T convert_impl(std::string_view str, bool&, char_string_pointer_tag)
{
	return T(str.data());
}

template<typename T>
T convert_impl(std::string_view, bool&, custom_tag)
{
	static_assert(dependent_false<T>::value,
		"No conversion provided for custom type T. Specialize convert_impl.");
	return T();
}

template<typename T>
T convert_from_string(std::string_view str, bool& status)
{
	return convert_impl<T>(str, status, typename select_tag<T>::type{});
}

template<typename Variant, typename T, typename ReturnContainer>
void fill_one_variant(ReturnContainer& result, std::string_view input)
{
	bool status = true;
	const T value = convert_from_string<T>(input, status);
	if (status)
		result.push_back(value);
	else if (is_in_variant<cstring, Variant>::value)
		result.push_back(cstring(input.data(), input.size()));
}

template<typename Variant, typename ReturnContainer, typename InputContainer,
	typename... Ts>
struct fill_variant_legacy_impl;

template<typename Variant, typename ReturnContainer, typename InputContainer>
struct fill_variant_legacy_impl<Variant, ReturnContainer, InputContainer>
{
	static void run(ReturnContainer&, const InputContainer&, size_t) {}
};

template<typename Variant, typename ReturnContainer, typename InputContainer,
	typename Last>
struct fill_variant_legacy_impl<Variant, ReturnContainer, InputContainer, Last>
{
	static void run(ReturnContainer& result, const InputContainer& input,
		size_t index)
	{
		fill_one_variant<Variant, Last>(result, input[index]);
	}
};

template<typename Variant, typename ReturnContainer, typename InputContainer,
	typename First, typename... Rest>
struct fill_variant_legacy_impl<Variant, ReturnContainer, InputContainer,
	First, Rest...>
{
	static void run(ReturnContainer& result, const InputContainer& input,
		size_t index)
	{
		fill_one_variant<Variant, First>(result, input[index]);
		fill_variant_legacy_impl<Variant, ReturnContainer, InputContainer,
			Rest...>::run(result, input, index + 1);
	}
};

template<typename Variant, typename ReturnContainer, typename InputContainer,
	typename... Ts>
ReturnContainer fill_vector_variant(const InputContainer& input)
{
	ReturnContainer result;
	if (input.size() != sizeof...(Ts))
		return result;
	fill_variant_legacy_impl<Variant, ReturnContainer, InputContainer,
		Ts...>::run(result, input, 0);
	return result;
}

KOTEK_END_NAMESPACE_KTK
KOTEK_END_NAMESPACE_KOTEK
