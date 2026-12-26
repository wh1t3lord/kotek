# Kotek tasks and implementation plans

Unfinished framework work only. Completed session work is in
[HISTORY.md](HISTORY.md); rules are in [AGENTS.md](AGENTS.md); zircon-dependent
work is listed in [../TASKS.md](../TASKS.md).

A routine task requires its affected API/behavior tests and VS2022/VS2013/
VS2026 builds with explicit counts. After every ten completed implementation
tasks, run every supported configuration/linkage leg plus VS2017/2019 and BOTH
WSL GCC/Clang before the full-matrix push. Generated solutions must be refreshed
and temporary build trees removed; never claim an unrun configuration.

## K2 — finish offline IDE generation

1. Preserve automatic creation/refresh on every Windows CMake configure and the
   one-solution-per-VS layout.
2. Add Debug/Release `(v141_xp)` variants to VS2017/2019 for every emitted
   preset: use `PlatformToolset=v141_xp`, an XP-compatible SDK, C++17/static
   containers, the v141 dependency triplet, and isolated output/intermediate
   directories. VS2013 gets no such variants.
3. Ensure project references, GameKtk closure edges, conditions, and output names
   cover both normal and XP configurations without duplicating module source.
4. Regenerate and inspect `.sln`/`.vcxproj`; build/run supported FullStatic and
   GameKtk XP presets. Keep FullDLL/mixed blocked by K18, not falsely green.
5. Finish full-DLL/mixed generation only with the K18 dependency/export work.

## K4 — complete per-module backend matrices

1. Inventory each module's OSS/OWN/user-override paths and missing configurations.
2. Implement missing backends behind the existing API and feature macros with
   one class implementation and narrow platform guards.
3. Add API, observable-behavior, edge-case, and performance parity tests against
   the reference backend; compile out unsupported legacy variants.

## K7 — final concept/API documentation review

1. Wait until the active ABI/backend work settles.
2. Remove stale historical text from primary guides and link HISTORY/TASKS for
   archives/plans.
3. Verify every option, flag, module entry, override path, and example against
   the compiled implementation.

## K9 — finish safe cross-module allocation validation

1. Preserve the single ordinary CRT process-heap policy with early per-module
   debug-block-list disabling; do not reintroduce the racy tracker or modal-
   assertion suppression in native builds.
2. Complete native assertion-enabled compilation, legacy offline FullStatic/
   GameKtk runs, and WSL GCC/Clang builds/tests.
3. Verify engine-config deletion and cross-module shutdown in each affected
   linkage mode, then record exact counts and remove temporary outputs.

## K10 — dependency discovery modes

1. Test vcpkg, NuGet, and manual-prefix discovery from clean build trees.
2. Keep CRT/triplet/package linkage matched and `deps.json`/prefix behavior
   bounded and deterministic.
3. Add CI configure/build evidence for each supported dependency mode.

## K11 — finish NRI

1. Complete Vulkan alongside the validated D3D12 path.
2. Implement swap-chain resize and resource/lifetime handling, then ray tracing
   behind explicit capability checks.
3. Run zircon editor/game/framebuffer and CPU/GPU A/B tests for each backend.

## K14 — video player

1. Implement the video-player shell and a narrow decoder interface.
2. Add the dav1d backend with bounded streaming and replaceable registration.
3. Test decode behavior, missing data, shutdown, and legacy availability.

## K15 — renderer module ownership

1. Inventory renderer interfaces/backends and their actual layer dependencies.
2. Move only modules that preserve the kotek/zircon boundary and replacement
   model; avoid duplicate implementations.
3. Revalidate all affected pass-library and hot-reload workflows.

## K16 — NuGet publication (blocked)

1. Obtain the owner's NuGet API key/CI secret through an approved secret channel.
2. Rebuild MT-matched packages for every supported toolset/triplet.
3. Publish and verify clean consumer discovery; never place the key in files or
   logs.

## K17 — remaining backends

1. Complete EIGEN and live Win32 input gaps while retaining existing APIs.
2. Review each OWN replacement for VS2013/2017/2019 and modern compiler parity.
3. Re-run backend, framebuffer, input, and WSL matrices after external updates.

