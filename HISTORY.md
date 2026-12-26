# Kotek session history

This is the condensed framework-side record of the session. Zircon-specific
history lives in [../HISTORY.md](../HISTORY.md). Current implementation plans
are in [TASKS.md](TASKS.md), rules in [AGENTS.md](AGENTS.md), and dated proof in
[doc/git/en/validation.md](doc/git/en/validation.md). Old logs do not certify
later source edits.

## Framework contract and module system

- Reviewed and formalized the framework goal: narrow `ktkI*` interfaces,
  default implementation registration in `ktkMainManager`, user replacement,
  switchable backends, static/hybrid/dynamic container aliases, and linkage from
  one static executable to per-module DLLs/plugins.
- Preserved the C/C++-plus-CMake-only dependency policy and namespace-renaming
  macros. Host generators use bounded C++/ETL storage; no Python or other
  scripting runtime was introduced.
- Unified module invocation through `KOTEK_INVOKE_MODULE*` and added generated
  entry/manifest/registry data. Plugin overrides are override-first: a user DLL
  can replace registered module entry points without changing call sites.
- Documented real ABI boundaries: replacing an implementation behind the same
  interface is supported, but arbitrary new interface methods require an
  extension contract, and full-DLL/mixed builds require actual cycle/export
  resolution rather than renaming a configuration.

## Containers, backends, and core services

- Kept the three container categories distinct: ETL/fixed static, inline-PMR
  hybrid, and STL/Boost dynamic. Legacy native compilers use static-only aliases;
  dynamic/hybrid implementations are compiled out rather than silently falling
  back to an old STL.
- Standardized backend expectations: established OSS, kotek OWN, and marked
  user-override paths must preserve API and observable behavior. OWN JSON and
  math/backend work received parity and edge-case tests; build-only stubs are
  not accepted as backend completion.
- Implemented and exercised the virtual filesystem, packed archives and zlib
  paths, packed/unpacked resolution, bounded streaming, and embedded defaults.
  Filesystem tests cover archive creation/mutation/read/write, streaming, and
  missing-resource fallback behavior.
- Added/validated replaceable math, JSON, logging, window, render, and input
  paths where available. NRI bgfx/Sokol milestones were integrated with zircon
  proofs rather than treated as isolated compilation success.
- Added runtime-flag foundations for help, repeated `--exec`, log-file routing,
  window mode/vsync, and hidden-window automation. K23 remains open because the
  complete display/log/determinism/debug contract and tests are not finished.

## Offline generator and linkage evidence

- Built the streaming bounded ETL offline solution generator for VS2013/2017/
  2019, with native v120 build support, isolated outputs, kotek-first startup,
  layer filters, relative debugger working directories, and staged write-if-
  different publication.
- Unified one solution per Visual Studio version with Debug/Release FullStatic,
  GameKtk (where applicable), FullDLL, mixed, and Custom configurations. Legacy
  test registration and descriptor alignment were made explicit; incremental-
  linker padding is not part of the test contract.
- Validated static/GameKtk checkpoints on legacy and modern compilers, plus WSL
  GCC/Clang. FullDLL and arbitrary mixed linkage remain open under K18; Custom
  per-project edits remain the user's responsibility.
- Added CMake rejection of direct pre-VS2022 Visual Studio generation with
  directions to offline solutions. Modern `-T v141_xp` remains a separate K19
  configuration path, not a claim of XP compatibility.

## Current phase (2026-12-18)

- Added `KOTEK_OFFLINE_SOLUTIONS_AUTO=ON` on Windows. Every CMake configure now
  incrementally builds the host generator in `<build>/offline_solution_generator`
  and creates/refreshes all three legacy solutions. A shared lock serializes
  concurrent build-tree configures; logs remain inside the active build tree.
- K9 removed the exception-heavy/racy global-new tracker and retained only ABI-
  compatible no-op tracker entry points. Every module now disables per-module
  CRT allocation/leak block lists before C++ global constructors, while native
  assertion dialogs/breakpoints and CLI stderr routing remain independent.
