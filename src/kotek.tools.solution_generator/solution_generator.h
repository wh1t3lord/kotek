#pragma once

#define K2_NOEXCEPT

#if defined(_MSC_VER) && (_MSC_VER <= 1800)
// ETL 20.47's hash implementation triggers a VS2013 compiler ICE. This tool
// performs no hashing; declarations keep ETL's unused string specializations
// compilable without pulling in that implementation or VS2013's STL.
#define ETL_HASH_INCLUDED
#define snprintf _snprintf
namespace etl
{
	template<typename T> struct hash;
	namespace private_hash
	{
		template<typename T, typename TIterator>
		T generic_hash(TIterator begin, TIterator end);
	}
}
#endif

#include <etl/vector.h>
#include <etl/string.h>
#include <stdint.h>
#include <stdio.h>

#if defined(K2_USE_CPP20_TASKS)
#include <thread>
#endif

/// Offline Visual Studio 2013/2017/2019 solution generator. The parser and
/// writer use bounded ETL containers and CRT/Win32 calls, never dynamic
/// containers, PMR, exceptions, RTTI allocation, or a script runtime. Modern
/// builds execute independent writer tasks with C++20 jthread; VS2013 stays
/// STL-free.
class zircon_vs2013_solution_generator
{
public:
	using text_t = etl::string<128>;
	using path_t = etl::string<260>;
	using value_list_t = etl::vector<uint32_t, 64>;

	struct report_t
	{
		uint32_t m_projects;
		uint32_t m_source_files;
		uint32_t m_directories;
		uint32_t m_condition_warnings;
		path_t m_solution_path;
		path_t m_error;
	};

	zircon_vs2013_solution_generator(void) = default;

	void set_assert_stderr(bool enabled) K2_NOEXCEPT { m_assert_stderr = enabled; }
	void set_toolset(const char* p_toolset) K2_NOEXCEPT;

	bool generate(const char* p_source_root, const char* p_output_directory,
		report_t& out_report) K2_NOEXCEPT;

private:
	enum class project_type_t : uint8_t
	{
		kExecutable,
		kStaticLibrary,
		kSharedLibrary
	};

	enum class preset_t : uint8_t
	{
		kFullStatic,
		kGameKtk,
		kFullDLL,
		kKotekStaticZirconDLL,
		kKotekDLLZirconStatic,
		kCustom
	};

	// Project configurations describe a project's local role. Solution
	// configurations map each project to one of these roles, so adding a global
	// preset does not duplicate every configuration in every .vcxproj.
	enum class project_mode_t : uint8_t
	{
		kStatic,
		kCustom,
		kGameStatic,
		kFullDLL,
		kFullDLLGameKtk,
		kKotekStaticZirconDLLStatic,
		kZirconDLL,
		kZirconGameKtk,
		kKotekDLL,
		kZirconStatic,
		kZirconGameStatic,
		kGameKtk
	};

	struct configuration_t
	{
		text_t m_name;
		text_t m_output_configuration;
		bool m_debug;
		bool m_dynamic;
		bool m_development_shared;
		bool m_linkage_shared;
		bool m_game_output;
		bool m_windows_xp = false;
	};

	struct variable_t
	{
		text_t m_name;
		value_list_t m_values;
	};

	struct history_t
	{
		uint32_t m_variable_index;
		value_list_t m_previous_values;
	};

	struct condition_t
	{
		bool m_parent_active;
		bool m_taken;
		bool m_active;
	};

	struct scope_t
	{
		text_t m_project_name;
		path_t m_source_directory;
		uint32_t m_history_begin;
		uint32_t m_condition_begin;
	};

	struct project_t
	{
		text_t m_name;
		path_t m_source_directory;
		text_t m_output_name;
		text_t m_suffix;
		text_t m_guid;
		text_t m_init_symbol;
		text_t m_shutdown_symbol;
		project_type_t m_type;
		value_list_t m_sources;
		value_list_t m_raw_links;
		etl::vector<uint32_t, 256> m_dependencies;
		etl::vector<uint32_t, 256> m_closure_dependencies;
	};

	struct command_t
	{
		text_t m_name;
		etl::vector<text_t, 96> m_arguments;
		bool m_invalid{};
	};