## K18 — full-SHARED/mixed/plugin dependency cycles

1. Produce the actual target/symbol cycle graph and separate stateful dispatcher/
   backend ownership boundaries.
2. Break cycles through interfaces/registration or minimal target merges without
   hiding symbols behind executable exports.
3. Validate FullDLL, both mixed presets, per-module overrides, and full zircon
   PLUGIN runtime with tests and shutdown checks.
4. Only then mark the corresponding offline and modern presets supported.

## K19 — C++17/v141_xp support

**Renderer and desktop compiler matrix done (2026-12-27).**
`KOTEK_SOKOL_BACKEND` accepts `AUTO`, `D3D11` and `GLCORE33`; AUTO selects
GLCORE33 for XP and D3D11 otherwise, while XP+D3D11 is rejected at configure
time. The GL implementation includes WGL setup/present/vsync, GLSL 330 shader
payloads, homogeneous depth, and native GL streaming-buffer injection with
partial updates and binding restoration. D3D11 remains intact.

VS2022 `v141_xp` GLCORE33 passes 118 zircon + 81 framework tests and 51/51 UI;
VS2013 passes 255 tests in both runners, VS2017/2019 pass 265 twice, and every
legacy runner passes 51/51 UI. Modern D3D11 passes 118 + 298 with `live=0`;
the ordinary VS2022 BGFX gate passes 221 + 305 with `live=0`. Full WSL GCC and
Clang each pass 221 + 303 with one expected NRI skip and 30 frames.

Only actual Windows XP imports/boot/rendering with a GL3.3-capable driver remain
unverified. Modern-host PE 5.02 and successful tests are not real-XP proof.
VS2026 is excluded until the owner's pending reboot and has no XP toolset.
See `doc/git/en/validation.md` for exact evidence.

1. Add `KOTEK_USE_WINDOWS_XP`/feature detection and keep C++17 code free of
   avoidable duplication; do not label the v141 compiler generally legacy.
2. Validate offline VS2017 and VS2019 `(v141_xp)` configurations and modern
   VS2022 generation using `-T v141_xp -DKOTEK_WINDOWS_XP=ON`.
3. Use the XP-compatible SDK and static-CRT/v141 dependencies; guard unsupported
   OS APIs and select replacements such as Sokol/OWN where required.
4. Build and run framework+zircon tests, editor/game boots, and UI workflows.
5. Do not require VS2026 for this leg: its installer on this machine does not
   expose `v141_xp`. VS2022 is the modern CMake validation host.

## K22 — functional unit-test coverage

1. Map every public class/function contract to existing proofs.
2. Add behavior, boundary/capacity, overflow, failure, backend-parity, and
   cross-module tests; keep heavy stress opt-in.
3. Maintain tests with behavior changes and check exact counts in both runners.

## K23 — standardized runtime flags

**Done (2026-12-26).** One bounded, repeatable parser now covers help/exec,
headless, size/monitor/mode/vsync, log file/level/sinks, seed/fixed step and
user-extensible debug groups. Invalid input warns and preserves safe values;
exact-argument, command and group capacities are named and guarded. GLFW/Win32,
bgfx/NRI/Sokol, spdlog/CUSTOM and the zircon game loop consume the config API.
Boost.Log has the corresponding implementation but no runtime claim: its
headers are absent from the current minimal dependencies (coverage is K4).

Seven framework tests cover defaults, conflicts, malformed input, repeated
parsing, capacity and a real OWN file sink; one zircon test covers the frame
clock and seeded PRNG. VS2022 passes 220 + 304, 51/51 UI and `live=0`; VS2013
passes 252 twice, VS2017/2019 pass 261 twice, WSL GCC/Clang pass 220 + 302 with
one expected NRI skip. Help and plugin-codegen terminal paths now perform
ordinary core shutdown and report `live=0` instead of leaking through `exit(0)`.
Exact logs are in `doc/git/en/validation.md`.

## K24 — finish mutable static-storage purge