- Engine-config shutdown now deletes the config instead of intentionally leaking
  it. K9 validation is complete: 3 focused tests and 273 framework + 218 zircon
  tests on modern MSVC, native compilation, 220 legacy tests twice on VS2013,
  229 twice on VS2017, 229 framework + 204 game tests on VS2019 GameKtk, and
  218 + 271 tests on both WSL compilers. Every runtime leg passed all 51 UI
  workflows. Exhaustive leak detection remains a separate K27/Z40 contract.
- Next requested generator work is VS2017/2019 `v141_xp` solution configuration
  variants and modern CMake output-preset selection. VS2022 uses its modern
  generator with `-T v141_xp`; VS2026 is excluded from the XP leg because the
  required component is absent from its installer on this machine.


## K27 native tracker and ownership fixes (2026-12-19)

- Implemented bounded OS-backed process-wide allocation accounting with raw
  stack capture and PDB symbolization. Self-probes prove clean exit 0 and exit
  70 for deliberate new/malloc leaks. Debug CRT allocation/free families are
  paired to avoid the earlier heap corruption.
- Logger shutdown now destroys its facade/backends after all other core modules;
  renderer-name text uses a non-virtual helper with caller-owned bounded output,
  preserving existing vtable layouts and avoiding cross-module string proxies.
- GameKtk without test framework code completed 30 frames and shutdown with
  `live=0`, `errors=0` (268/268 allocations/frees), see
  `build_cli/k27-no-tests-{build,runtime}.log`. The previous framework's four
  intentional static allocations were a migration issue, not a suppression target.


## K26/Z39 kotek.core.testing and package removal (2026-12-20)

- Replaced third-party test/mocking frameworks with the independent, bounded,
  owner-scoped `kotek.core.testing` C++11 module. The documented native contract
  includes immutable descriptors, ordinary/fixture/parameterized/typed tests,
  assertions with streaming, filtering/repetition/deterministic shuffle/disabled
  tests, bounded mocks with common matchers/actions/cardinalities/sequences, and
  Windows/Linux death tests with a 30-second bound.
- Added self-contained positive and negative behavioral suites covering test
  discovery, filtering and failure reporting. Removed external test packages,
  compatibility-named headers, API flags and the external reference oracle.
  Offline generation now prepends `kotek.core.testing/include`, so legacy
  projects always select the native headers.
- Death-test children alone bypass the native leak checkpoint because their
  termination is intentionally not an orderly engine shutdown; the parent still
  proves `live=0`, and the deliberate leak probe still exits 70. POSIX output is
  streamed in 4 KiB reads with a 255-byte overlap and an 8 KiB diagnostic tail,
  so verbose engine output cannot hide the marker behind a fixed-size cache.
- Validation: standalone 23 tests on Windows and 24 on Linux; native GameKtk
  219 + 297 with `live=0`; modern FullStatic 219 + 297 with `live=0`; VS2013
  244/244 in both runners; VS2017 and VS2019 253/253 in both runners; WSL GCC
  and Clang each 219 + 295 with one expected NRI skip. All completed 30 frames
  and shutdown with exit 0. Exact logs are in `doc/git/en/validation.md`.


## Independent implementation and native API cleanup (2026-12-20)

- Confirmed the implementation is independent: registration uses immutable
  linker descriptors and bounded arrays, mocks use fixed-storage type erasure,
  and death tests use a custom bounded streaming subprocess implementation.
  No upstream implementation source is included or mirrored line by line.
- Replaced compatibility-named headers and flags with `kotek_testing.h`,
  `kotek_parameterized_testing.h`, `kotek_typed_testing.h`,
  `kotek_death_testing.h`, `kotek_mocking.h`, `InitKotekTesting` and
  `--ktk_test_*`/`KTK_TEST_FILTER`. Prefix parsing uses compile-time lengths.
  Removed the external reference oracle and all external test/mocking names.
- Green validation: standalone 23/23; GameKtk 219 + 297 with `live=0`;
  FullStatic 219 + 297 with `live=0`; VS2013 244/244 twice; WSL GCC/Clang
  219 + 295 with one expected NRI skip. Object/binary timestamps were checked
  after the WSL clock-skew warnings. Temporary `build-vs13` was deleted.


