#include "solution_generator.h"

#include <ctype.h>
#include <stdarg.h>
#include <string.h>
#include <windows.h>

namespace
{
	using text_t = zircon_vs2013_solution_generator::text_t;
	using path_t = zircon_vs2013_solution_generator::path_t;

	bool text_equals(const text_t& left, const char* p_right) K2_NOEXCEPT
	{
		return p_right && left == p_right;
	}

	bool text_empty(const text_t& value) K2_NOEXCEPT
	{
		return value.empty();
	}

	bool command_needs_arguments(const text_t& name) K2_NOEXCEPT
	{
		const char* p_commands[] = {
			"project", "set", "add_subdirectory", "kotek_add_defines_subdirectory",
			"kotek_add_library", "add_library",
			"add_executable", "target_sources", "target_link_libraries",
			"kotek_target_link_libraries", "add_dependencies", "set_target_properties",
			"if", "elseif", "else", "endif", "function", "endfunction", "return"
		};
		for (const char* p_command : p_commands)
		{
			if (name == p_command)
				return true;
		}
		return false;
	}

	void write_format(FILE* p_file, const char* p_format, ...) K2_NOEXCEPT
	{
		if (!p_file || !p_format)
			return;
		va_list args;
		va_start(args, p_format);
		vfprintf(p_file, p_format, args);
		va_end(args);
	}

	template<typename string_t>
	string_t substring(const string_t& value, size_t begin,
		size_t count = string_t::npos) K2_NOEXCEPT
	{
		if (begin >= value.size())
			return string_t();
		return value.substr(begin, count);
	}

	bool contains(const text_t& value, const char* p_needle) K2_NOEXCEPT
	{
		return p_needle && value.find(p_needle) != text_t::npos;
	}

	path_t append_path(const path_t& left, const path_t& right) K2_NOEXCEPT
	{
		path_t result = left;
		if (!result.empty() && result.back() != '/' && result.back() != '\\')
			result += '/';
		result += right;
		return result;
	}

	path_t absolute_path(const char* p_path) K2_NOEXCEPT
	{
		if (!p_path || !p_path[0])
			return path_t();
		char buffer[MAX_PATH]{};
		const DWORD length = GetFullPathNameA(p_path, MAX_PATH, buffer, nullptr);
		if (length == 0 || length >= MAX_PATH)
			return path_t();
		return path_t(buffer);
	}

	bool files_equal(const path_t& left, const path_t& right) K2_NOEXCEPT
	{
		FILE* p_left = fopen(left.c_str(), "rb");
		FILE* p_right = fopen(right.c_str(), "rb");
		if (!p_left || !p_right)
		{
			if (p_left)
				fclose(p_left);
			if (p_right)
				fclose(p_right);
			return false;
		}

		char left_buffer[4096];
		char right_buffer[4096];
		bool equal = true;
		for (;;)
		{
			const size_t left_count = fread(left_buffer, 1, sizeof(left_buffer), p_left);
			const size_t right_count = fread(right_buffer, 1, sizeof(right_buffer), p_right);
			if (left_count != right_count ||
				(left_count && memcmp(left_buffer, right_buffer, left_count) != 0))
			{
				equal = false;
				break;
			}
			if (left_count == 0)
				break;
		}
		fclose(p_left);
		fclose(p_right);
		return equal;
	}

	bool publish_output_file(const path_t& staged, const path_t& destination) K2_NOEXCEPT
	{
		if (files_equal(staged, destination))
			return DeleteFileA(staged.c_str()) != 0;
		return MoveFileExA(staged.c_str(), destination.c_str(),
			MOVEFILE_REPLACE_EXISTING | MOVEFILE_WRITE_THROUGH) != 0;
	}

	FILE* open_staged_output(const path_t& destination, path_t& out_staged) K2_NOEXCEPT
	{
		out_staged = destination;
		out_staged += ".tmp";
		return fopen(out_staged.c_str(), "wb");
	}

	bool create_one_directory(const path_t& path) K2_NOEXCEPT
	{
		if (path.empty())
			return false;
		const DWORD attributes = GetFileAttributesA(path.c_str());
		if (attributes != INVALID_FILE_ATTRIBUTES)
			return (attributes & FILE_ATTRIBUTE_DIRECTORY) != 0;
		return CreateDirectoryA(path.c_str(), nullptr) != 0;
	}

	bool create_directory_if_missing(const path_t& path) K2_NOEXCEPT
	{
		path_t current = path;
		for (size_t i = 0; i < current.size(); ++i)
		{
			if (current[i] != '/' && current[i] != '\\')
				continue;
			if (i == 0 || (i == 2 && current[1] == ':'))
				continue;
			const char separator = current[i];
			current[i] = '\0';
			const bool created = create_one_directory(current);
			current[i] = separator;
			if (!created)
				return false;
		}
		return create_one_directory(current);
	}

	path_t relative_directory(const path_t& from, const path_t& to) K2_NOEXCEPT
	{
		path_t from_path = from;
		path_t to_path = to;
		for (char& symbol : from_path)
			if (symbol == '\\') symbol = '/';
		for (char& symbol : to_path)
			if (symbol == '\\') symbol = '/';
		if (!from_path.empty() && from_path.back() != '/') from_path += '/';
		if (!to_path.empty() && to_path.back() != '/') to_path += '/';

		size_t common = 0;
		const size_t limit = from_path.size() < to_path.size() ? from_path.size() : to_path.size();
		while (common < limit && from_path[common] == to_path[common])
			++common;
		while (common > 0 && from_path[common - 1] != '/')
			--common;
		if (common == 0)
			return to_path;

		path_t result;
		size_t cursor = common;
		while (cursor < from_path.size())
		{
			while (cursor < from_path.size() && from_path[cursor] == '/') ++cursor;
			if (cursor >= from_path.size()) break;
			result += "../";
			const size_t slash = from_path.find('/', cursor);
			cursor = slash == path_t::npos ? from_path.size() : slash + 1;
		}
		if (common < to_path.size())
			result += to_path.substr(common);
		if (result.empty())
			result = "./";
		return result;
	}

	uint64_t fnv1a64(const text_t& name, const path_t& directory) K2_NOEXCEPT
	{
		uint64_t hash = 14695981039346656037ULL;
		const char* p_parts[] = {name.c_str(), directory.c_str()};
		for (const char* p_part : p_parts)
		{
			for (const unsigned char* p = reinterpret_cast<const unsigned char*>(p_part);
				*p; ++p)
			{
				hash ^= *p;
				hash *= 1099511628211ULL;
			}
		}
		return hash;
	}
}

void zircon_vs2013_solution_generator::set_toolset(const char* p_toolset) K2_NOEXCEPT
{
	if (p_toolset)
		m_toolset = p_toolset;
}

zircon_vs2013_solution_generator::text_t
zircon_vs2013_solution_generator::make_entry_symbol(
	const text_t& init_symbol, const char* p_verb) const K2_NOEXCEPT
{
	text_t result;
	if (!p_verb || init_symbol.find("InitializeModule_") != 0)
		return result;
	result = p_verb;
	result += "Module_";
	result += init_symbol.substr(17);
	return result;
}

bool zircon_vs2013_solution_generator::source_contains(
	const project_t& project, const text_t& symbol) const K2_NOEXCEPT
{
	if (symbol.empty())
		return false;
	char buffer[4096];
	for (uint32_t source_index : project.m_sources)
	{
		const text_t& argument = m_text_storage[source_index];
		if (argument.find(".cpp") == text_t::npos)
			continue;
		path_t source = source_path(argument, project.m_source_directory);
		if (!((source.size() >= 2 && source[1] == ':') ||
			(!source.empty() && source[0] == '/')))
			source = append_path(m_source_root, source);
		FILE* p_file = fopen(source.c_str(), "rb");
		if (!p_file)
			continue;
		bool found = false;
		while (fgets(buffer, sizeof(buffer), p_file))
		{
			if (strstr(buffer, symbol.c_str()))
			{
				found = true;
				break;
			}
		}
		fclose(p_file);
		if (found)
			return true;
	}
	return false;
}

zircon_vs2013_solution_generator::path_t
zircon_vs2013_solution_generator::normalize(const path_t& path) const K2_NOEXCEPT
{
	path_t input = path;
	for (char& symbol : input)
	{
		if (symbol == '\\')
			symbol = '/';
	}

	path_t result;
	size_t cursor = 0;
	const size_t length = input.size();
	if (length >= 2 && isalpha(static_cast<unsigned char>(input[0])) && input[1] == ':')
	{
		result.assign(input.data(), 2);
		cursor = 2;
	}
	if (cursor < length && input[cursor] == '/')
	{
		result += '/';
		++cursor;
	}

	while (cursor < length)
	{
		while (cursor < length && input[cursor] == '/')
			++cursor;
		const size_t begin = cursor;
		while (cursor < length && input[cursor] != '/')
			++cursor;
		if (begin == cursor)
			continue;

		const text_t segment = substring(input, begin, cursor - begin);
		if (segment == ".")
			continue;
		if (segment == "..")
		{
			const size_t last_slash = result.find_last_of("/\\");
			if (last_slash != path_t::npos)
			{
				const size_t minimum = (result.size() >= 3 && result[1] == ':') ? 3u : 1u;
				if (last_slash >= minimum)
					result = result.substr(0, last_slash);
			}
			continue;
		}
		if (!result.empty() && result.back() != '/')
			result += '/';
		result += segment;
	}
	if (result.empty())
		result = ".";
	return result;
}

zircon_vs2013_solution_generator::path_t
zircon_vs2013_solution_generator::relative_to_root(const path_t& path) const K2_NOEXCEPT
{
	const path_t normalized = normalize(path);
	if (normalized.size() > m_source_root.size() &&
		strncmp(normalized.c_str(), m_source_root.c_str(), m_source_root.size()) == 0 &&
		normalized[m_source_root.size()] == '/')
	{
		return normalized.substr(m_source_root.size() + 1);
	}
	return normalized;
}

zircon_vs2013_solution_generator::path_t
zircon_vs2013_solution_generator::source_path(const text_t& argument,
	const path_t& directory) const K2_NOEXCEPT
{
	path_t value = argument.c_str();
	value = expand_path(value);
	if (value.empty())
		return value;
	if ((value.size() >= 2 && value[1] == ':') || value[0] == '/' || value[0] == '\\')
		return relative_to_root(value);
	return relative_to_root(append_path(directory, value));
}

uint32_t zircon_vs2013_solution_generator::intern_text(const text_t& value) K2_NOEXCEPT
{
	for (uint32_t i = 0; i < m_text_storage.size(); ++i)
	{
		if (m_text_storage[i] == value)
			return i;
	}
	if (m_text_storage.size() >= m_text_storage.capacity())
	{
		set_error("text storage capacity exceeded");
		return 0;
	}
	m_text_storage.push_back(value);
	return static_cast<uint32_t>(m_text_storage.size() - 1);
}

