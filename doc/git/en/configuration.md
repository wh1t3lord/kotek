# kotek — configuration reference

Everything user-facing that configures kotek: CMake options at build time and
command-line arguments at runtime. This table is maintained alongside the code —
the machine-readable registry is `cmake/options_help.cmake`
(`cmake -DKOTEK_HELP=ON` prints it); if a row here disagrees with the registry,
the registry is right and this file has a bug (report or fix it).

## CMake options

| Option | Default | Meaning |
|---|---|---|
| `KOTEK_LIBRARY_TYPE` | `EMB` | Container model the `ktk_*` aliases resolve to: `EMB` = static etl (no reallocation), `DYN` = regular std/boost, `HYB` = pmr inline-buffer (bounded, grows only when allowed) |
| `KOTEK_STD_LIBRARY_STATIC_CONTAINERS` | `ON` | etl-based static containers available |
| `KOTEK_STD_LIBRARY_HYBRID_CONTAINERS` | `ON` | hybrid (pmr inline-buffer) containers available |
| `KOTEK_STD_LIBRARY_DYNAMIC_CONTAINERS` | `ON` | regular std/boost containers available. `OFF`+`EMB` = strict embedded configuration (only static containers exist in code) |
| `KOTEK_CONFIGURATION_TYPE` | `minimal` | dependency preset name → `cmake/windows/vcpkg_nuget_<name>.cmake` package list |
| `KOTEK_DEPS_FOLDER` | *(empty)* | dependency source: empty = nuget+vcpkg presets on Windows and system `find_package` discovery on other hosts, `vcpkg` = vcpkg only, `<folder>` = manual deps folder (convention layout + optional `deps.json`) |
| `KOTEK_VCPKG_TRIPLET` | `x64-windows-static` | vcpkg triplet. MUST match the CRT (`/MT` → `x64-windows-static`, `/MD` → `x64-windows`) or LNK2038 |
| `KOTEK_DEVELOPMENT_TYPE` | `SHARED` | user game module output: `SHARED` = `game.ktk` dll, `STATIC` = linked into the exe (then the three `KOTEK_*GAME*` variables below are required from the layer root) |
| `KOTEK_GAME_OUTPUT_LIBRARY_NAME` | `game.ktk` | file name of the produced user game module |
| `KOTEK_LINKAGE` | `STATIC` | module linkage: `STATIC` = all modules .lib, `SHARED` = all .dll implicit (needs an acyclic graph), `PLUGIN` = explicit LoadLibrary via the generated manifest + `KOTEK_INVOKE_MODULE` |
| `KOTEK_LINKAGE_FORCE_STATIC` | *(empty)* | semicolon list of module targets forced STATIC inside a SHARED/PLUGIN scenario (cyclic clusters) |
| `KOTEK_LINKAGE_FORCE_SHARED` | *(empty)* | semicolon list of module targets forced SHARED inside a STATIC scenario |
| `KOTEK_GAME_MODULE_FUNCTIONS_FILE` | layer root sets | STATIC dev type only: quoted header declaring the game-module entry points (zircon: `"zircon_game.h"`) |
| `KOTEK_USER_GAME_PROJECT_NAME` | layer root sets | STATIC dev type only: include dir of the game-module entry header, relative to the layer root (zircon: `src/engine`) |
| `KOTEK_USER_GAME_MODULE_FOR_LINK_NAME` | layer root sets | STATIC dev type only: CMake target of the game module for kotek.game to link (zircon: `zircon`) |
| `KOTEK_MATH_LIBRARY` | `GLM` | math backend: `GLM` / `DXM` (DirectXMath) / `KOTEK_OWN` (own no-deps scalar) |
| `KOTEK_JSON_LIBRARY` | `BOOST` | JSON backend: `BOOST` (Boost.JSON) / `KOTEK_OWN` (own no-deps streaming SAX reader/writer + small DOM) |
| `KOTEK_JSON_SHORT_KEYS` | `AUTO` | JSON key minimization: `AUTO` = full keys in Debug and stable base32 short keys in every other configuration; `ON` forces short keys, `OFF` forces full keys. Reads accept both old full keys and new short keys |
| `KOTEK_JSON_KEY_SHORT_LENGTH` | `4` | encoded JSON key length in characters: `3` or `4` (base32 encoding, not truncation) |
| `KOTEK_WINDOW_LIBRARY` | `GLFW` | windowing backend: `GLFW` / `WIN32` (own no-deps Win32 backend) |
| `KOTEK_LOG_LIBRARY` | `SPDLOG` | logging backend: `SPDLOG` / `BOOST` / `CUSTOM` (own no-deps logger: OS-handle file sink, console, debug output window) |
| `KOTEK_ECS_BACKEND` | `PICO` | ECS backend: `PICO` (pico_ecs) / `ENTT` (disabled `#error todo` branches today) |
| `KOTEK_NRI` | `ON` | NRI render backend: clones the pinned NRI into `external/nri` and builds `kotek.render.nri` with D3D12 on Windows or Vulkan/X11 on Linux. `OFF` skips both the dependency and module |
| `KOTEK_SOKOL_BACKEND` | `AUTO` | Sokol rendering API: `AUTO` selects `GLCORE33` for Windows XP and `D3D11` otherwise; explicit `D3D11` / `GLCORE33` override the selection. XP + D3D11 is rejected at configure time. GLCORE33 uses WGL on Windows and GLSL 330 shader payloads |
| `KOTEK_STARTUP_RENDERER` | `OpenGLES_SpecifiedByUser` | startup renderer enum name (routes to bgfx by default; the DirectX slot goes to NRI) |
| `KOTEK_STARTUP_RENDERER_VERSION` | `OpenGLES_3_1` | startup renderer version enum name |
| `KOTEK_STARTUP_RENDERER_VENDOR` | `BGFX` | startup renderer vendor enum name |
| `KOTEK_TESTS` | `OFF` | build test targets |
| `KOTEK_TESTS_RUNTIME` | `OFF` | run ktk_test suites at engine boot (Debug) |
| `KOTEK_ASSERT_STDERR_ROUTING` | `OFF` | CLI/agent mode: `ON` = no assertion modal or debugger break, print CRT asserts/errors to stderr and fail fast. `OFF` = stock dialogs and breakpoints. Per-module CRT allocation/leak block tracking is disabled in BOTH modes for safe cross-module frees |
| `KOTEK_OFFLINE_SOLUTIONS_AUTO` | `ON` on Windows | build the generator in the active build tree and refresh/create VS2013/2017/2019 solutions during every CMake configure; `OFF` opts out |
| `KOTEK_WINDOWS_XP` | `OFF` | target Windows XP (forces C++17; use with `-T v141_xp`) |
| `KOTEK_CPP_STANDARD` | `20` (`17` for XP) | C++ standard for the whole tree, exposed to code as `KOTEK_USE_CPP_STANDARD` |
| `KOTEK_CPU_PROFILER` | `OFF` Debug / `ON` Release | Tracy CPU profiler (built with delayed init + manual lifetime) |
| `KOTEK_GPU_PROFILER` | `OFF` Debug / `ON` Release | GPU profiler |
| `KOTEK_MEMORY_ALLOCATOR_CPU` | `MIMALLOC` (`OFF` in CRT compatibility mode) | CPU allocator backend; `KOTEK_MEMORY_LEAK_DETECTION=ON` selects ordinary CRT allocation wrappers instead |
| `KOTEK_MEMORY_LEAK_DETECTION` | `OFF` (`ON` in a fresh Debug cache) | legacy CRT allocation compatibility mode; disables the custom allocator. Per-module debug-block tracking/leak dumps stay disabled for cross-module safety |
| `KOTEK_USE_MEMORY_TRACKER` | `OFF` | Windows: bounded process-wide native leak accounting with allocation stacks, module-unload checks and exit `70` on leaks; WSL/Linux uses ASan/LSan |
| `KOTEK_CPP_ASAN` | `OFF` | address sanitizer build flags |
| `KOTEK_HELP` | `OFF` | print the option registry and stop |