	bool scan_directory(const path_t& directory) K2_NOEXCEPT;
	bool scan_file(const path_t& cmake_path) K2_NOEXCEPT;
	bool next_command(FILE* p_file, command_t& out_command) K2_NOEXCEPT;
	void execute_command(const command_t& command) K2_NOEXCEPT;
	void enter_scope(const path_t& directory) K2_NOEXCEPT;
	void leave_scope(void) K2_NOEXCEPT;
	void assign_variable(const command_t& command) K2_NOEXCEPT;
	void append_values(const text_t& argument, value_list_t& out_values) K2_NOEXCEPT;
	void append_sources(const command_t& command, uint32_t begin,
		value_list_t& out_values) K2_NOEXCEPT;
	void add_project(const text_t& name, project_type_t type,
		const value_list_t& sources) K2_NOEXCEPT;
	void add_dependencies(const command_t& command) K2_NOEXCEPT;
	void set_project_properties(const command_t& command) K2_NOEXCEPT;
	void update_condition(const command_t& command) K2_NOEXCEPT;
	bool evaluate_condition(const command_t& command) K2_NOEXCEPT;
	bool is_active(void) const K2_NOEXCEPT;
	bool is_source_argument(const text_t& argument) const K2_NOEXCEPT;
	uint32_t intern_text(const text_t& value) K2_NOEXCEPT;
	uint32_t find_variable(const text_t& name) const K2_NOEXCEPT;
	uint32_t find_project(const text_t& name) const K2_NOEXCEPT;
	template<typename string_t>
	string_t expand_value(const string_t& value) const K2_NOEXCEPT;
	text_t expand(const text_t& value) const K2_NOEXCEPT;
	path_t expand_path(const path_t& value) const K2_NOEXCEPT;
	path_t normalize(const path_t& path) const K2_NOEXCEPT;
	path_t relative_to_root(const path_t& path) const K2_NOEXCEPT;
	path_t source_path(const text_t& argument, const path_t& directory) const K2_NOEXCEPT;
	text_t make_guid(const project_t& project) const K2_NOEXCEPT;
	text_t make_entry_symbol(const text_t& init_symbol, const char* p_verb) const K2_NOEXCEPT;
	bool source_contains(const project_t& project, const text_t& symbol) const K2_NOEXCEPT;
	configuration_t get_configuration(project_mode_t mode, bool debug,
		const project_t& project, bool windows_xp = false) const K2_NOEXCEPT;
	bool has_configuration(const project_t& project, project_mode_t mode) const K2_NOEXCEPT;
	project_mode_t get_project_mode(preset_t preset, const project_t& project) const K2_NOEXCEPT;
	const char* get_preset_name(preset_t preset) const K2_NOEXCEPT;
	bool write_projects(void) K2_NOEXCEPT;
	bool write_project(const project_t& project, bool report_error = true) K2_NOEXCEPT;
	bool write_solution(void) K2_NOEXCEPT;
	bool write_legacy_configuration(void) K2_NOEXCEPT;
	bool write_plugin_configuration(void) K2_NOEXCEPT;
	bool ensure_output_directories(void) K2_NOEXCEPT;
	bool set_error(const char* p_message) K2_NOEXCEPT;

	path_t m_source_root;
	path_t m_framework_root;
	path_t m_output_directory;
	path_t m_current_directory;
	text_t m_project_name;
	text_t m_toolset;
	text_t m_vs_folder;
	text_t m_solution_name;
	etl::vector<variable_t, 256> m_variables;
	etl::vector<history_t, 256> m_history;
	etl::vector<scope_t, 24> m_scopes;
	etl::vector<condition_t, 32> m_conditions;
	etl::vector<project_t, 256> m_projects;
	etl::vector<text_t, 3072> m_text_storage;
	uint32_t m_function_depth{};
	uint32_t m_source_file_count{};
	uint32_t m_directory_count{};
	uint32_t m_condition_warnings{};
	bool m_return_requested{};
	bool m_failed{};
	bool m_assert_stderr{};
	bool m_standalone_kotek{};
	report_t* m_p_report{};
};