uint32_t zircon_vs2013_solution_generator::find_variable(const text_t& name) const K2_NOEXCEPT
{
	for (uint32_t i = 0; i < m_variables.size(); ++i)
	{
		if (m_variables[i].m_name == name)
			return i;
	}
	return static_cast<uint32_t>(m_variables.capacity());
}

uint32_t zircon_vs2013_solution_generator::find_project(const text_t& name) const K2_NOEXCEPT
{
	for (uint32_t i = 0; i < m_projects.size(); ++i)
	{
		if (m_projects[i].m_name == name)
			return i;
	}
	return static_cast<uint32_t>(m_projects.capacity());
}

template<typename string_t>
string_t zircon_vs2013_solution_generator::expand_value(
	const string_t& value) const K2_NOEXCEPT
{
	string_t result;
	size_t cursor = 0;
	while (cursor < value.size())
	{
		const size_t begin = value.find("${", cursor);
		if (begin == string_t::npos)
		{
			result += value.substr(cursor);
			break;
		}
		result += value.substr(cursor, begin - cursor);
		const size_t end = value.find('}', begin + 2);
		if (end == string_t::npos)
		{
			result += value.substr(begin);
			break;
		}
		const text_t name = value.substr(begin + 2, end - begin - 2).c_str();
		if (name == "PROJECT_NAME")
			result += m_project_name;
		else if (name == "PROJECT_SOURCE_DIR" || name == "CMAKE_CURRENT_SOURCE_DIR")
			result += m_current_directory;
		else if (name == "CMAKE_BINARY_DIR")
			result += m_output_directory;
		else
		{
			const uint32_t index = find_variable(name);
			if (index < m_variables.size())
			{
				for (uint32_t value_index : m_variables[index].m_values)
					result += m_text_storage[value_index];
			}
		}
		cursor = end + 1;
	}
	return result;
}

zircon_vs2013_solution_generator::text_t
zircon_vs2013_solution_generator::expand(const text_t& value) const K2_NOEXCEPT
{
	return expand_value(value);
}

zircon_vs2013_solution_generator::path_t
zircon_vs2013_solution_generator::expand_path(const path_t& value) const K2_NOEXCEPT
{
	return expand_value(value);
}

void zircon_vs2013_solution_generator::append_values(const text_t& argument,
	value_list_t& out_values) K2_NOEXCEPT
{
	if (argument.size() >= 3 && argument[0] == '$' && argument[1] == '{')
	{
		const text_t name = argument.substr(2, argument.size() - 3);
		const uint32_t index = find_variable(name);
		if (index < m_variables.size())
		{
			for (uint32_t value : m_variables[index].m_values)
			{
				if (out_values.size() >= out_values.capacity())
				{
					set_error("value list capacity exceeded");
					return;
				}
				out_values.push_back(value);
			}
		}
		return;
	}

	const text_t expanded = expand(argument);
	size_t begin = 0;
	while (begin <= expanded.size())
	{
		const size_t semicolon = expanded.find(';', begin);
		const size_t end = semicolon == text_t::npos ? expanded.size() : semicolon;
		if (end > begin)
		{
			const uint32_t index = intern_text(expanded.substr(begin, end - begin));
			if (m_failed)
				return;
			bool duplicate = false;
			for (uint32_t existing : out_values)
			{
				if (existing == index)
				{
					duplicate = true;
					break;
				}
			}
			if (!duplicate)
			{
				if (out_values.size() >= out_values.capacity())
				{
					set_error("value list capacity exceeded");
					return;
				}
				out_values.push_back(index);
			}
		}
		if (semicolon == text_t::npos)
			break;
		begin = semicolon + 1;
	}
}

void zircon_vs2013_solution_generator::assign_variable(const command_t& command) K2_NOEXCEPT
{
	if (command.m_arguments.empty())
		return;
	const text_t& name = command.m_arguments[0];
	uint32_t index = find_variable(name);
	if (index >= m_variables.size())
	{
		if (m_variables.size() >= m_variables.capacity())
		{
			set_error("variable capacity exceeded");
			return;
		}
		index = static_cast<uint32_t>(m_variables.size());
		variable_t variable;
		variable.m_name = name;
		m_variables.push_back(variable);
	}
	if (m_history.size() >= m_history.capacity())
	{
		set_error("variable history capacity exceeded");
		return;
	}
	history_t history;
	history.m_variable_index = index;
	history.m_previous_values = m_variables[index].m_values;
	m_history.push_back(history);
	m_variables[index].m_values.clear();
	for (uint32_t i = 1; i < command.m_arguments.size(); ++i)
	{
		const text_t& argument = command.m_arguments[i];
		if (argument == "CACHE" || argument == "PARENT_SCOPE")
			break;
		append_values(argument, m_variables[index].m_values);
	}
}

bool zircon_vs2013_solution_generator::is_source_argument(const text_t& argument) const K2_NOEXCEPT
{
	if (argument.empty() || argument[0] == '$' || argument[0] == '-' || argument[0] == '/')
		return false;
	const char* p_extensions[] = {".cpp", ".cxx", ".cc", ".c", ".h", ".hpp", ".inl", ".rc", ".slang"};
	for (const char* p_extension : p_extensions)
	{
		const size_t extension_length = strlen(p_extension);
		if (argument.size() >= extension_length &&
			_stricmp(argument.c_str() + argument.size() - extension_length, p_extension) == 0)
			return true;
	}
	return false;
}

void zircon_vs2013_solution_generator::append_sources(const command_t& command,
	uint32_t begin, value_list_t& out_values) K2_NOEXCEPT
{
	for (uint32_t i = begin; i < command.m_arguments.size(); ++i)
	{
		const text_t& argument = command.m_arguments[i];
		if (argument.size() >= 3 && argument[0] == '$' && argument[1] == '{')
		{
			const text_t name = argument.substr(2, argument.size() - 3);
			const uint32_t variable = find_variable(name);
			if (variable < m_variables.size())
			{
				for (uint32_t value : m_variables[variable].m_values)
				{
					const text_t& expanded = m_text_storage[value];
					if (is_source_argument(expanded))
						append_values(expanded, out_values);
				}
			}
		}
		else if (is_source_argument(argument))
			append_values(argument, out_values);
	}
}

void zircon_vs2013_solution_generator::add_project(const text_t& name,
	project_type_t type, const value_list_t& sources) K2_NOEXCEPT
{
	if (name.empty())
	{
		set_error("empty project name");
		return;
	}
	if (name == "kotek.render.bgfx" || name == "kotek.render.shared.bgfx" ||
		name == "kotek.render.nri" || name == "zircon.render.nri" ||
		name == "zircon.render.passes.bgfx" || name == "zircon.render.passes.nri")
		return; // These backends require C++17/20 and are unavailable under v120.
	if (name == "kotek.core.tests.plugin")
		return; // Its override suite is excluded; the standalone test DLL is not needed.
	uint32_t index = find_project(name);
	if (index >= m_projects.size())
	{
		if (m_projects.size() >= m_projects.capacity())
		{
			set_error("project capacity exceeded");
			return;
		}
		index = static_cast<uint32_t>(m_projects.size());
		project_t project;
		project.m_name = name;
		project.m_output_name = name;
		project.m_source_directory = m_current_directory;
		project.m_type = type;
		m_projects.push_back(project);
	}
	project_t& project = m_projects[index];
	project.m_type = type;
	for (uint32_t value : sources)
	{
		const text_t& source = m_text_storage[value];
		if (source == "src/imgui_impl_dx12.cpp" ||
			source == "src/imgui_impl_vulkan.cpp" ||
			source == "bgfx/zircon_render_pass_library_manager.cpp" ||
			source == "bgfx/zircon_render_graph_pass.cpp" ||
			source == "bgfx/zircon_render_graph_pass_editor.cpp" ||
			source == "os/zircon_render_graph_pass_console.cpp")
			continue; // Optional demos and backends unavailable in the v120 SDK.

		// The legacy harness runs the static-only subset. Dynamic/hybrid,
		// std::filesystem and C++20-only suites stay in the modern CI leg.
		const char* p_modern_tests[] = {
			"tests/kotek_core_test_containers_hybrid.cpp",
			"tests/kotek_core_test_container_unordered_set.cpp",
			"tests/kotek_core_test_container_vector.cpp",
			"tests/kotek_core_test_filesystem.cpp",
			"tests/kotek_core_test_plugin_override.cpp",
			"tests/kotek_core_test_render_nri.cpp",
			"tests/kotek_core_test_math_backends.cpp",
			"tests/kotek_core_test_json.cpp",
			"tests/kotek_core_test_json_own.cpp",
			"tests/kotek_std_utility_tests.cpp"
		};
		bool modern_only = source.find("tests/zircon_unit_tests_") != text_t::npos &&
			source != "tests/zircon_unit_tests_camera_sdk.cpp" &&
			source != "tests/zircon_unit_tests_play.cpp";
		for (const char* p_test : p_modern_tests)
			modern_only = modern_only || source == p_test;
		if (modern_only)
			continue;
		bool duplicate = false;
		for (uint32_t existing : project.m_sources)
		{
			if (existing == value)
			{
				duplicate = true;
				break;
			}
		}
		if (!duplicate)
		{
			if (project.m_sources.size() >= project.m_sources.capacity())
			{
				set_error("project source capacity exceeded");
				return;
			}
			project.m_sources.push_back(value);
			++m_source_file_count;
		}
	}
}

void zircon_vs2013_solution_generator::add_dependencies(const command_t& command) K2_NOEXCEPT
{
	if (command.m_arguments.size() < 2)
		return;
	const uint32_t target = find_project(expand(command.m_arguments[0]));
	if (target >= m_projects.size())
		return;
	for (uint32_t i = 1; i < command.m_arguments.size(); ++i)
	{
		const text_t& argument = command.m_arguments[i];
		if (argument == "PRIVATE" || argument == "PUBLIC" || argument == "INTERFACE" ||
			argument == "debug" || argument == "optimized" || argument == "general" ||
			argument.empty() || argument[0] == '$')
			continue;

		const uint32_t dependency = find_project(argument);
		if (dependency < m_projects.size())
		{
			bool duplicate = false;
			for (uint32_t existing : m_projects[target].m_dependencies)
			{
				if (existing == dependency)
				{
					duplicate = true;
					break;
				}
			}
			if (!duplicate)
			{
				if (m_projects[target].m_dependencies.size() >=
					m_projects[target].m_dependencies.capacity())
				{
					set_error("project dependency capacity exceeded");
					return;
				}
				m_projects[target].m_dependencies.push_back(dependency);
			}
			continue;
		}

		text_t raw = expand(argument);
		if (raw.find("::") != text_t::npos)
			raw = raw.substr(raw.find_last_of(':') + 1);
		if (raw.find(".lib") == text_t::npos)
			raw += ".lib";
		if (raw == "etl.lib" || raw == "tbb.lib" || raw == "tbb12_debug.lib" ||
			raw == "tbb12.lib" || raw == "fmt-header-only.lib" ||
			raw == "spdlog_header_only.lib" || raw == "bgfx.lib" || raw == "NRI.lib" ||
			raw == "kotek.render.bgfx.lib" || raw == "kotek.render.shared.bgfx.lib" ||
			raw == "kotek.render.nri.lib" || raw == "zircon.render.nri.lib" ||
			raw == "zircon.render.passes.bgfx.lib" ||
			raw == "zircon.render.passes.nri.lib")
			continue;
		if (m_projects[target].m_raw_links.size() >= m_projects[target].m_raw_links.capacity())
		{
			set_error("raw link capacity exceeded");
			return;
		}
		m_projects[target].m_raw_links.push_back(intern_text(raw));
	}
}