## K27 process-wide zero-leak matrix completed (2026-12-21)

- The bounded OS-backed process registry now tracks CRT and C++ allocation
  families, stacks, module attach/unload and deliberate leak probes. Engine and
  framework shutdowns report zero live allocations and zero tracker errors on
  every supported output/linkage mode.
- Release separately identifies seven CRT residual allocations (682 bytes).
  WSL ASan identifies seven external graphics-loader allocations (3,304 bytes):
  Mesa/EGL context state, two GL capability blocks and four Vulkan loader blocks.
  Neither class is hidden by a suppression or counted as engine ownership.
- Mocking sequence lifetime is safe in both directions: sequence destruction
  detaches expectations, and expectation destruction unregisters from a live
  sequence. This removes the ASan `stack-use-after-scope` defect.
- Main-thread splash creation/update removes the GLFW title double-free; bounded
  one-step Win32 polling removes the initialization deadlock.
- POSIX death-test children alone disable ASan/LSan leak detection so intentional
  exit statuses (including exit code 7) remain observable. The parent process
  keeps full sanitizer coverage and still reports external residuals.
- Final matrix: GameKtk/FullStatic/all-zircon-DLL 219 + 297 plus 51/51 UI and
  `live=0`; explicit-plugin `live=0`; Release 219 + 297 with seven CRT residuals;
  GCC/Clang 219 + 295 with one expected NRI skip; ASan 219 + 295 plus 51/51 UI
  with only the seven external graphics allocations.
- Added the VS2022-first implementation gate to both AGENTS.md files. Final logs
  are archived in `build_cli/k27-evidence`; temporary validation trees were
  removed after process checks.


## K2 offline v141_xp presets and modern-host validation (2026-12-21)

- VS2017/2019 offline generation now emits every Debug/Release preset with a
  `(v141_xp)` variant; VS2013 emits none. Root solutions contain 24 solution
  configurations, standalone kotek solutions contain 12. Project references,
  GameKtk closure edges, output directories and the v141 dependency triplet are
  covered for both axes.
- XP projects use C++17/static containers, `KOTEK_USE_WINDOWS_XP=1` and
  `_WIN32_WINNT/WINVER=0x0501`. User `.props` no longer removes required SDK
  paths: coherent SDK 8.1 headers are used with SDK 7.1A OS import libraries;
  the SDK 8.1 DirectX shader compiler is available without mixing DirectX
  header versions. Explicit Console/Windows subsystems produce 5.02 PE headers
  for executables and DLLs.
- Splash DPI calls and the debug `GetFinalPathNameByHandleA` query resolve
  dynamically, avoiding unavailable imports and compiler-only branches. WRL is
  compiled out only for XP because it requires the Windows 8 SDK and has no XP
  backend or consumers.
- VS2022 gates pass 219 zircon + 297 framework tests, 30 frames and `live=0`.
  VS2017 and VS2019 FullStatic each pass 253 tests in both runners; GameKtk
  passes 253 + 227. All four XP configurations exit 0 after 30 frames and have
  5.02 operating-system/subsystem versions. Exact logs are in
  `doc/git/en/validation.md`.
- These are modern-host toolset results, not a boot on Windows XP. The offline
  runners do not enable `KOTEK_USE_MEMORY_TRACKER`; no `live=0` claim is made
  for them. Actual XP OS support and the D3D11 Sokol replacement remain K19.
- Preserved logs in `build_cli`, removed `build-vs17` (1.7 GB) and `build-vs19`
  (2.1 GB) after process checks, and removed six stale generated external-test
  include directories. The drive has 124 GB free.


## K23 standardized runtime flags completed (2026-12-26)

- Added one bounded, repeatable parser and additive config API for help/exec,
  headless, size/monitor/mode/vsync, log file/level/sinks, seed/fixed step and
  user-extensible debug groups. Numeric parsing is locale-independent; invalid
  values warn and preserve safe defaults, while all storage is capacity-bound.