Native debugging is the default: `cmake -S . -B build` keeps stock CRT assertion
dialogs and debugger breakpoints. Agents/CI use
`cmake -S . -B build_cli -DKOTEK_ASSERT_STDERR_ROUTING=ON`, which prints CRT
assertions/errors to stderr and fails fast without a modal dialog or
debugger-triggered break. Both modes share one ordinary CRT process-heap policy
with per-module allocation/leak block lists disabled, preventing cross-module
frees from poisoning independent static-CRT lists. Assertion presentation stays
independent of that allocation policy. Ordinary console logging stays enabled;
zircon's `validate_all_configs.bat` compiles the native tree but boots only
`build_cli`.

For native Windows leak proof, add `-DKOTEK_USE_MEMORY_TRACKER=ON` to a Debug
CLI configure. The tracker intercepts the ordinary CRT allocation families in
each kotek binary, stores live pointers and bounded allocation stacks in one
OS-backed process registry, checks explicit module unloads, and reports after
the owning module's global destructors. A nonzero live count, registry overflow
or module-unload leak exits with code `70`; clean shutdown prints `live=0` and
`errors=0`. Reports go to stderr, so redirect them into the active build tree.
With this option, `/Zi` and `/DEBUG` are enabled in every configuration,
including Release, because stack symbolization and CRT-residual attribution
require PDB data. Individually identified CRT/RTTI process-lifetime blocks are
reported separately as `crt_residuals`; unknown or engine-owned entries are
never suppressed. The tracker itself uses no heap allocation and holds at most
65,536 live blocks (12 stack addresses and 64 detailed leak reports per run).
WSL/Linux uses
`-fsanitize=address` with `ASAN_OPTIONS=detect_leaks=1` instead.