void zircon_vs2013_solution_generator::set_project_properties(const command_t& command) K2_NOEXCEPT
{
	if (command.m_arguments.size() < 2)
		return;
	const uint32_t target = find_project(expand(command.m_arguments[0]));
	if (target >= m_projects.size())
		return;
	for (uint32_t i = 1; i + 1 < command.m_arguments.size(); i += 2)
	{
		const text_t& key = command.m_arguments[i];
		const text_t& value = command.m_arguments[i + 1];
		if (key == "OUTPUT_NAME")
			m_projects[target].m_output_name = expand(value);
		else if (key == "SUFFIX")
			m_projects[target].m_suffix = expand(value);
	}
}

bool zircon_vs2013_solution_generator::evaluate_condition(const command_t& command) K2_NOEXCEPT
{
	if (command.m_invalid)
		return false;
	if (command.m_arguments.empty())
		return false;
	uint32_t index = 0;
	bool negate = false;
	if (command.m_arguments[index] == "NOT")
	{
		negate = true;
		++index;
	}
	if (index >= command.m_arguments.size())
		return false;
	const text_t& argument = command.m_arguments[index];
	bool result = false;
	if (argument == "WIN32")
		result = true;
	else if (argument == "UNIX" || argument == "ZIRCON_GRAPHICS_DEVELOPMENT")
		result = false;
	else if (argument == "ZIRCON_TESTS_HEAVY" || argument == "KOTEK_CPP_ASAN")
		result = false;
	else if (index + 2 < command.m_arguments.size() &&
		(command.m_arguments[index + 1] == "STREQUAL" ||
			command.m_arguments[index + 1] == "MATCHES"))
	{
		const text_t left = expand(argument);
		const text_t right = expand(command.m_arguments[index + 2]);
		result = (left == right);
	}
	else if (argument == "NOT")
		result = true;
	return negate ? !result : result;
}

bool zircon_vs2013_solution_generator::is_active(void) const K2_NOEXCEPT
{
	return m_function_depth == 0 &&
		(m_conditions.empty() || m_conditions.back().m_active);
}

void zircon_vs2013_solution_generator::update_condition(const command_t& command) K2_NOEXCEPT
{
	if (command.m_name == "function")
	{
		++m_function_depth;
		return;
	}
	if (command.m_name == "endfunction")
	{
		if (m_function_depth)
			--m_function_depth;
		return;
	}
	if (m_function_depth)
		return;

	if (command.m_name == "if")
	{
		if (m_conditions.size() >= m_conditions.capacity())
		{
			set_error("condition nesting capacity exceeded");
			return;
		}
		condition_t condition;
		condition.m_parent_active = is_active();
		const bool result = evaluate_condition(command);
		condition.m_taken = condition.m_parent_active && result;
		condition.m_active = condition.m_taken;
		m_conditions.push_back(condition);
	}
	else if (command.m_name == "elseif" && !m_conditions.empty())
	{
		condition_t& condition = m_conditions.back();
		if (condition.m_taken)
			condition.m_active = false;
		else
		{
			const bool result = evaluate_condition(command);
			condition.m_active = condition.m_parent_active && result;
			condition.m_taken = condition.m_taken || condition.m_active;
		}
	}
	else if (command.m_name == "else" && !m_conditions.empty())
	{
		condition_t& condition = m_conditions.back();
		condition.m_active = condition.m_parent_active && !condition.m_taken;
		condition.m_taken = true;
	}
	else if (command.m_name == "endif" && !m_conditions.empty())
		m_conditions.pop_back();
}

void zircon_vs2013_solution_generator::execute_command(const command_t& command) K2_NOEXCEPT
{
	if (command.m_name == "if" || command.m_name == "elseif" || command.m_name == "else" ||
		command.m_name == "endif" || command.m_name == "function" || command.m_name == "endfunction")
	{
		update_condition(command);
		return;
	}
	if (!is_active())
		return;
	if (command.m_name == "return")
	{
		m_return_requested = true;
		return;
	}
	if (command.m_name == "project")
	{
		if (!command.m_arguments.empty())
			m_project_name = expand(command.m_arguments[0]);
		return;
	}
	if (command.m_name == "set")
	{
		assign_variable(command);
		return;
	}
	if (command.m_name == "add_subdirectory" ||
		command.m_name == "kotek_add_defines_subdirectory")
	{
		if (!command.m_arguments.empty())
		{
			path_t argument = command.m_arguments[0].c_str();
			argument = expand_path(argument);
			const path_t child = normalize(append_path(m_current_directory, argument));
			if (child != m_current_directory)
				scan_directory(child);
		}
		return;
	}
	if (command.m_name == "kotek_add_library" || command.m_name == "add_library")
	{
		if (command.m_arguments.empty())
			return;
		project_type_t type = project_type_t::kStaticLibrary;
		for (const text_t& argument : command.m_arguments)
		{
			if (argument == "SHARED" || argument == "MODULE")
				type = project_type_t::kSharedLibrary;
			else if (argument == "INTERFACE")
				return;
		}
		value_list_t sources;
		append_sources(command, 1, sources);
		const text_t project_name = expand(command.m_arguments[0]);
		add_project(project_name, type, sources);
		const uint32_t project_index = find_project(project_name);
		if (command.m_name == "kotek_add_library" && project_index < m_projects.size())
		{
			for (uint32_t i = 1; i + 1 < command.m_arguments.size(); ++i)
			{
				if (command.m_arguments[i] == "INIT")
					m_projects[project_index].m_init_symbol = expand(command.m_arguments[i + 1]);
				else if (command.m_arguments[i] == "SHUTDOWN")
					m_projects[project_index].m_shutdown_symbol = expand(command.m_arguments[i + 1]);
			}
		}
		return;
	}
	if (command.m_name == "add_executable")
	{
		if (command.m_arguments.empty())
			return;
		value_list_t sources;
		append_sources(command, 1, sources);
		add_project(expand(command.m_arguments[0]), project_type_t::kExecutable, sources);
		return;
	}
	if (command.m_name == "target_sources")
	{
		const uint32_t target = find_project(command.m_arguments.empty() ? text_t() : expand(command.m_arguments[0]));
		if (target < m_projects.size())
		{
			value_list_t sources;
			append_sources(command, 1, sources);
			add_project(m_projects[target].m_name, m_projects[target].m_type, sources);
		}
		return;
	}
	if (command.m_name == "target_link_libraries" || command.m_name == "kotek_target_link_libraries" ||
		command.m_name == "add_dependencies")
	{
		add_dependencies(command);
		return;
	}
	if (command.m_name == "set_target_properties")
		set_project_properties(command);
}

void zircon_vs2013_solution_generator::enter_scope(const path_t& directory) K2_NOEXCEPT
{
	if (m_scopes.size() >= m_scopes.capacity())
	{
		set_error("directory nesting capacity exceeded");
		return;
	}
	scope_t scope;
	scope.m_project_name = m_project_name;
	scope.m_source_directory = m_current_directory;
	scope.m_history_begin = static_cast<uint32_t>(m_history.size());
	scope.m_condition_begin = static_cast<uint32_t>(m_conditions.size());
	m_scopes.push_back(scope);
	m_current_directory = directory;
	++m_directory_count;
}

void zircon_vs2013_solution_generator::leave_scope(void) K2_NOEXCEPT
{
	if (m_scopes.empty())
		return;
	const scope_t scope = m_scopes.back();
	m_scopes.pop_back();
	while (m_history.size() > scope.m_history_begin)
	{
		const history_t& history = m_history.back();
		if (history.m_variable_index < m_variables.size())
			m_variables[history.m_variable_index].m_values = history.m_previous_values;
		m_history.pop_back();
	}
	while (m_conditions.size() > scope.m_condition_begin)
		m_conditions.pop_back();
	m_project_name = scope.m_project_name;
	m_current_directory = scope.m_source_directory;
	m_return_requested = false;
}

bool zircon_vs2013_solution_generator::scan_file(const path_t& cmake_path) K2_NOEXCEPT
{
	FILE* p_file = fopen(cmake_path.c_str(), "rb");
	if (!p_file)
		return set_error("cannot open CMakeLists.txt");
	for (;;)
	{
		command_t command;
		if (!next_command(p_file, command))
			break;
		execute_command(command);
		if (m_return_requested || m_failed)
			break;
	}
	fclose(p_file);
	return !m_failed;
}

bool zircon_vs2013_solution_generator::scan_directory(const path_t& directory) K2_NOEXCEPT
{
	enter_scope(directory);
	if (m_failed)
		return false;
	const path_t cmake_path = append_path(directory, "CMakeLists.txt");
	const bool result = scan_file(cmake_path);
	leave_scope();
	return result;
}

