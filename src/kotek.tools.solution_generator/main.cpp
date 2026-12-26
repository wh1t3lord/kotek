#include "solution_generator.h"

#include <stdio.h>
#include <string.h>

namespace
{
	void print_usage(const char* p_executable) K2_NOEXCEPT
	{
		printf(
			"Visual Studio 2013/2017/2019 offline solution generator\n"
			"Usage: %s --root <source-root> --out <output-directory> [--toolset v120|v141|v142]\n"
			"  --root  zircon root, standalone kotek root, or another CMake source root\n"
			"  --out   directory for the .sln and projects/*.vcxproj\n"
			"  --toolset  v120 (VS2013, default), v141 (VS2017), or v142 (VS2019)\n"
			"  --assert-stderr  route CRT asserts to stderr instead of modal dialogs\n"
			"  --shared-game  deprecated; every zircon solution now includes GameKtk configurations\n"
			"  --help  print this text\n", p_executable);
	}
}

int main(int argc, char** argv)
{
	const char* p_root = nullptr;
	const char* p_output = nullptr;
	const char* p_toolset = nullptr;
	bool assert_stderr = false;
	bool shared_game = false;
	for (int i = 1; i < argc; ++i)
	{
		if (strcmp(argv[i], "--help") == 0 || strcmp(argv[i], "-h") == 0)
		{
			print_usage(argv[0]);
			return 0;
		}
		if (strcmp(argv[i], "--assert-stderr") == 0)
			assert_stderr = true;
		else if (strcmp(argv[i], "--shared-game") == 0)
			shared_game = true;
		else if (strcmp(argv[i], "--root") == 0 && i + 1 < argc)
			p_root = argv[++i];
		else if (strcmp(argv[i], "--out") == 0 && i + 1 < argc)
			p_output = argv[++i];
		else if (strcmp(argv[i], "--toolset") == 0 && i + 1 < argc)
			p_toolset = argv[++i];
		else
		{
			fprintf(stderr, "unknown or incomplete argument: %s\n", argv[i]);
			print_usage(argv[0]);
			return 2;
		}
	}

	if (!p_root || !p_output)
	{
		print_usage(argv[0]);
		return 2;
	}
	if (shared_game)
		fprintf(stderr, "note: --shared-game is deprecated; use the GameKtk solution configuration\n");

	zircon_vs2013_solution_generator* p_generator =
		new zircon_vs2013_solution_generator();
	if (!p_generator)
		return 1;
	p_generator->set_assert_stderr(assert_stderr);
	if (p_toolset)
		p_generator->set_toolset(p_toolset);
	zircon_vs2013_solution_generator::report_t report;
	const bool generated = p_generator->generate(p_root, p_output, report);
	delete p_generator;
	if (!generated)
	{
		fprintf(stderr, "solution generation failed: %s\n", report.m_error.c_str());
		return 1;
	}

	printf("generated %s (%u projects, %u source entries, %u directories)\n",
		report.m_solution_path.c_str(), report.m_projects,
		report.m_source_files, report.m_directories);
	fflush(stdout);
	if (report.m_condition_warnings)
		fprintf(stderr, "note: %u overlong conditions were treated as false\n",
			report.m_condition_warnings);
	return 0;
}