Capacity knobs: every `KOTEK_DEF_*` element count / buffer size lives in
`kotek/src/kotek.core.defines.static.cpp/CMakeLists.txt` and becomes a `-D` with
the same name.

## Runtime arguments (kotek.exe)

### General

| Argument | Meaning |
|---|---|
| `--kotek_help` | print the supported command-line arguments, shut down cleanly and exit 0 |
| `--kotek_frames=N` | run exactly N frames and exit (deterministic boot smoke; CI uses `--no_splash --kotek_frames=30`) |
| `--no_splash` | skip the splash screen |
| `--log_file=<name-or-path>` | route the log to a specific file (bare name lands in `data_user/`, a path is used as given) |
| `--log_level=<level>` | `trace`, `debug`, `info` (default), `warn`, `error` or `off` |
| `--log_sinks=<set>` | comma-separated `file`, `console`, `debug`, or `all`/`none`; applies equally to the main and tracer loggers |
| `--exec=<command>` | queue one console command after console registration; repeatable and executed in argument order |
| `--headless` | start with the main window hidden; rendering and logic continue (this is not renderer-free headless mode) |
| `--fullscreen` / `--windowed` | window mode; explicit `--windowed` wins a conflict |
| `--monitor=N` | zero-based monitor for window defaults/fullscreen; 0 = primary, invalid runtime indices fall back with a warning |
| `--vsync` / `--novsync` | vertical sync on/off; explicit `--vsync` wins a conflict |
| `--width=<px>` / `--height=<px>` | window size; absent/zero selects the monitor's native extent on that axis |
| `--seed=N` | unsigned 32-bit deterministic seed exposed through the framework config |
| `--fixed_step=<seconds>` | fixed frame delta (for example `0.016666667`); absent = measured real frame time |
| `--debug=<group>` | enable a user-extensible debug group; repeatable; `all` enables everything and `none` clears groups parsed so far |