bool zircon_vs2013_solution_generator::next_command(FILE* p_file, command_t& out_command) K2_NOEXCEPT
{
	auto append_character = [this, &out_command](text_t& text, char symbol) -> bool
	{
		if (text.size() >= text.capacity())
		{
			if (out_command.m_name == "if" || out_command.m_name == "elseif")
			{
				if (!out_command.m_invalid)
					++m_condition_warnings;
				out_command.m_invalid = true;
				return true;
			}
			set_error("command text capacity exceeded");
			fprintf(stderr, "while parsing '%s' in '%s'\n",
				out_command.m_name.c_str(), m_current_directory.c_str());
			return false;
		}
		text.push_back(symbol);
		return true;
	};

	out_command.m_name.clear();
	out_command.m_arguments.clear();
	out_command.m_invalid = false;
	int c = 0;
	for (;;)
	{
		c = fgetc(p_file);
		if (c == EOF)
			return false;
		if (c == '#')
		{
			while (c != EOF && c != '\n')
				c = fgetc(p_file);
			continue;
		}
		if (!isspace(static_cast<unsigned char>(c)))
			break;
	}

	while (c != EOF && c != '(' && !isspace(static_cast<unsigned char>(c)))
	{
		if (!append_character(out_command.m_name, static_cast<char>(c)))
			return false;
		c = fgetc(p_file);
	}
	while (c != EOF && isspace(static_cast<unsigned char>(c)))
		c = fgetc(p_file);
	if (c != '(')
		return false;

	bool discard_arguments = !command_needs_arguments(out_command.m_name);
	const bool condition_command = out_command.m_name == "if" ||
		out_command.m_name == "elseif" || out_command.m_name == "else" ||
		out_command.m_name == "endif" || out_command.m_name == "function" ||
		out_command.m_name == "endfunction";
	if (!is_active() && !condition_command)
		discard_arguments = true;
	for (;;)
	{
		c = fgetc(p_file);
		for (;;)
		{
			if (c == '#')
			{
				while (c != EOF && c != '\n')
					c = fgetc(p_file);
				continue;
			}
			if (c == EOF || !isspace(static_cast<unsigned char>(c)))
				break;
			c = fgetc(p_file);
		}
		if (c == EOF)
			return false;
		if (c == ')')
			return !out_command.m_name.empty();

		text_t argument;
		if (c == '"')
		{
			c = fgetc(p_file);
			while (c != EOF && c != '"')
			{
				if (c == '\\')
				{
					const int escaped = fgetc(p_file);
					if (escaped == EOF)
						return false;
					if (escaped != '\n' && escaped != '\r' &&
						!discard_arguments && !append_character(argument, static_cast<char>(escaped)))
						return false;
				}
				else if (!discard_arguments && !append_character(argument, static_cast<char>(c)))
					return false;
				c = fgetc(p_file);
			}
			if (c != '"')
				return false;
		}
		else
		{
			int depth = 0;
			while (c != EOF)
			{
				if (c == '(')
				{
					++depth;
					if (!discard_arguments && !append_character(argument, static_cast<char>(c)))
						return false;
				}
				else if (c == ')' && depth > 0)
				{
					--depth;
					if (!discard_arguments && !append_character(argument, static_cast<char>(c)))
						return false;
				}
				else if ((c == ')' && depth == 0) ||
					(isspace(static_cast<unsigned char>(c)) && depth == 0))
					break;
				else if (!discard_arguments && !append_character(argument, static_cast<char>(c)))
					return false;
				c = fgetc(p_file);
			}
		}
		if (!discard_arguments)
		{
			if (out_command.m_arguments.size() >= out_command.m_arguments.capacity())
			{
				set_error("command argument capacity exceeded");
				return false;
			}
			out_command.m_arguments.push_back(argument);
			if (out_command.m_name == "set" &&
				(argument == "CACHE" || argument == "PARENT_SCOPE"))
				discard_arguments = true;
		}
		if (c == ')')
			return !out_command.m_name.empty();
	}
}

zircon_vs2013_solution_generator::text_t
zircon_vs2013_solution_generator::make_guid(const project_t& project) const K2_NOEXCEPT
{
	char buffer[40];
	const uint64_t hash = fnv1a64(project.m_name, project.m_source_directory);
	const uint32_t first = static_cast<uint32_t>(hash >> 32);
	const uint32_t second = static_cast<uint32_t>(hash & 0xffffffffu);
	snprintf(buffer, sizeof(buffer), "{%08X-%04X-%04X-%04X-%012llX}", first,
		(second >> 16) & 0xffffu, second & 0xffffu,
		(second >> 8) & 0xffffu,
		static_cast<unsigned long long>(hash & 0xffffffffffffULL));
	return text_t(buffer);
}

zircon_vs2013_solution_generator::configuration_t
zircon_vs2013_solution_generator::get_configuration(project_mode_t mode,
	bool debug, const project_t& project, bool windows_xp) const K2_NOEXCEPT
{
	configuration_t result{};
	result.m_name = debug ? "Debug" : "Release";
	result.m_debug = debug;
	result.m_windows_xp = windows_xp;
	const char* p_output_preset = "FullStatic";
	switch (mode)
	{
	case project_mode_t::kCustom:
		result.m_name += "-Custom";
		p_output_preset = "Custom";
		break;
	case project_mode_t::kGameStatic:
		result.m_name += "-GameStatic";
		result.m_development_shared = true;
		p_output_preset = "GameKtk";
		break;
	case project_mode_t::kFullDLL:
		result.m_name += "-FullDLL";
		result.m_dynamic = true;
		result.m_development_shared = true;
		result.m_linkage_shared = true;
		p_output_preset = "FullDLL";
		break;
	case project_mode_t::kFullDLLGameKtk:
		result.m_name += "-FullDLLGameKtk";
		result.m_dynamic = true;
		result.m_development_shared = true;
		result.m_linkage_shared = true;
		result.m_game_output = true;
		p_output_preset = "FullDLL";
		break;
	case project_mode_t::kKotekStaticZirconDLLStatic:
		result.m_name += "-KSZDStatic";
		result.m_development_shared = true;
		p_output_preset = "KotekStatic-ZirconDLL";
		break;
	case project_mode_t::kZirconDLL:
		result.m_name += "-ZirconDLL";
		result.m_dynamic = true;
		result.m_development_shared = true;
		result.m_linkage_shared = true;
		p_output_preset = "KotekStatic-ZirconDLL";
		break;
	case project_mode_t::kZirconGameKtk:
		result.m_name += "-ZirconGameKtk";
		result.m_dynamic = true;
		result.m_development_shared = true;
		result.m_linkage_shared = true;
		result.m_game_output = true;
		p_output_preset = "KotekStatic-ZirconDLL";
		break;
	case project_mode_t::kKotekDLL:
		result.m_name += "-KotekDLL";
		result.m_dynamic = true;
		result.m_linkage_shared = true;
		p_output_preset = "KotekDLL-ZirconStatic";
		break;
	case project_mode_t::kZirconStatic:
		result.m_name += "-ZirconStatic";
		result.m_linkage_shared = true;
		p_output_preset = "KotekDLL-ZirconStatic";
		break;
	case project_mode_t::kZirconGameStatic:
		result.m_name += "-ZirconGameStatic";
		result.m_linkage_shared = true;
		p_output_preset = "KotekDLL-ZirconStatic";
		break;
	case project_mode_t::kGameKtk:
		result.m_name += "-GameKtk";
		result.m_dynamic = true;
		result.m_development_shared = true;
		result.m_game_output = true;
		p_output_preset = "GameKtk";
		break;
	case project_mode_t::kStatic:
		break;
	}
	result.m_output_configuration = debug ? "Debug-" : "Release-";
	result.m_output_configuration += p_output_preset;
	result.m_dynamic = result.m_dynamic ||
		project.m_type == project_type_t::kSharedLibrary;
	if (windows_xp)
	{
		result.m_name += " (v141_xp)";
		result.m_output_configuration += " (v141_xp)";
	}
	return result;
}

bool zircon_vs2013_solution_generator::has_configuration(
	const project_t& project, project_mode_t mode) const K2_NOEXCEPT
{
	const bool is_kotek = project.m_name == "kotek" ||
		strncmp(project.m_name.c_str(), "kotek.", 6) == 0;
	const bool is_zircon = !m_standalone_kotek &&
		strncmp(project.m_name.c_str(), "zircon", 6) == 0;
	const bool is_game = project.m_name == "zircon";
	switch (mode)
	{
	case project_mode_t::kStatic:
	case project_mode_t::kCustom:
		return true;
	case project_mode_t::kGameStatic:
		return !m_standalone_kotek && !is_game;
	case project_mode_t::kFullDLL:
		return !is_game;
	case project_mode_t::kFullDLLGameKtk:
	case project_mode_t::kZirconGameKtk:
	case project_mode_t::kZirconGameStatic:
	case project_mode_t::kGameKtk:
		return is_game;
	case project_mode_t::kZirconDLL:
	case project_mode_t::kZirconStatic:
		return is_zircon && !is_game;
	case project_mode_t::kKotekStaticZirconDLLStatic:
	case project_mode_t::kKotekDLL:
		return !m_standalone_kotek && is_kotek;
	}
	return false;
}

zircon_vs2013_solution_generator::project_mode_t
zircon_vs2013_solution_generator::get_project_mode(preset_t preset,
	const project_t& project) const K2_NOEXCEPT
{
	const bool is_kotek = project.m_name == "kotek" ||
		strncmp(project.m_name.c_str(), "kotek.", 6) == 0;
	const bool is_zircon = !m_standalone_kotek &&
		strncmp(project.m_name.c_str(), "zircon", 6) == 0;
	const bool is_game = project.m_name == "zircon";
	switch (preset)
	{
	case preset_t::kGameKtk:
		return is_game ? project_mode_t::kGameKtk : project_mode_t::kGameStatic;
	case preset_t::kFullDLL:
		return is_game ? project_mode_t::kFullDLLGameKtk : project_mode_t::kFullDLL;
	case preset_t::kKotekStaticZirconDLL:
		if (is_game)
			return project_mode_t::kZirconGameKtk;
		return is_zircon ? project_mode_t::kZirconDLL :
			project_mode_t::kKotekStaticZirconDLLStatic;
	case preset_t::kKotekDLLZirconStatic:
		if (is_kotek)
			return project_mode_t::kKotekDLL;
		if (is_game)
			return project_mode_t::kZirconGameStatic;
		return is_zircon ? project_mode_t::kZirconStatic : project_mode_t::kStatic;
	case preset_t::kFullStatic:
		return project_mode_t::kStatic;
	case preset_t::kCustom:
		return project_mode_t::kCustom;
	}
	return project_mode_t::kStatic;
}

const char* zircon_vs2013_solution_generator::get_preset_name(preset_t preset) const K2_NOEXCEPT
{
	switch (preset)
	{
	case preset_t::kFullStatic:
		return "FullStatic";
	case preset_t::kGameKtk:
		return "GameKtk";
	case preset_t::kFullDLL:
		return "FullDLL";
	case preset_t::kKotekStaticZirconDLL:
		return "KotekStatic-ZirconDLL";
	case preset_t::kKotekDLLZirconStatic:
		return "KotekDLL-ZirconStatic";
	case preset_t::kCustom:
		return "Custom";
	}
	return "FullStatic";
}