1. Move logger and plugin registry mutable state into explicit owners while
   preserving module replacement and early boot behavior.
2. Fix UI-DLL logger forwarding and stale cross-module pointers.
3. Test repeated init/shutdown, plugin reload, and concurrent access.

## K25 — long-term API/ABI stability audit (last)

1. Finish K18/K19 and the supported platform/backend matrix first.
2. Curate module/game exports and document interface-extension, POD/handle,
   allocator, container, CRT, and namespace-rename rules.
3. Test old/new binary combinations and user replacements, including interfaces
   extended only through an ABI-safe extension mechanism.
4. Publish the supported stability guarantee and remaining platform-specific
   limitations; do not promise centuries of ABI compatibility without evidence.

## K26 — independent kotek.core.testing implementation

**Done (2026-12-20).** The bounded C++11 module and documented native contract
are complete. Parameterized/typed tests, mocks, death tests, filtering,
repetition and deterministic shuffle are implemented with linker descriptors,
fixed-storage type erasure and a bounded streaming subprocess runner. External
test/mocking packages and compatibility-named headers/API flags are removed.
Native, FullStatic, VS2013/2017/2019 and WSL GCC/Clang matrices pass with zero
native leaks; see [HISTORY.md](HISTORY.md) and `doc/git/en/validation.md`.

## K27 — process-wide leak accounting and zero-leak linkage matrix

**Done (2026-12-21).** The bounded OS-backed process tracker covers CRT/C++
allocation families, stacks, module registration/unload and failing leak probes.
FullStatic, GameKtk, all-zircon-DLL and explicit-plugin report zero live engine/
framework allocations and zero tracker errors. Release separately identifies
seven CRT residuals (682 bytes). WSL GCC/Clang pass 219 + 295 with one expected
NRI skip; ASan passes all UI workflows with only seven external graphics-loader
allocations (3,304 bytes). Death-test children alone disable LSan to preserve
intentional exit statuses; parents remain fully instrumented. See
[HISTORY.md](HISTORY.md) and `doc/git/en/validation.md`.

## K28 — minimize compiler-compatibility preprocessor branches

**Done (2026-12-26).** The focused compatibility-macro inventory fell from 326
to 315; zircon Z41 fell from 20 to 18. Avoidable C++20/C++17/legacy forks were
replaced by common implementations, with CRT differences centralized in the
native testing wrappers. Necessary alignment and string-view alias assertions
remain. VS2022, VS2013/2017/2019, WSL GCC/Clang and zircon's 51/51 UI checks
pass. VS2026 could not be rerun because its installation is incomplete and
requires a reboot; this environmental limitation is recorded in validation.
See `HISTORY.md` and `doc/git/en/validation.md`.

1. Inventory compatibility `#if/#ifdef/#elif` across kotek, classify each as a
   necessary OS/backend/feature guard or an avoidable language-version fork,
   and measure the before/after count by module without touching vendor code.
2. Refactor avoidable branches to one implementation using the oldest syntax
   that preserves semantics, API and performance. Extend existing keyword/
   type-trait/feature wrappers at one central point rather than duplicating
   conditions throughout consumers.
3. Remove parallel C++20/C++17/legacy implementations where common C++11-style
   templates, macros, types or algorithms are sufficient. Retain justified
   platform/architecture/backend guards and never sacrifice a required C++20
   capability merely to delete a branch.
4. Apply the same audit to zircon Z41 and new code reviews. Build modern C++20,
   VS2013/2017/2019 and WSL GCC/Clang, then run behavior and backend-parity
   tests to prove the refactor did not change semantics.



## K29 — WSL build-throughput investigation

1. Benchmark the same revision with source+build together on NTFS and native
   ext4; keep dependency placement controlled and run no concurrent builders.
2. Measure clean `-j4`/`-j8` configure, compile, link and memory use. Do not use
   mixed or repeated Ninja-log averages as proof of improvement.
3. Adopt only repeatable wall-time improvements without new dependencies. Keep
   exact logs and remove temporary copies; current build-only ext4 results show
   no speedup (see `doc/git/en/validation.md`).