Numeric parsing is strict and locale-independent. Malformed values produce an
early stderr diagnostic and preserve the previous/default value instead of
asserting or overflowing a static container. Exact-flag lookup and repeated
`exec`/`debug` storage are bounded by `KOTEK_DEF_COMMAND_LINE_ARGUMENTS_COUNT`
(default 32); overflow is diagnosed and cannot corrupt memory. `--kotek_help`
and both plugin-codegen flags return through the ordinary core shutdown rather
than terminating with `exit(0)`, so native leak accounting remains valid.

### Plugin system

| Argument | Meaning |
|---|---|
| `--kotek_plugins_template` | generate `plugins/plugins.template.json` as a template to fill in (module name → your DLL file) |
| `--kotek_plugins_modules` | generate the JSON listing the module names this build was compiled with (the names the registry matches against) |

### Editor (consumed by the game module — zircon)

| Argument | Meaning |
|---|---|
| `--editor_imgui` | run the ImGui-based editor session |
| `--editor` | run the wxWidgets SDK path (only in `KOTEK_USE_SDK` builds) |

### Renderer selection

| Argument | Meaning |
|---|---|
| `--render_nri_dx12` | the NRI backend on DirectX 12 (requires `KOTEK_NRI=ON` at configure time) |
| `--render_dx_7 … --render_dx_12`, `--render_dx_latest` | DirectX slot selection; the DirectX slot dispatches to the NRI backend in the current build |
| `--render_gl3_3`, `--render_gl4_6`, `--render_gl_latest`, `--render_gles*` | GL-era names retained for compatibility — they route to the bgfx backend (there is no standalone GL backend) |
| `--render_vk1_0 … --render_vk1_3`, `--render_vk_latest` | reserved; no standalone Vulkan backend in the current build |


## Offline Visual Studio solution generator

`kotek/src/kotek.tools.solution_generator` is a Windows host tool written in
C++ with bounded ETL containers only (no VS2013 STL, PMR, scripts, or runtime
dependencies beyond CRT/Win32). It streams CMake commands and writes solutions
for VS2013 (`v120`), VS2017 (`v141`), and VS2019 (`v142`). Modern MSVC builds
use bounded C++20 `std::jthread` project writers; older compilers use the
sequential path with identical output.

Every Windows `cmake ..` configure builds this generator inside the active build
tree and refreshes all three solutions, creating `ide/vs/vs13`, `ide/vs/vs17`,
and `ide/vs/vs19` when absent. The same behavior applies to a standalone kotek
configure under `kotek/ide/vs`. Generation failures fail the configure instead
of leaving stale projects unnoticed. Set `-DKOTEK_OFFLINE_SOLUTIONS_AUTO=OFF`
to opt out. Logs stay in `<build>/offline_solution_generator/logs`; the `.bat`
entry points below remain available for explicit manual regeneration.

```bat
REM Build the generator with the newest installed MSVC or with v120:
kotek\src\kotek.tools.solution_generator\build.bat
kotek\src\kotek.tools.solution_generator\build.bat --toolset v120

REM Generate zircon solutions:
kotek\src\kotek.tools.solution_generator\generate_vs2013.bat
kotek\src\kotek.tools.solution_generator\generate_vs2017.bat
kotek\src\kotek.tools.solution_generator\generate_vs2019.bat

REM Generate a standalone kotek solution (v120 default; v141/v142 accepted):
kotek\src\kotek.tools.solution_generator\generate_kotek.bat --toolset v141

REM Direct generation for any supported source root:
build_cli\vs2013_solution_generator.exe --root <source-root> --out <output-dir> --toolset v142 --assert-stderr

REM Deprecated compatibility alias; GameKtk is now a solution configuration:
build_cli\vs2013_solution_generator.exe --root <zircon-root> --out <output-dir> --toolset v142 --assert-stderr --shared-game
```