bool zircon_vs2013_solution_generator::write_project(const project_t& project,
	bool report_error) K2_NOEXCEPT
{
	path_t project_filename = project.m_name;
	project_filename += ".vcxproj";
	const path_t project_path = append_path(
		append_path(m_output_directory, "projects"), project_filename);
	path_t staged_path = project_path;
	staged_path += ".tmp";
	FILE* p_file = fopen(staged_path.c_str(), "wb");
	if (!p_file)
	{
		if (report_error)
			set_error("cannot create a .vcxproj");
		return false;
	}
	const char* p_tools_version = m_toolset == "v120" ? "12.0" :
		m_toolset == "v141" ? "15.0" : "16.0";
	const char* p_language_defines = m_toolset == "v120" ?
		"KOTEK_USE_CPP_STANDARD=11;KOTEK_USE_LEGACY_COMPILER=1;KOTEK_USE_LEGACY_TEST_HARNESS=1;_ALLOW_KEYWORD_MACROS;constexpr=inline;noexcept=;alignof=__alignof;ETL_NO_STL;ETL_NO_LARGE_CHAR_SUPPORT;ETL_TUPLE_INCLUDED;ETL_CPP11_SUPPORTED=0;ETL_CPP14_SUPPORTED=0;ETL_CPP17_SUPPORTED=0;ETL_CPP20_SUPPORTED=0;ETL_CPP23_SUPPORTED=0;" :
		m_toolset == "v141" ?
		"KOTEK_USE_CPP_STANDARD=17;KOTEK_USE_LEGACY_TEST_HARNESS=1;ETL_RANGES_INCLUDED;ETL_CPP17_SUPPORTED=0;ETL_CPP20_SUPPORTED=0;ETL_CPP23_SUPPORTED=0;" :
		"KOTEK_USE_CPP_STANDARD=17;KOTEK_USE_LEGACY_TEST_HARNESS=1;ETL_CPP20_SUPPORTED=0;ETL_CPP23_SUPPORTED=0;";
	const char* p_compile_options = m_toolset == "v120" ? "/FS" : "/std:c++17 /FS";
	const project_mode_t modes[] = {
		project_mode_t::kStatic,
		project_mode_t::kCustom,
		project_mode_t::kGameStatic,
		project_mode_t::kFullDLL,
		project_mode_t::kFullDLLGameKtk,
		project_mode_t::kKotekStaticZirconDLLStatic,
		project_mode_t::kZirconDLL,
		project_mode_t::kZirconGameKtk,
		project_mode_t::kKotekDLL,
		project_mode_t::kZirconStatic,
		project_mode_t::kZirconGameStatic,
		project_mode_t::kGameKtk
	};
	const bool debug_values[] = {true, false};
	const bool windows_xp_values[] = {false, true};
	write_format(p_file,
		"<?xml version=\"1.0\" encoding=\"utf-8\"?>\n"
		"<Project DefaultTargets=\"Build\" ToolsVersion=\"%s\" "
		"xmlns=\"http://schemas.microsoft.com/developer/msbuild/2003\">\n"
		"  <ItemGroup Label=\"ProjectConfigurations\">\n", p_tools_version);
	for (project_mode_t mode : modes)
	{
		if (!has_configuration(project, mode))
			continue;
		for (bool debug : debug_values)
		{
			for (bool windows_xp : windows_xp_values)
			{
				if (m_toolset == "v120" && windows_xp)
					continue;
				const configuration_t configuration =
					get_configuration(mode, debug, project, windows_xp);
				write_format(p_file,
					"    <ProjectConfiguration Include=\"%s|x64\">\n"
					"      <Configuration>%s</Configuration>\n"
					"      <Platform>x64</Platform>\n"
					"    </ProjectConfiguration>\n",
					configuration.m_name.c_str(), configuration.m_name.c_str());
			}
		}
	}
	write_format(p_file,
		"  </ItemGroup>\n"
		"  <PropertyGroup Label=\"Globals\">\n"
		"    <ProjectGuid>%s</ProjectGuid>\n"
		"    <RootNamespace>%s</RootNamespace>\n"
		"    <Keyword>Win32Proj</Keyword>\n"
		"    <VcpkgEnabled>false</VcpkgEnabled>\n"
		"%s"
		"  </PropertyGroup>\n"
		"  <Import Project=\"$(VCTargetsPath)\\Microsoft.Cpp.Default.props\" />\n",
		project.m_guid.c_str(), project.m_name.c_str(),
		m_toolset == "v120" ? "" :
			"    <WindowsTargetPlatformVersion>10.0.19041.0</WindowsTargetPlatformVersion>\n");
	for (project_mode_t mode : modes)
	{
		if (!has_configuration(project, mode))
			continue;
		for (bool debug : debug_values)
		{
			for (bool windows_xp : windows_xp_values)
			{
				if (m_toolset == "v120" && windows_xp)
					continue;
				const configuration_t configuration =
					get_configuration(mode, debug, project, windows_xp);
				const char* p_configuration_type = project.m_type == project_type_t::kExecutable ?
					"Application" : configuration.m_dynamic ? "DynamicLibrary" : "StaticLibrary";
				const char* p_target_name = configuration.m_game_output ? "game" :
					project.m_name == "zircon" ? "zircon" : project.m_output_name.c_str();
				const char* p_target_extension = configuration.m_game_output ? ".ktk" :
					project.m_name == "zircon" || project.m_suffix.empty() ?
						(project.m_type == project_type_t::kExecutable ? ".exe" :
							configuration.m_dynamic ? ".dll" : ".lib") : project.m_suffix.c_str();
				write_format(p_file,
					"  <PropertyGroup Condition=\"'$(Configuration)|$(Platform)'=='%s|x64'\" Label=\"Configuration\">\n"
					"    <ConfigurationType>%s</ConfigurationType>\n"
					"    <PlatformToolset>%s</PlatformToolset>\n"
					"    <CharacterSet>Unicode</CharacterSet>\n"
					"    <UseDebugLibraries>%s</UseDebugLibraries>\n"
					"    <TargetName>%s</TargetName>\n"
					"    <TargetExt>%s</TargetExt>\n"
					"  </PropertyGroup>\n", configuration.m_name.c_str(), p_configuration_type,
					configuration.m_windows_xp ? "v141_xp" : m_toolset.c_str(),
					configuration.m_debug ? "true" : "false", p_target_name, p_target_extension);
			}
		}
	}
	const path_t project_prefix = relative_directory(
		append_path(m_output_directory, "projects"), m_source_root);
	path_t framework_prefix = project_prefix;
	if (!m_standalone_kotek)
		framework_prefix += "kotek/";
	path_t dependency_triplet = "x64-windows-";
	dependency_triplet += m_toolset;
	const path_t xp_dependency_triplet = "x64-windows-v141";
	const bool is_generator = project.m_name == "kotek.tools.solution_generator";
	const bool is_kotek = project.m_name == "kotek" ||
		strncmp(project.m_name.c_str(), "kotek.", 6) == 0;
	const bool is_zircon = strncmp(project.m_name.c_str(), "zircon", 6) == 0;
	path_t forced_includes;
	if ((is_kotek && !is_generator) || is_zircon)
		forced_includes = "kotek.pch/pch.h;";
	if (is_zircon)
	{
		forced_includes += "$(MSBuildProjectDirectory)/";
		forced_includes += project_prefix;
		forced_includes += "src/core/include/zircon_config_guard.h;";
	}
	write_format(p_file,
		"  <Import Project=\"$(VCTargetsPath)\\Microsoft.Cpp.props\" />\n"
		"  <ImportGroup Label=\"ExtensionSettings\" />\n"
		"  <ImportGroup Label=\"PropertySheets\">\n"
		"    <Import Project=\"$(UserRootDir)\\Microsoft.Cpp.$(Platform).user.props\" />\n"
		"  </ImportGroup>\n"
		"  <PropertyGroup Label=\"UserMacros\" />\n"
		"  <PropertyGroup>\n"
		"    <LocalDebuggerWorkingDirectory>$(MSBuildProjectDirectory)/%s</LocalDebuggerWorkingDirectory>\n"
		"    <IncludePath>$(MSBuildProjectDirectory)/../generated;$(MSBuildProjectDirectory)/%ssrc;$(MSBuildProjectDirectory)/%ssrc/kotek.core.testing/include;$(MSBuildProjectDirectory)/%svcpkg\\installed\\%s\\include;$(MSBuildProjectDirectory)/%svcpkg\\installed\\x64-windows-static\\include;$(IncludePath)</IncludePath>\n"
		"  </PropertyGroup>\n",
		project_prefix.c_str(), framework_prefix.c_str(), framework_prefix.c_str(),
		framework_prefix.c_str(), dependency_triplet.c_str(), framework_prefix.c_str());
	for (project_mode_t mode : modes)
	{
		if (!has_configuration(project, mode))
			continue;
		for (bool debug : debug_values)
		{
			for (bool windows_xp : windows_xp_values)
			{
				if (m_toolset == "v120" && windows_xp)
					continue;
				const configuration_t configuration =
					get_configuration(mode, debug, project, windows_xp);
				const char* p_target_extension = configuration.m_game_output ? ".ktk" :
					project.m_name == "zircon" || project.m_suffix.empty() ?
						(project.m_type == project_type_t::kExecutable ? ".exe" :
							configuration.m_dynamic ? ".dll" : ".lib") : project.m_suffix.c_str();
				write_format(p_file,
					"  <PropertyGroup Condition=\"'$(Configuration)|$(Platform)'=='%s|x64'\">\n"
					"    <OutDir>$(MSBuildProjectDirectory)/%s%s\\%s\\</OutDir>\n"
					"    <IntDir>$(MSBuildProjectDirectory)/%s%s\\obj\\$(ProjectName)\\%s\\</IntDir>\n"
					"    <TargetExt>%s</TargetExt>\n"
					"%s"
					"  </PropertyGroup>\n", configuration.m_name.c_str(),
					project_prefix.c_str(), m_vs_folder.c_str(),
					configuration.m_output_configuration.c_str(), project_prefix.c_str(),
					m_vs_folder.c_str(), configuration.m_name.c_str(), p_target_extension,
					configuration.m_windows_xp ?
						"    <IncludePath>$(VC_IncludePath);$(WindowsSdkDir_81)Include\\um;$(WindowsSdkDir_81)Include\\shared;$(WindowsSdk_71A_IncludePath);$(IncludePath)</IncludePath>\n"
						"    <LibraryPath>$(OutDir);$(VC_LibraryPath_x64);$(WindowsSdk_71A_LibraryPath_x64);$(WindowsSdkDir_81)Lib\\winv6.3\\um\\x64;$(LibraryPath)</LibraryPath>\n" :
						"    <LibraryPath>$(OutDir);$(LibraryPath)</LibraryPath>\n");
			}
		}
	}
	for (project_mode_t mode : modes)
	{
		if (!has_configuration(project, mode))
			continue;
		for (bool debug : debug_values)
		{
			for (bool windows_xp : windows_xp_values)
			{
				if (m_toolset == "v120" && windows_xp)
					continue;
				const configuration_t configuration =
					get_configuration(mode, debug, project, windows_xp);
				write_format(p_file,
					"  <ItemDefinitionGroup Condition=\"'$(Configuration)|$(Platform)'=='%s|x64'\">\n"
					"    <ClCompile>\n"
					"      <AdditionalOptions>%%(AdditionalOptions) %s</AdditionalOptions>\n"
					"      <AdditionalIncludeDirectories>$(MSBuildProjectDirectory)/../generated;$(MSBuildProjectDirectory)/%ssrc;$(MSBuildProjectDirectory)/%ssrc/kotek.core.testing/include;$(MSBuildProjectDirectory)/%svcpkg\\installed\\%s\\include;%%(AdditionalIncludeDirectories)</AdditionalIncludeDirectories>\n"
					"      <PreprocessorDefinitions>%s%s%s%s%s%s%s%sWIN32;_WINDOWS;UNICODE;_UNICODE;NOMINMAX;KOTEK_STD_LIBRARY;KOTEK_STD_LIBRARY_STATIC_CONTAINERS;KOTEK_PLATFORM_WINDOWS;KOTEK_WINDOW_LIBRARY_GLFW;KOTEK_NAMESPACE_KOTEK;KOTEK_NAMESPACE_CORE;KOTEK_NAMESPACE_KTK;KOTEK_NAMESPACE_RENDER;KOTEK_NAMESPACE_UI;KOTEK_NAMESPACE_MATH;KOTEK_NAMESPACE_GAME;KOTEK_NAMESPACE_ENGINE;KOTEK_NAMESPACE_ECS;KOTEK_NAMESPACE_MT;KOTEK_NAMESPACE_ECS_FRONTEND;KOTEK_NAMESPACE_ECS_BACKEND;KOTEK_NAMESPACE_FILESYSTEM;KOTEK_NAMESPACE_RENDER_GL;KOTEK_NAMESPACE_RENDER_BGFX;KOTEK_NAMESPACE_RENDER_NRI;KOTEK_NAMESPACE_RENDER_VK;KOTEK_NAMESPACE_RENDER_DX;KOTEK_NAMESPACE_SOUND;KOTEK_RENDER_OPENGL;KOTEK_VIDEO_DECODER_DAV1D;KOTEK_LOG_LIBRARY_CUSTOM;KOTEK_JSON_LIBRARY_KOTEK_OWN;KOTEK_FILESYSTEM_FEATURE_VFM;KOTEK_FILESYSTEM_TYPE_NATIVE;KOTEK_FILESYSTEM_TYPE_ZLIB;KOTEK_FILESYSTEM_TYPE_PACK;KOTEK_SDK_IMGUI;IMGUI_DISABLE_DEMO_WINDOWS;KOTEK_RMLUI_LIBRARY;KOTEK_ECS_BACKEND_PICO;KOTEK_TESTS;KOTEK_TESTS_RUNTIME;KOTEK_MATH_LIBRARY_OWN;KOTEK_DEF_JSON_KEY_SHORT_LENGTH=4;ZIRCON_DEF_CSG_PRECISION=ZIRCON_CSG_PRECISION_F32;ETL_NO_PROFILE_HEADER;_CRT_SECURE_NO_WARNINGS;__STDC_LIMIT_MACROS;__STDC_FORMAT_MACROS;__STDC_CONSTANT_MACROS;%%(PreprocessorDefinitions)</PreprocessorDefinitions>\n"
					"      <ForcedIncludeFiles>%s%%(ForcedIncludeFiles)</ForcedIncludeFiles>\n"
					"      <RuntimeLibrary>%s</RuntimeLibrary>\n"
					"      <ExceptionHandling>false</ExceptionHandling>\n"
					"      <RuntimeTypeInfo>true</RuntimeTypeInfo>\n"
					"      <WarningLevel>Level3</WarningLevel>\n"
					"    </ClCompile>\n"
					"    <Link>\n"
					"%s"
					"      <LinkIncremental>false</LinkIncremental>\n"
					"      <AdditionalOptions>%%(AdditionalOptions) /INCREMENTAL:NO</AdditionalOptions>\n"
					"      <AdditionalLibraryDirectories>$(OutDir);$(MSBuildProjectDirectory)/%svcpkg\\installed\\%s\\%s;%%(AdditionalLibraryDirectories)</AdditionalLibraryDirectories>\n"
					"      <AdditionalDependencies>glfw3.lib;zstd.lib;%s;d3d11.lib;dxgi.lib;opengl32.lib;%%(AdditionalDependencies)</AdditionalDependencies>\n"
					"    </Link>\n"
					"  </ItemDefinitionGroup>\n", configuration.m_name.c_str(), p_compile_options,
					framework_prefix.c_str(), framework_prefix.c_str(), framework_prefix.c_str(),
					configuration.m_windows_xp ? xp_dependency_triplet.c_str() : dependency_triplet.c_str(),
					configuration.m_debug ? "KOTEK_DEBUG;KOTEK_MEMORY_LEAK_DETECTION;KOTEK_BUILD_TYPE;TBB_USE_DEBUG;" : "NDEBUG;KOTEK_USE_JSON_SHORT_KEYS;",
					m_assert_stderr ? "KOTEK_USE_ASSERT_STDERR_ROUTING;" : "",
					m_standalone_kotek ? "KOTEK_OFFLINE_STANDALONE;" : "",
					configuration.m_development_shared ? "KOTEK_OFFLINE_SHARED_GAME;" : "",
					configuration.m_linkage_shared ? "KOTEK_OFFLINE_LINKAGE_SHARED;" : "",
					configuration.m_game_output ? "zircon_game_EXPORTS;" : "",
					configuration.m_windows_xp ?
						"KOTEK_USE_WINDOWS_XP=1;_WIN32_WINNT=0x0501;WINVER=0x0501;" : "", p_language_defines,
					forced_includes.c_str(), configuration.m_debug ? "MultiThreadedDebug" : "MultiThreaded",
					project.m_type == project_type_t::kExecutable ?
						"      <SubSystem>Console</SubSystem>\n" : "      <SubSystem>Windows</SubSystem>\n",
					framework_prefix.c_str(),
					configuration.m_windows_xp ? xp_dependency_triplet.c_str() : dependency_triplet.c_str(),
					configuration.m_debug ? "debug\\lib" : "lib",
					configuration.m_debug ? "zsd.lib" : "zs.lib");
			}
		}
	}
	write_format(p_file, "  <ItemGroup>\n");
	for (uint32_t source_index : project.m_sources)
	{
		const text_t& argument = m_text_storage[source_index];
		const path_t path = source_path(argument, project.m_source_directory);
		const bool header = strstr(argument.c_str(), ".h") != nullptr ||
			strstr(argument.c_str(), ".hpp") != nullptr;
		write_format(p_file, "    <%s Include=\"%s%s\" />\n",
			header ? "ClInclude" : "ClCompile", project_prefix.c_str(), path.c_str());
	}
	write_format(p_file, "  </ItemGroup>\n");
	etl::string<1024> link_condition;
	if (project.m_type == project_type_t::kStaticLibrary)
	{
		link_condition = " Condition=\"";
		bool join = false;
		for (project_mode_t mode : modes)
		{
			if (!has_configuration(project, mode))
				continue;
			for (bool debug : debug_values)
			{
				for (bool windows_xp : windows_xp_values)
				{
					if (m_toolset == "v120" && windows_xp)
						continue;
					const configuration_t configuration =
						get_configuration(mode, debug, project, windows_xp);
					if (!configuration.m_dynamic)
						continue;
					if (join)
						link_condition += " Or ";
					link_condition += "'$(Configuration)'=='";
					link_condition += configuration.m_name;
					link_condition += "'";
					join = true;
				}
			}
		}
		link_condition += "\"";
	}
	if (!project.m_raw_links.empty())
	{
		write_format(p_file, "  <ItemGroup>\n");
		for (uint32_t link_index : project.m_raw_links)
			write_format(p_file, "    <Library Include=\"%s\"%s />\n",
				m_text_storage[link_index].c_str(), link_condition.c_str());
		write_format(p_file, "  </ItemGroup>\n");
	}
	if (!project.m_dependencies.empty())
	{
		write_format(p_file, "  <ItemGroup>\n");
		for (uint32_t dependency : project.m_dependencies)
		{
			const project_t& other = m_projects[dependency];
			write_format(p_file,
				"    <ProjectReference Include=\"%s.vcxproj\"%s>\n"
				"      <Project>%s</Project>\n",
				other.m_name.c_str(), link_condition.c_str(), other.m_guid.c_str());
			if (project.m_type == project_type_t::kExecutable &&
				strncmp(other.m_name.c_str(), "zircon", 6) == 0)
			{
				for (project_mode_t mode : modes)
				{
					if (!has_configuration(project, mode))
						continue;
					for (bool debug : debug_values)
					{
						for (bool windows_xp : windows_xp_values)
						{
							if (m_toolset == "v120" && windows_xp)
								continue;
							const configuration_t configuration =
								get_configuration(mode, debug, project, windows_xp);
							if (configuration.m_development_shared)
								write_format(p_file,
									"      <LinkLibraryDependencies Condition=\"'$(Configuration)'=='%s'\">false</LinkLibraryDependencies>\n",
									configuration.m_name.c_str());
						}
					}
				}
			}
			write_format(p_file, "    </ProjectReference>\n");
		}
		write_format(p_file, "  </ItemGroup>\n");
	}
	if (project.m_name == "zircon" && !project.m_closure_dependencies.empty())
	{
		write_format(p_file, "  <ItemGroup>\n");
		const char* p_game_closure_condition = m_toolset == "v120" ?
			"Condition=\"'$(Configuration)'=='Debug-GameKtk' Or '$(Configuration)'=='Release-GameKtk'\"" :
			"Condition=\"'$(Configuration)'=='Debug-GameKtk' Or '$(Configuration)'=='Release-GameKtk' Or '$(Configuration)'=='Debug-GameKtk (v141_xp)' Or '$(Configuration)'=='Release-GameKtk (v141_xp)'\"";
		for (uint32_t dependency : project.m_closure_dependencies)
		{
			bool duplicate = false;
			for (uint32_t direct : project.m_dependencies)
				duplicate = duplicate || direct == dependency;
			if (duplicate)
				continue;
			const project_t& other = m_projects[dependency];
			write_format(p_file,
				"    <ProjectReference Include=\"%s.vcxproj\" %s>\n"
				"      <Project>%s</Project>\n"
				"    </ProjectReference>\n",
				other.m_name.c_str(), p_game_closure_condition, other.m_guid.c_str());
		}
		write_format(p_file, "  </ItemGroup>\n");
	}
	write_format(p_file,
		"  <Import Project=\"$(VCTargetsPath)\\Microsoft.Cpp.targets\" />\n"
		"  <ImportGroup Label=\"ExtensionTargets\" />\n"
		"</Project>\n");
	fclose(p_file);
	if (!publish_output_file(staged_path, project_path))
	{
		if (report_error)
			set_error("cannot publish a .vcxproj");
		return false;
	}
	return true;
}