- GLFW/Win32 apply size and monitor selection; bgfx/NRI/Sokol apply hidden and
  fullscreen modes, and Sokol now honors vsync at Present. spdlog and CUSTOM
  share selected sinks and severity between the historical main/tracer names;
  CUSTOM uses one owning logger to avoid duplicate file handles and shutdown
  ownership errors. Boost.Log has the matching implementation but no runtime
  claim because its headers are absent from the minimal dependency set (K4).
- Seven framework tests prove parser defaults, conflicts, malformed values,
  repeated parsing, capacity and OWN level/file behavior; one zircon test proves
  deterministic frame time and seeded PRNG behavior. End-to-end boots cover
  window sizes, ordered exec, invalid input and exact fixed-step elapsed time.
- Early `exit(0)` in help and plugin-codegen startup was replaced by ordinary
  core shutdown after the native tracker exposed actual leaks. Both terminal
  actions now exit 0 with `live=0`; no leak diagnostic is suppressed.
- VS2022 passes 220 + 304, 51/51 UI and `live=0`; VS2013 passes 252 twice,
  VS2017/2019 pass 261 twice. WSL GCC/Clang pass 220 + 302 with one expected
  NRI skip. Offline runners have no process tracker claim. Standalone offline
  solutions were refreshed and include the new test/capacity configuration.
  Exact logs are recorded in `doc/git/en/validation.md`.


## Z38 modern CMake XP/linkage support completed (2026-12-26)

- Added the framework target closure required by isolated modern Visual Studio
  presets: shared render-graph glue remains available without a concrete bgfx
  backend, Sokol/OWN paths avoid unsupported vendor features, and static-only
  XP test registration excludes dynamic/hybrid parity cases.
- Sokol context setup and destruction are now idempotent and owned with the
  renderer module, preventing independent `_sg` state and shutdown hangs when
  zircon render code is a DLL. Ordinary bgfx/NRI builds retain their prior path.
- Modern VS2022 Debug/Release FullStatic, GameKtk and KotekStatic-ZirconDLL XP
  presets all pass 115 zircon + 80 framework tests, 30 frames and PE 5.02.
  Ordinary VS2022 and VS2026 gates pass 220 + 304 with `live=0`, `errors=0`;
  VS2026 also passes 51/51 UI workflows. Evidence is in zircon's validation log.
- These results use a modern Windows host. Actual XP execution and a replacement
  for the D3D11-only Sokol path remain K19; FullDLL/mixed remain K18.


## K19 modern-host XP validation and Sokol stats fix (2026-12-26)

- Offline VS2017/2019 FullStatic XP and modern VS2022 Debug/Release FullStatic,
  GameKtk and KotekStatic-ZirconDLL presets pass their framework/zircon tests.
  All three modern Debug layouts and both offline runners pass 51/51 UI.
- Offline generation now keeps Sokol backend macros consistent with ImGui's
  compiled backend sources, removing stale GL/Vulkan unresolved externals.
- Sokol GPU stats cache font-atlas memory in the device owner during setup;
  querying stats through another DLL no longer touches an invalid ImGui context.
  The original abort was isolated to `ImGui::GetIO()` and all temporary tracing
  was removed before the final green runs.
- Ordinary VS2022/VS2026 pass 220 + 304 with `live=0`, `errors=0`. This remains
  modern-host evidence, not real-XP support; D3D11 replacement and an actual XP
  boot remain K19.

## K28/Z41 compatibility-preprocessor minimization completed (2026-12-26)

- Focused compiler-compatibility macro counts fell from 326 to 315 in kotek and
  from 20 to 18 in zircon. No vendor implementation was forked or cleaned up.
- Enum trailing-zero counting and UTF16/UTF32 conversion now have one common
  C++11-compatible implementation. Native testing centralizes bounded text
  formatting/copying in `VFormatText`, `FormatText` and `CopyText`; matchers and
  runners use those wrappers. Zircon's console and module-entry branches were
  simplified in the same audit.
- Added behavior tests for exact console translation and UTF conversion,
  including non-ASCII and empty inputs. VS2013-incompatible `u`/`U` literals
  were avoided in favor of POD arrays.