The executable keeps its original `vs2013_solution_generator.exe` name for
script compatibility. Output is ONE `zircon.sln` for the superproject and ONE
`kotek.sln` for standalone kotek. Zircon solutions contain Debug/Release
`FullStatic`, `GameKtk`, `FullDLL`, `KotekStatic-ZirconDLL`,
`KotekDLL-ZirconStatic`, and `Custom` configurations; standalone kotek has the
applicable FullStatic/FullDLL/Custom set. Project configurations map each target
to its local static/DLL role, and build output is isolated by solution
configuration. FullStatic and GameKtk preserve the previously validated layouts.
FullDLL and mixed presets remain K2/K18 validation work, not supported output
configurations yet. Custom starts full-static; arbitrary per-project changes are
the user's responsibility.

Every solution puts `kotek` first as startup, uses layer solution filters and a
repository-root-relative debugger working directory. Commit `.sln`/`.vcxproj`;
ignore configuration-specific `generated/` headers. Non-XP VS2017/2019 projects
pin Windows SDK `10.0.19041.0`; each toolset uses its matching static-CRT vcpkg
triplet from `cmake/triplets`.

VS2017/2019 solutions additionally contain `(v141_xp)` variants of every listed
Debug/Release preset; VS2013 emits none. These variants use C++17/static
containers, `_WIN32_WINNT=0x0501`, coherent SDK 8.1 headers with SDK 7.1A OS
import libraries, and explicit 5.02 executable subsystems. Zircon's Debug
FullStatic/GameKtk variants for both toolsets compiled, booted and passed their
runtime tests on the modern Windows host. Sokol AUTO selects GLCORE33 for XP
and D3D11 otherwise; XP explicitly rejects the D3D11 selection at configure
time. Actual Windows XP execution with a GL3.3-capable driver is not yet proven
and remains K19. These offline runners do not enable
`KOTEK_USE_MEMORY_TRACKER` and are not native `live=0` evidence.

CMake accepts Visual Studio 2022+ only; older Visual Studio generators fail
with directions to the offline solutions. The zircon superproject also exposes
isolated output presets in modern solutions; VS2022 includes `(v141_xp)` forms
with C++17, static containers, Sokol and OWN backends. Those presets are built
and run on the modern Windows host, not on an actual Windows XP system. VS2026
emits no XP variants. The offline parser covers only the CMake subset used by
these repositories, not general CMake. Unsupported commands are discarded;
overlong conditions are counted and skipped conservatively.

Verified on 2026-12-10: static and shared zircon v120/v141/v142 Debug and
Release compile; every shared toolset/configuration passes all 30 editor UI
workflows including Play/ESC. Shared Debug runs 215 + 191 (v120) or 224 + 200
(v141/v142) legacy tests and the plain 30-frame boot. Standalone-kotek v120
Debug and Release both pass all 30 workflows and exit 0 without CRT-heap
assertions. Non-default modern linkage and WSL validation remain separate gates
and are not claimed green here.


## K26 native testing configuration

Normal builds use only `kotek.core.testing`; third-party test/mocking frameworks
are forbidden. Offline solutions put `kotek.core.testing/include` before other
dependency include paths so the native headers are always selected.

The supported API and its explicit limits are documented in
`src/kotek.core.testing/include/kotek_core_testing.h`; mock support uses
`src/kotek.core.testing/include/kotek_mocking.h`. Capacities are named
`KOTEK_DEF_TESTING_*` constants; there are no framework-owned heap allocations
at shutdown. Death tests stream output in 4 KiB chunks with a bounded regex
overlap and retain only an 8 KiB diagnostic tail.

Runtime filtering uses `KTK_TEST_FILTER` or `--ktk_test_filter=...`. Repeat,
shuffle, seed, list and disabled-test switches use the same `--ktk_test_*`
prefix. All validation is self-contained in the native test suites; no external
reference checkout or additional test framework is required.