bool zircon_vs2013_solution_generator::write_projects(void) K2_NOEXCEPT
{
	for (project_t& project : m_projects)
	{
		for (uint32_t link_index : project.m_raw_links)
		{
			text_t dependency_name = m_text_storage[link_index];
			if (dependency_name.find(".lib") != text_t::npos)
				dependency_name = dependency_name.substr(0, dependency_name.size() - 4);
			const uint32_t dependency = find_project(dependency_name);
			if (dependency >= m_projects.size() || &project == &m_projects[dependency])
				continue;
			bool duplicate = false;
			for (uint32_t existing : project.m_dependencies)
			{
				if (existing == dependency)
				{
					duplicate = true;
					break;
				}
			}
			if (!duplicate)
			{
				if (project.m_dependencies.size() >= project.m_dependencies.capacity())
					return set_error("project dependency capacity exceeded");
				project.m_dependencies.push_back(dependency);
			}
		}
		if (project.m_type == project_type_t::kExecutable)
		{
			for (uint32_t dependency = 0; dependency < m_projects.size(); ++dependency)
			{
				if (&project == &m_projects[dependency] ||
					m_projects[dependency].m_type == project_type_t::kExecutable)
					continue;
				bool duplicate = false;
				for (uint32_t existing : project.m_dependencies)
					duplicate = duplicate || existing == dependency;
				if (!duplicate)
				{
					if (project.m_dependencies.size() >= project.m_dependencies.capacity())
						return set_error("project dependency capacity exceeded");
					project.m_dependencies.push_back(dependency);
				}
			}
		}
		if (project.m_name == "zircon")
		{
			for (uint32_t dependency = 0; dependency < m_projects.size(); ++dependency)
			{
				if (&project == &m_projects[dependency] ||
					m_projects[dependency].m_type != project_type_t::kStaticLibrary)
					continue;
				bool duplicate = false;
				for (uint32_t existing : project.m_closure_dependencies)
					duplicate = duplicate || existing == dependency;
				if (!duplicate)
				{
					if (project.m_closure_dependencies.size() >=
						project.m_closure_dependencies.capacity())
						return set_error("game closure dependency capacity exceeded");
					project.m_closure_dependencies.push_back(dependency);
				}
			}
		}
		project.m_guid = make_guid(project);
	}

#if defined(K2_USE_CPP20_TASKS)
	if (m_projects.empty())
		return true;
	etl::vector<uint8_t, 256> results;
	for (size_t i = 0; i < m_projects.size(); ++i)
		results.push_back(0);
	const uint32_t worker_count = m_projects.size() < 4 ?
		static_cast<uint32_t>(m_projects.size()) : 4;
	{
		etl::vector<std::jthread, 4> workers;
		for (uint32_t worker = 0; worker < worker_count; ++worker)
		{
			workers.push_back(std::jthread(
				[this, worker, worker_count, &results]()
				{
					for (size_t i = worker; i < m_projects.size(); i += worker_count)
						results[i] = write_project(m_projects[i], false) ? 1 : 0;
				}));
		}
	}
	for (uint8_t result : results)
	{
		if (!result)
			return set_error("cannot create a .vcxproj");
	}
#else
	for (project_t& project : m_projects)
	{
		if (!write_project(project))
			return false;
	}
#endif
	return true;
}