- The remaining alignment guard is required by VS2013; the hash-alias assertion
  must stay C++20-only because C++17 resolves both string-view aliases to the
  same type. Other remaining guards represent actual platform/backend/library
  differences rather than parallel implementations.
- VS2022 passes 221 zircon + 305 framework tests and 51/51 UI with `live=0`;
  VS2013 passes 253 tests twice, VS2017/2019 pass 263 twice, and WSL GCC/Clang
  each pass 221 + 303 with one expected NRI skip. All complete 30 frames.
- VS2026 was not validated in this leg because the local IDE update is
  incomplete and requires a reboot; CMake stops at generator discovery. This is
  recorded as an unavailable environment leg, not a source regression.
- See `doc/git/en/validation.md` for exact evidence. LOC remains 208,944 for
  kotek and 165,989 for zircon.


## K19 selectable Sokol GLCORE33 backend (2026-12-26)

- Added `KOTEK_SOKOL_BACKEND=AUTO|D3D11|GLCORE33` with GLCORE33 as the XP AUTO
  selection and a configure-time rejection of XP+D3D11. Offline solutions now
  carry the GL macro, native backend header and `opengl32.lib` dependency.
- Implemented WGL context/present/vsync, GLSL 330 shader payloads, homogeneous
  depth, and native GL dynamic CSG buffers with partial updates and binding
  restoration. D3D11/DXBC remains supported.
- VS2022 XP GL passes 118 zircon + 81 framework tests and 51/51 UI; VS2013
  passes 255 tests twice, VS2017/2019 pass 265 twice, and all legacy runners
  pass 51/51 UI. Modern D3D11 passes 118 + 298 and ordinary BGFX 221 + 305,
  both with `live=0`. WSL Clang passes 221 + 303 with one expected NRI skip.
- The real grid+ImGui framebuffer and PE imports were inspected. Actual Windows
  XP with a GL3.3-capable driver remains unverified; VS2026 awaits the owner's
  reboot. Exact logs are in `doc/git/en/validation.md`; temporary VS trees were
  removed after validation, reclaiming approximately 40 GB.


## K29 build-throughput experiment: no proven speedup (2026-12-26)

- The zircon GCC experiment with only its build tree on native ext4 built all
  523 steps but did not improve same-output command time; it was approximately
  1.9–2.0x slower with `-j8`. Sources/dependencies stayed on `/mnt/d`, so this
  was not a controlled filesystem benchmark. K29 remains open for repeatable
  source+build and `-j4`/`-j8` measurements; no optimization is claimed.
- Current complete-file tracked C/C++ LOC is 215,566 kotek and 171,154 zircon;
  README badges are 216k and 171k. Earlier counts excluded tracked files that
  were missing from that working tree and are not comparable.


## K19 final compiler gates completed (2026-12-27)

- Full GCC with NRI enabled completed 140/140 remaining steps and passed
  221 zircon + 303 framework tests with one expected NRI skip and 30 frames.
  Clang passed the same counts. The reduced NRI=OFF ext4 run passed 207 + 298
  and is not presented as the full GCC matrix.
- A fresh VS2022 gate passed 221 + 304 with the tracker off and 30 frames; the
  separate tracker-enabled BGFX gate passed 221 + 305 with `live=0`.
- The temporary VS2022 tree was removed after validation, reclaiming 18 GB.
  Exact logs are in `doc/git/en/validation.md`. Actual XP, VS2026 and the
  controlled K29 build-throughput benchmark remain open/deferred as documented.


## Validation cadence changed; VS2026 remains blocked (2026-12-27)

- Routine gates now use VS2022-first plus affected VS2013/VS2026 builds and
  focused tests. VS2017/2019 and BOTH WSL compilers move to the complete
  configuration/test/UI matrix after every ten completed implementation tasks.
- VS2026 did not reach compilation: `vswhere` still reports an incomplete,
  non-launchable, reboot-required instance and CMake rejects it as unknown to
  the installer (`build_cli/vs26-check-configure.log` in the zircon root). No
  build or tests were run; the blocker is environmental.