bool zircon_vs2013_solution_generator::write_solution(void) K2_NOEXCEPT
{
	const path_t solution_path = append_path(m_output_directory, m_solution_name.c_str());
	path_t staged_path = solution_path;
	staged_path += ".tmp";
	FILE* p_file = fopen(staged_path.c_str(), "wb");
	if (!p_file)
		return set_error("cannot create the .sln");
	const char* p_version_header = m_toolset == "v120" ? "# Visual Studio 2013\n" :
		m_toolset == "v141" ? "# Visual Studio 15\n" : "# Visual Studio Version 16\n";
	write_format(p_file,
		"Microsoft Visual Studio Solution File, Format Version 12.00\n%s",
		p_version_header);

	bool has_kotek = false;
	bool has_zircon = false;
	for (const project_t& project : m_projects)
	{
		const bool is_kotek = project.m_name == "kotek" ||
			strncmp(project.m_name.c_str(), "kotek.", 6) == 0;
		has_kotek = has_kotek || is_kotek;
		has_zircon = has_zircon || !is_kotek;
	}
	project_t kotek_folder;
	kotek_folder.m_name = "kotek.solution_folder";
	kotek_folder.m_source_directory = append_path(m_output_directory, "kotek");
	const text_t kotek_folder_guid = make_guid(kotek_folder);
	project_t zircon_folder;
	zircon_folder.m_name = "zircon.solution_folder";
	zircon_folder.m_source_directory = append_path(m_output_directory, "zircon");
	const text_t zircon_folder_guid = make_guid(zircon_folder);

	// With no .suo Visual Studio selects the first real project as startup.
	const uint32_t startup = find_project("kotek");
	if (startup < m_projects.size())
	{
		const project_t& project = m_projects[startup];
		write_format(p_file,
			"Project(\"{8BC9CEB8-8B4A-11D0-8D11-00A0C91BC942}\") = \"%s\", \"projects\\%s.vcxproj\", \"%s\"\n"
			"EndProject\n", project.m_name.c_str(), project.m_name.c_str(), project.m_guid.c_str());
	}
	for (uint32_t i = 0; i < m_projects.size(); ++i)
	{
		if (i == startup)
			continue;
		const project_t& project = m_projects[i];
		write_format(p_file,
			"Project(\"{8BC9CEB8-8B4A-11D0-8D11-00A0C91BC942}\") = \"%s\", \"projects\\%s.vcxproj\", \"%s\"\n"
			"EndProject\n", project.m_name.c_str(), project.m_name.c_str(), project.m_guid.c_str());
	}
	if (has_kotek)
		write_format(p_file,
			"Project(\"{2150E333-8FDC-42A3-9474-1A3956D46DE8}\") = \"kotek\", \"kotek\", \"%s\"\nEndProject\n",
			kotek_folder_guid.c_str());
	if (has_kotek && has_zircon && !m_standalone_kotek)
		write_format(p_file,
			"Project(\"{2150E333-8FDC-42A3-9474-1A3956D46DE8}\") = \"zircon\", \"zircon\", \"%s\"\nEndProject\n",
			zircon_folder_guid.c_str());

	const preset_t zircon_presets[] = {
		preset_t::kFullStatic,
		preset_t::kGameKtk,
		preset_t::kFullDLL,
		preset_t::kKotekStaticZirconDLL,
		preset_t::kKotekDLLZirconStatic,
		preset_t::kCustom
	};
	const preset_t standalone_presets[] = {
		preset_t::kFullStatic,
		preset_t::kFullDLL,
		preset_t::kCustom
	};
	const preset_t* p_presets = m_standalone_kotek ? standalone_presets : zircon_presets;
	const uint32_t preset_count = m_standalone_kotek ? 3u : 6u;
	const bool debug_values[] = {true, false};
	const bool windows_xp_values[] = {false, true};
	write_format(p_file,
		"Global\n"
		"  GlobalSection(SolutionConfigurationPlatforms) = preSolution\n");
	for (uint32_t preset_index = 0; preset_index < preset_count; ++preset_index)
	{
		for (bool debug : debug_values)
		{
			for (bool windows_xp : windows_xp_values)
			{
				if (m_toolset == "v120" && windows_xp)
					continue;
				text_t configuration_name = debug ? "Debug-" : "Release-";
				configuration_name += get_preset_name(p_presets[preset_index]);
				if (windows_xp)
					configuration_name += " (v141_xp)";
				write_format(p_file, "    %s|x64 = %s|x64\n",
					configuration_name.c_str(), configuration_name.c_str());
			}
		}
	}
	write_format(p_file,
		"  EndGlobalSection\n"
		"  GlobalSection(ProjectConfigurationPlatforms) = postSolution\n");
	for (uint32_t preset_index = 0; preset_index < preset_count; ++preset_index)
	{
		for (bool debug : debug_values)
		{
			for (bool windows_xp : windows_xp_values)
			{
				if (m_toolset == "v120" && windows_xp)
					continue;
				text_t solution_configuration = debug ? "Debug-" : "Release-";
				solution_configuration += get_preset_name(p_presets[preset_index]);
				if (windows_xp)
					solution_configuration += " (v141_xp)";
				for (const project_t& project : m_projects)
				{
					const project_mode_t mode = get_project_mode(p_presets[preset_index], project);
					const configuration_t project_configuration =
						get_configuration(mode, debug, project, windows_xp);
					write_format(p_file,
						"    %s.%s|x64.ActiveCfg = %s|x64\n"
						"    %s.%s|x64.Build.0 = %s|x64\n",
						project.m_guid.c_str(), solution_configuration.c_str(),
						project_configuration.m_name.c_str(), project.m_guid.c_str(),
						solution_configuration.c_str(), project_configuration.m_name.c_str());
				}
			}
		}
	}
	write_format(p_file, "  EndGlobalSection\n");
	if (has_kotek)
	{
		write_format(p_file, "  GlobalSection(NestedProjects) = preSolution\n");
		for (const project_t& project : m_projects)
		{
			const bool is_kotek = project.m_name == "kotek" ||
				strncmp(project.m_name.c_str(), "kotek.", 6) == 0;
			if (!is_kotek && m_standalone_kotek)
				continue;
			write_format(p_file, "    %s = %s\n", project.m_guid.c_str(),
				is_kotek ? kotek_folder_guid.c_str() : zircon_folder_guid.c_str());
		}
		write_format(p_file, "  EndGlobalSection\n");
	}
	write_format(p_file,
		"  GlobalSection(SolutionProperties) = preSolution\n"
		"    HideSolutionNode = FALSE\n"
		"  EndGlobalSection\n"
		"EndGlobal\n");
	fclose(p_file);
	if (!publish_output_file(staged_path, solution_path))
		return set_error("cannot publish the .sln");
	m_p_report->m_solution_path = solution_path;
	return true;
}

bool zircon_vs2013_solution_generator::write_plugin_configuration(void) K2_NOEXCEPT
{
	const path_t generated = append_path(m_output_directory, "generated");
	if (!create_directory_if_missing(generated))
		return set_error("cannot create the generated include directory");
	const path_t registry_path = append_path(generated, "kotek_plugin_registry.h");
	const path_t entry_path = append_path(generated, "kotek_entry_config.h");
	const path_t manifest_path = append_path(generated, "kotek_plugin_manifest.h");
	path_t registry_staged, entry_staged, manifest_staged;
	FILE* p_registry = open_staged_output(registry_path, registry_staged);
	FILE* p_entry = open_staged_output(entry_path, entry_staged);
	FILE* p_manifest = open_staged_output(manifest_path, manifest_staged);
	if (!p_registry || !p_entry || !p_manifest)
	{
		if (p_registry) fclose(p_registry);
		if (p_entry) fclose(p_entry);
		if (p_manifest) fclose(p_manifest);
		return set_error("cannot create the offline plugin configuration");
	}

	write_format(p_registry,
		"// generated by kotek.tools.solution_generator — do not edit\n"
		"// Modules with entry points in this static offline configuration.\n"
		"#pragma once\n\n"
		"struct ktkPluginRegistryDesc\n"
		"{\n"
		"\tconst char* p_module_name;\n"
		"\tconst char* p_init_symbol;\n"
		"\tconst char* p_shutdown_symbol;\n"
		"\tconst char* p_serialize_symbol;\n"
		"\tconst char* p_deserialize_symbol;\n"
		"};\n\n"
		"static const ktkPluginRegistryDesc g_kotek_plugin_registry[] =\n"
		"{\n");
	write_format(p_entry,
		"// generated by kotek.tools.solution_generator — do not edit\n"
		"// 1 = direct call in this static offline configuration.\n"
		"#pragma once\n\n");
	uint32_t count = 0;
	for (const project_t& project : m_projects)
	{
		if (project.m_init_symbol.empty())
			continue;
		const text_t serialize = make_entry_symbol(project.m_init_symbol, "Serialize");
		const text_t deserialize = make_entry_symbol(project.m_init_symbol, "Deserialize");
		const bool has_serialize = source_contains(project, serialize);
		const bool has_deserialize = source_contains(project, deserialize);
		write_format(p_registry,
			"\t{\"%s\", \"%s\", \"%s\", ", project.m_name.c_str(),
			project.m_init_symbol.c_str(), project.m_shutdown_symbol.c_str());
		if (has_serialize)
			write_format(p_registry, "\"%s\", ", serialize.c_str());
		else
			write_format(p_registry, "nullptr, ");
		if (has_deserialize)
			write_format(p_registry, "\"%s\"},\n", deserialize.c_str());
		else
			write_format(p_registry, "nullptr},\n");
		write_format(p_entry,
			"#define KOTEK_ENTRY_%s 1\n"
			"#define KOTEK_ENTRY_%s 1\n",
			project.m_init_symbol.c_str(), project.m_shutdown_symbol.c_str());
		if (!serialize.empty())
			write_format(p_entry,
				"#define KOTEK_ENTRY_%s 1\n"
				"#define KOTEK_ENTRY_%s 1\n",
				serialize.c_str(), deserialize.c_str());
		++count;
	}
	write_format(p_registry,
		"};\n\nstatic const unsigned long g_kotek_plugin_registry_count = %uUL;\n", count);
	write_format(p_manifest,
		"// generated by kotek.tools.solution_generator — do not edit\n"
		"// Static offline solutions explicitly load no module DLLs.\n"
		"#pragma once\n\n"
		"struct ktkPluginModuleDesc\n"
		"{\n"
		"\tconst char* p_dll_name;\n"
		"\tconst char* p_init_symbol;\n"
		"\tconst char* p_shutdown_symbol;\n"
		"};\n\n"
		"static const ktkPluginModuleDesc g_kotek_plugin_modules[] =\n"
		"{\n};\n\n"
		"static const unsigned long g_kotek_plugin_modules_count = 0UL;\n");
	fclose(p_registry);
	fclose(p_entry);
	fclose(p_manifest);
	if (!publish_output_file(registry_staged, registry_path) ||
		!publish_output_file(entry_staged, entry_path) ||
		!publish_output_file(manifest_staged, manifest_path))
		return set_error("cannot publish the offline plugin configuration");
	return true;
}

bool zircon_vs2013_solution_generator::write_legacy_configuration(void) K2_NOEXCEPT
{
	const path_t template_path = append_path(m_framework_root,
		"src/kotek.tools.solution_generator/legacy_config.h");
	FILE* p_template = fopen(template_path.c_str(), "rb");
	if (!p_template)
		return true; // The small standalone fixture has no engine config.

	const char* p_modules[] = {
		"kotek.core.defines",
		"kotek.core.defines_dependent",
		"kotek.core.defines_dependent.ecs",
		"kotek.core.defines_dependent.assert",
		"kotek.core.defines_dependent.message",
		"kotek.core.defines_dependent.text",
		"kotek.core.defines.static",
		"kotek.core.defines.static.string",
		"kotek.core.defines.static.sdk",
		"kotek.core.defines.static.profilers",
		"kotek.core.defines.static.os.linux",
		"kotek.core.defines.static.os.win32",
		"kotek.core.defines.static.os",
		"kotek.core.defines.static.math",
		"kotek.core.defines.static.render.bgfx",
		"kotek.core.defines.static.render.vk",
		"kotek.core.defines.static.render.gl",
		"kotek.core.defines.static.render.dx",
		"kotek.core.defines.static.render",
		"kotek.core.defines.static.git",
		"kotek.core.defines.static.cpp",
		"kotek.core.defines.static.tests"
	};
	bool copied = false;
	for (const char* p_module : p_modules)
	{
		path_t directory = append_path(m_output_directory, "generated");
		directory = append_path(directory, p_module);
		directory = append_path(directory, "include");
		if (!create_directory_if_missing(directory))
		{
			fclose(p_template);
			return set_error("cannot create the legacy config directory");
		}
		const path_t output = append_path(directory, "kotek_std_preprocessors.h");
		path_t output_staged;
		FILE* p_output = open_staged_output(output, output_staged);
		if (!p_output)
		{
			fclose(p_template);
			return set_error("cannot create the legacy config header");
		}
		if (strcmp(p_module, "kotek.core.defines.static.cpp") == 0)
		{
			char buffer[4096];
			for (;;)
			{
				const size_t count = fread(buffer, 1, sizeof(buffer), p_template);
				if (count && fwrite(buffer, 1, count, p_output) != count)
				{
					fclose(p_template);
					fclose(p_output);
					return set_error("cannot write the legacy config header");
				}
				if (count < sizeof(buffer))
					break;
			}
			copied = true;
			if (!m_standalone_kotek)
			{
				const path_t game_header = append_path(
					append_path(m_source_root, "src"), "engine/zircon_game.h");
				write_format(p_output,
					"#define KOTEK_USER_GAME_MODULE_HEADER_FILE \"%s\"\n"
					"#define KOTEK_USER_FUNCTION_INITIALIZE_MODULE_GAME InitializeModule_Game\n"
					"#define KOTEK_USER_FUNCTION_SHUTDOWN_MODULE_GAME ShutdownModule_Game\n"
					"#define KOTEK_USER_FUNCTION_UPDATE_MODULE_GAME UpdateModule_Game\n"
					"#define KOTEK_USER_FUNCTION_INITIALIZE_MODULE_RENDER InitializeModule_Render\n",
					game_header.c_str());
			}
		}
		else if (strcmp(p_module, "kotek.core.defines.static.math") == 0)
			write_format(p_output, "#pragma once\n\n#define KOTEK_USE_MATH_LIBRARY_OWN\n");
		else if (strcmp(p_module, "kotek.core.defines.static.render.gl") == 0)
			write_format(p_output,
				"#pragma once\n\n"
				"#define KOTEK_DEF_RENDER_GL_RENDER_GRAPH_SIMPLIFIED_MAX_PASS_COUNT 32\n");
		else if (strcmp(p_module, "kotek.core.defines_dependent.ecs") == 0)
			write_format(p_output,
				"#pragma once\n\n#ifdef KOTEK_ECS_BACKEND_PICO\n"
				"#define KOTEK_USE_ECS_BACKEND_PICO\n#endif\n");
		else if (strcmp(p_module, "kotek.core.defines.static.tests") == 0)
			write_format(p_output,
				"#pragma once\n\n#ifdef KOTEK_TESTS\n#define KOTEK_USE_TESTS\n"
				"#ifdef KOTEK_TESTS_RUNTIME\n#define KOTEK_USE_TESTS_RUNTIME\n"
				"#endif\n#endif\n");
		else
			write_format(p_output, "#pragma once\n");
		fclose(p_output);
		if (!publish_output_file(output_staged, output))
		{
			fclose(p_template);
			return set_error("cannot publish the legacy config header");
		}
	}
	fclose(p_template);

	// Third-party editor sources include "imgui.h" directly. The generated
	// include root already precedes every other include path, so forward that
	// spelling to kotek's vendored backend without changing global include paths.
	const path_t imgui_forward = append_path(
		append_path(m_output_directory, "generated"), "imgui.h");
	path_t imgui_staged;
	FILE* p_imgui = open_staged_output(imgui_forward, imgui_staged);
	if (!p_imgui)
		return set_error("cannot create the legacy imgui forwarding header");
	write_format(p_imgui,
		"#pragma once\n#include <kotek.ui.imgui/include/imgui.h>\n");
	fclose(p_imgui);
	if (!publish_output_file(imgui_staged, imgui_forward))
		return set_error("cannot publish the legacy imgui forwarding header");

	const path_t imgui_internal_forward = append_path(
		append_path(m_output_directory, "generated"), "imgui_internal.h");
	path_t internal_staged;
	FILE* p_internal = open_staged_output(imgui_internal_forward, internal_staged);
	if (!p_internal)
		return set_error("cannot create the legacy imgui internal forwarding header");
	write_format(p_internal,
		"#pragma once\n#include <kotek.ui.imgui/include/imgui_internal.h>\n");
	fclose(p_internal);
	if (!publish_output_file(internal_staged, imgui_internal_forward))
		return set_error("cannot publish the legacy imgui internal forwarding header");

	return copied;
}

bool zircon_vs2013_solution_generator::ensure_output_directories(void) K2_NOEXCEPT
{
	if (!create_directory_if_missing(m_output_directory))
		return set_error("cannot create the output directory");
	const path_t projects = append_path(m_output_directory, "projects");
	if (!create_directory_if_missing(projects))
		return set_error("cannot create the projects directory");
	return true;
}

bool zircon_vs2013_solution_generator::set_error(const char* p_message) K2_NOEXCEPT
{
	m_failed = true;
	if (m_p_report && p_message && m_p_report->m_error.empty())
		m_p_report->m_error = p_message;
	return false;
}

bool zircon_vs2013_solution_generator::generate(const char* p_source_root,
	const char* p_output_directory, report_t& out_report) K2_NOEXCEPT
{
	m_p_report = &out_report;
	m_failed = false;
	m_condition_warnings = 0;
	out_report = report_t{};
	if (!p_source_root || !p_output_directory)
		return set_error("source root and output directory are required");
	if (m_toolset.empty())
		m_toolset = "v120";
	if (m_toolset != "v120" && m_toolset != "v141" && m_toolset != "v142")
		return set_error("toolset must be v120, v141, or v142");
	m_vs_folder = m_toolset == "v120" ? "build-vs13" :
		m_toolset == "v141" ? "build-vs17" : "build-vs19";
	m_solution_name = "zircon.sln";
	const path_t absolute_root = absolute_path(p_source_root);
	const path_t absolute_output = absolute_path(p_output_directory);
	if (absolute_root.empty() || absolute_output.empty())
		return set_error("source root and output directory must resolve to absolute paths");
	m_source_root = normalize(absolute_root);
	m_output_directory = normalize(absolute_output);
	m_current_directory = m_source_root;

	const path_t standalone_core = append_path(m_source_root, "src/kotek.core");
	m_standalone_kotek = GetFileAttributesA(standalone_core.c_str()) != INVALID_FILE_ATTRIBUTES;
	if (m_standalone_kotek)
	{
		m_framework_root = m_source_root;
		m_solution_name = "kotek.sln";
	}
	else
		m_framework_root = append_path(m_source_root, "kotek");

	// Offline solutions always contain the runtime static-test subset. CMake's
	// option() commands are intentionally outside the parser dialect, so seed
	// the corresponding cache defaults before scanning the source tree.
	command_t tests_default;
	tests_default.m_arguments.push_back("KOTEK_TESTS");
	tests_default.m_arguments.push_back("ON");
	assign_variable(tests_default);
	command_t runtime_tests_default;
	runtime_tests_default.m_arguments.push_back("KOTEK_TESTS_RUNTIME");
	runtime_tests_default.m_arguments.push_back("ON");
	assign_variable(runtime_tests_default);
	command_t linkage_default;
	linkage_default.m_arguments.push_back("KOTEK_LINKAGE");
	linkage_default.m_arguments.push_back("STATIC");
	assign_variable(linkage_default);

	if (!ensure_output_directories())
		return false;
	if (!scan_directory(m_source_root) || m_failed)
		return false;
	if (!write_legacy_configuration() || !write_plugin_configuration())
		return false;
	if (!write_projects() || !write_solution())
		return false;
	out_report.m_projects = static_cast<uint32_t>(m_projects.size());
	out_report.m_source_files = m_source_file_count;
	out_report.m_directories = m_directory_count;
	out_report.m_condition_warnings = m_condition_warnings;
	return true;
}
