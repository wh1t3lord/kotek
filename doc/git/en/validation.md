# Validation archive

Dated evidence and local log paths are preserved here. Logs remain in ignored
build trees. Later source changes require rerunning the affected leg.

## 2026-12-11 checkpoint

### Offline solutions and linkage

- Native static v120 Debug: 216 legacy tests twice and all 30 UI workflows;
  Release: all 30 workflows. Both configurations pass Play bake/start/stop and
  clean 30-frame game boots. Logs:
  `build_cli/vs13-static-{build,editor,game}-{debug,release}-final.log` and
  `build_cli/vs13-static-{editor,game}-{debug,release}-recheck.log`.
- Standalone-v120 Debug: 216 game + 192 framework tests; Release and Debug:
  all 30 workflows and clean 30-frame game boots. Fresh builds completed with
  zero errors. Logs:
  `build_cli/standalone-vs13-{build,editor,game}-{debug,release}-current.log`.
- Static VS2017/2019: zero-error builds, 225 Debug tests, all 30 workflows and
  clean game boots. Logs: `build_cli/vs{17,19}-static-*-final.log`. These runs
  predate the final graphics-only CMake edit.
- Offline generation now emits ONE solution per VS version with Debug/Release
  FullStatic/GameKtk/FullDLL/mixed/Custom configurations. VS2019 FullStatic
  builds and passes 225 tests twice plus all 30 UI workflows; GameKtk produces
  co-located `kotek.exe`/`game.ktk` and passes 225 + 201 tests plus all 30 UI
  workflows. Logs: `build_cli/offline-vs19/{static-build,static-game,static-ui,
  game-build,game-runtime,game-ui}.log`. The generator compiles with modern MSVC
  and native v120. FullDLL/mixed configurations are emitted for K18 validation
  but remain unsupported because of dependency/export/invocation cycles. Custom
  defaults to full-static and arbitrary per-project edits are user-owned.

### Modern configurations

- Final pre-push MSVC build exited 0; the bounded default boot passed
  218 zircon + 270 kotek tests and 30 frames with no failure/assert markers.
  Logs: `build_cli/pre-push-modern-build.log` and
  `build_cli/pre-push-modern-game.log`.
- Default, full-static, Math OWN and Math DXM Debug: 218 zircon + 270 kotek
  tests, all 30 UI workflows and clean game boots. Modern Release also passes
  all 30 workflows and a clean game boot.
- Static kotek + all-zircon-DLL Debug: 218 + 270 tests, all 30 workflows and a
  clean game boot. Logs:
  `build-shared/{validate-current,editor-current-final,game-current-final}.log`.
  UI-DLL logger forwarding remains K24 work.
- Full-static logs:
  `build-static-leg/{validate-current-final9,editor-current-final10,game-current-final}.log`.
- Explicit-plugin/static-game passes all 30 workflows and shuts down cleanly:
  `build-plugin/module-runtime-clean-{build,boot}.log`. Zero ktk_test cases is
  intentional in PLUGIN mode.
- NRI/D3D12 editor/game pass 218 + 270 tests and clean 30-frame boots, with
  meshlet and light-cluster GPU/CPU A/B checks:
  `build_cli/nri-{editor,game}-current-final.log`.

### WSL and host tools

- Final pre-push GCC and Clang builds both exited 0. Each compiler's bounded
  default boot passed 218 zircon + 268 kotek tests and 30 frames with no
  failure/assert markers. Logs: `build_cli/wsl-{gcc,clang}-pre-push-build.log`
  and `build_cli/wsl-{gcc,clang}-pre-push-game.log`.
- Earlier full GCC and Clang runs passed all 30 UI workflows and clean
  game/default boots. GCC also passed 109/109 focused container tests. Logs:
  `build_cli/wsl-{gcc,clang}-{editor,game,default}-final.log` and
  `build_cli/wsl-gcc-containers-final2.log`.
- The focused glTF external-buffer test and 21-case POSIX path/stem/iterator
  parity probe pass under both compilers. Linux game-module naming/deployment
  and bgfx X11 initialization are fixed; dependencies are local.
- Standalone-kotek modern CMake configuration also completed successfully
  (`build_cli/standalone-kotek-modern-configure.log`); this was a configure
  check, not another full build.

### Known gaps

- K18: full-SHARED and arbitrary mixed dependency cycles; full zircon PLUGIN.
- K19: `v141_xp` is installed for VS2017/2019/2022, but not offered by the
  VS2026 installer on this machine; XP validation is still pending.
- K17 / zircon Z36: Sokol editor UI exists, but scene-pass and framebuffer parity
  with bgfx is incomplete.
- K24: mutable static-storage purge, logger ownership and UI-DLL forwarding.
- K25 / zircon Z37: the graphics-development `game.ktk` export surface reached
  111,898 entries (81,587 functions + 30,311 data), above the 65,535 export-limit
  warning. Curate the public surface; do not hide the warning.
- No CI result exists for this checkpoint until it is committed and pushed.

## 2026-12-18 K9 allocation policy and offline auto-refresh

K9 removed the racy global-new tracker and retained ABI-compatible no-op entry
points. Every module disables per-module CRT debug-block tracking before C++
global constructors; native assertion presentation remains independent. Engine
config is deleted during shutdown instead of intentionally leaked.

- Modern MSVC: 3 focused tests, 273 framework + 218 zircon tests and all 51 UI
  workflows (`build_cli/k9-{build-6,focused-6,all-ui}.log`).
- Native assertion-enabled build: full compile/link (`build/k9-native-build.log`).
- VS2013: 220 legacy tests twice and all 51 workflows
  (`build_cli/k9-vs13-fullstatic-{build-3,ui}.log`).
- VS2017: 229 legacy tests twice and all 51 workflows
  (`build_cli/k9-vs17-fullstatic-{build,ui}.log`).
- VS2019 GameKtk: 229 framework + 204 game tests and all 51 workflows
  (`build_cli/k9-vs19-gamektk-{build,ui}.log`).
- WSL GCC and Clang: 218 zircon + 271 kotek tests and all 51 workflows each
  (`build-wsl-{gcc,clang}/k9-*`). Initial timing-sensitive UI failures passed on
  complete reruns without code changes; harness reliability remains Z14 work.

Every Windows CMake configure now builds the offline generator in the active
build tree and creates/refreshes VS2013/2017/2019 solutions with a shared lock.
The real configure emitted 124 projects per VS version; see
`build_cli/k9-auto-offline-configure.log` and
`build_cli/offline_solution_generator/logs/`.

Clean shutdown is not claimed as exhaustive leak detection; K27 owns the
process-wide leak matrix and Z40 the zircon fixes. Temporary offline output
trees were removed after validation.


## 2026-12-20 K26/Z39 testing framework and migration matrix

`kotek.core.testing` is now the only test/mocking framework. Its documented
native contract is in `src/kotek.core.testing/include/kotek_core_testing.h`.
Registration, parameterized/typed expansion, mocks, assertions and death tests
are covered by self-contained positive and negative suites; no external
reference framework is linked or required.

| Configuration | Verified result | Evidence |
|---|---|---|
| Standalone probe, modern MSVC | 23/23 tests | `build_cli/k26-final-probe-runtime.log` |
| Native GameKtk, tracker ON | 219 zircon + 297 framework; `live=0`, `errors=0`, exit 0 | `build_cli/k26-final-runtime-2.log` |
| Modern FullStatic, tracker ON | 219 zircon + 297 framework; `live=0`, `errors=0`, exit 0 | `build-static-leg/k26-runtime.log` |
| VS2013/v120 FullStatic | 244/244 in each runner, 30 frames, exit 0 | `build_cli/k26-vs13-fullstatic-runtime-2.log` |
| VS2017 FullStatic | 253/253 in each runner, 30 frames, exit 0 | `build_cli/k26-vs17-fullstatic-runtime.log` |
| VS2019 FullStatic | 253/253 in each runner, 30 frames, exit 0 | `build_cli/k26-vs19-fullstatic-runtime.log` |
| WSL GCC | 219 zircon + 295 framework, one expected NRI skip, exit 0 | `build-wsl-gcc/k26-final-runtime.log` |
| WSL Clang | 219 zircon + 295 framework, one expected NRI skip, exit 0 | `build-wsl-clang/k26-final-runtime-2.log` |

The deliberate native leak probe still returns 70 after the death-test child
exception (`build_cli/k26-leak-probe-{clean,leak}.log`). POSIX death output is
streamed instead of cached: a >12 KiB probe passes on both compilers and covers
start/end anchors, character classes and an absent pattern
(`build-wsl-clang/k26-stream-{gcc,clang}-runtime.log`). This fixed the real
verbose-boot failure without increasing runtime memory. The forbidden-package
guard was verified in `build_cli/k26-guard-test/configure.log`.

Temporary legacy output trees were removed after successful runs: `build-vs13`
(1.1 GB), `build-vs17` (1.2 GB), and `build-vs19` (796 MB). `build-static-leg`
is retained as a current native tree.


## 2026-12-20 Independent native API and implementation audit

The module uses immutable linker descriptors, bounded runner arrays,
fixed-storage matcher/action type erasure and a custom streaming subprocess
runner; no upstream implementation sources are vendored. Compatibility-named
headers, API flags and the external reference oracle were removed.

| Configuration | Result | Evidence |
|---|---|---|
| Standalone probe | 23/23 | `build_cli/native-testing-probe-runtime-2.log` |
| GameKtk | 219 + 297, `live=0` | `build_cli/native-testing-boot.log` |
| FullStatic | 219 + 297, `live=0` | `build-static-leg/native-testing-runtime.log` |
| VS2013 FullStatic | 244/244 twice | `build_cli/native-testing-vs13-{build,runtime}.log` |
| WSL GCC/Clang | 219 + 295, one expected NRI skip each | `build-wsl-{gcc,clang}/native-testing-runtime.log` |

No external test/mocking names remain in source or generated project files.
Temporary `build-vs13` (about 1.1 GB) was removed after preserving the logs.


## 2026-12-21 K27 process-wide leak matrix completed

- GameKtk, FullStatic and all-zircon-DLL pass 219 zircon + 297 framework tests
  and 51/51 UI workflows with `live=0`, `errors=0` and complete shutdown.
  Explicit-plugin reports `live=0` as well. Release passes the same tests with
  seven individually classified CRT residuals (682 bytes).
- WSL GCC and Clang each pass 219 + 295 with one expected NRI skip and clean
  shutdown. ASan passes those tests and all 51 UI workflows. Its only remainder
  is seven external Mesa/EGL/Vulkan-loader allocations (3,304 bytes), not engine
  or framework ownership.
- Death predicates, including exit code 7, pass because only death-test children
  disable ASan/LSan detection; parents retain full instrumentation. Mocking
  sequences are safe in both destruction orders. Main-thread splash and bounded
  Win32 polling fix the title double-free and initialization deadlock.
- Evidence: `build_cli/k27-splash-final-all-ui.log`,
  `build-static-leg/k27-splash-final-all-ui.log`,
  `build-k27-zircon-dll/k27-splash-final-all-ui.log`,
  `build-k27-plugin/k27-splash-final-editor.log`,
  `build-k27-release/k27-splash-final-runtime.log`,
  `build-wsl-{gcc,clang}/k27-death-child-runtime.log`, and
  `build-wsl-asan-gcc/k27-death-child-all-ui.log`. Final copies are also under
  `build_cli/k27-evidence`; temporary trees were removed after process checks.


## 2026-12-21 K2 offline v141_xp matrix

| Configuration | Verified result | Evidence |
|---|---|---|
| VS2022 gate, splash | 219 zircon + 297 framework tests; 30 frames; `live=0`, `errors=0`, exit 0 | `build_cli/k2-vs2022-gate-{build,boot}.log` |
| VS2022 gate after VFM changes | 219 + 297; 30 frames; `live=0`, `errors=0`, exit 0 | `build_cli/k2-vs2022-gate-{build-2,boot-2}.log` |
| VS2017 `(v141_xp)` FullStatic | Build success; 253 tests in both runners; 30 frames; exit 0 | `build_cli/k2-vs17-fullstatic-xp-{build,runtime}.log` |
| VS2019 `(v141_xp)` FullStatic | Build success; 253 tests in both runners; 30 frames; exit 0 | `build_cli/k2-vs19-fullstatic-xp-build-9.log`, `build_cli/k2-vs19-fullstatic-xp-runtime-2.log` |
| VS2017 `Debug-GameKtk (v141_xp)` | Full solution build; 253 + 227 tests; 30 frames; exit 0 | `build_cli/k2-vs17-gamektk-xp-{build,runtime}.log` |
| VS2019 `Debug-GameKtk (v141_xp)` | Full solution build; 253 + 227 tests; 30 frames; exit 0 | `build_cli/k2-vs19-gamektk-xp-build-3.log`, `build_cli/k2-vs19-gamektk-xp-runtime.log` |

All four `kotek.exe` files and both GameKtk `game.ktk` files report operating-
system/subsystem version 5.02. Evidence: `build_cli/k2-vs17-xp-headers.log`,
`build_cli/k2-vs19-xp-headers-2.log`, and
`build_cli/k2-vs{17,19}-gamektk-xp-headers-{exe,game}.log`.

Generation uses coherent SDK 8.1 headers, SDK 7.1A OS import libraries, the
v141 static dependency triplet, C++17/static containers and
`_WIN32_WINNT/WINVER=0x0501`. The subsystem is explicit, so MSB8030 is absent
from final logs. Root VS2017/2019 solutions have 24 configurations and
standalone kotek solutions have 12; VS2013 has no XP variants. XML checks pass
for root and standalone executable projects across all three IDE versions.

These are modern-host toolset results, not an actual Windows XP boot. The
current Sokol renderer is D3D11-only, and offline runners do not enable
`KOTEK_USE_MEMORY_TRACKER`; no unsupported XP-runtime or `live=0` claim is
made. Actual XP/backend/CMake work remains K19/Z38.

Temporary `build-vs17` (1.7 GB) and `build-vs19` (2.1 GB) trees were removed
after process checks. Logs remain in `build_cli`; free space is 124 GB.


## 2026-12-26 K23 standardized runtime flags

| Configuration | Verified result | Evidence |
|---|---|---|
| VS2022 full runtime | 220 zircon + 304 framework tests, 51/51 UI; `live=0`, `errors=0` | `build_cli/k23-full-boot.log`, `build_cli/k23-ui-all.log` |
| Parser and OWN logger | 7 framework tests + 1 zircon determinism test; `live=0` | `build_cli/k23-focused-tests.log` |
| Runtime integration | window sizes, ordered exec, custom log file, invalid values and exact fixed-step time | `build_cli/k23-runtime-flags.log`, `build_cli/k23-determinism-exact.log`, `build_cli/k23-invalid-boot.log` |
| Terminal startup actions | help and plugin-codegen exit 0 with `live=0` | `build_cli/k23-help.log`, `build_cli/k23-plugin-terminal.log` |
| VS2013 FullStatic | 252 tests in both runners; 30 frames; help exits 0 | `build_cli/k23-vs13-{build,runtime,help}.log` |
| VS2017 FullStatic | 261 tests in both runners; 30 frames | `build_cli/k23-vs17-{build,runtime}.log` |
| VS2017 Sokol/CUSTOM | 320x240, hidden/no-vsync; fixed 0.5 s produces 1500 ms in three frames | `build_cli/k23-vs17-flags.log` |
| VS2019 FullStatic | 261 tests in both runners; 30 frames | `build_cli/k23-vs19-{build,runtime}.log` |
| WSL GCC/Clang | each passes 220 zircon + 302 framework tests with one expected NRI skip; 30 frames | `build-wsl-{gcc,clang}/k23-{build,runtime}.log` |
| Standalone generation | VS2013/2017/2019 projects include `kotek_core_test_engine_config.cpp` and argument capacity 32 | `build_cli/k23-standalone-configure.log` |

The initial UI budget (3000 frames) was too small and failed explicitly; the
final 50000-frame safety cap allowed all 51 workflows to finish. WSL object and
binary timestamps are newer than the sources despite clock-skew warnings.
Offline legacy runners do not enable the process tracker, so no `live=0` claim
is made for them.

Boost.Log has the corresponding implementation, but its headers are absent from
the current minimal dependency set. No runtime claim is made and no dependency
was installed; that backend coverage remains K4.

Temporary `build-vs13`, `build-vs17`, `build-vs19` and
`build_cli/kotek-standalone` trees were removed after process checks. About
3.3 GB was reclaimed; free space is 122 GB. Cited logs were preserved.


## 2026-12-26 K19 modern-host XP matrix

Offline VS2017/2019 FullStatic XP pass 261 tests in both runners and 51/51 UI
workflows with PE 5.02. VS2022 Debug/Release FullStatic, GameKtk and
KotekStatic-ZirconDLL pass 115 zircon + 80 framework tests; all three Debug
layouts also pass 51/51 UI. Ordinary VS2022/VS2026 pass 220 + 304 with
`live=0`, `errors=0`. Zircon's `doc/git/en/validation.md` contains exact logs.

Offline generator backend macros now match ImGui sources. Sokol GPU stats use
owner-cached font-atlas memory instead of another DLL's ImGui context; the
mixed-DLL abort was reproduced, traced to `ImGui::GetIO()`, fixed and retested.
No actual Windows XP execution is claimed: current Sokol is D3D11-only and an
XP-capable renderer plus real-OS validation remain K19.

## 2026-12-26 K28 compiler-compatibility audit

The focused kotek compatibility-macro count decreased from 326 to 315; zircon
Z41 decreased from 20 to 18. Common C++11-compatible enum, UTF and native-test
formatting implementations replaced avoidable version forks. Necessary VS2013
alignment and C++20 string-view alias guards remain, and vendor code was not
rewritten.

| Configuration | Verified result | Evidence |
|---|---|---|
| VS2022 with zircon | 221 engine + 305 framework tests; 30 frames; `live=0`, `errors=0` | `build_cli/k28-vs22-runtime-test-arrays.log` in the zircon root |
| VS2022 editor UI | 51/51 workflows; `live=0`, `errors=0` | `build_cli/k28-vs22-ui-final.log` in the zircon root |
| VS2013 FullStatic | 253 tests in both runners; 30 frames | `build_cli/k28-vs13-runtime.log` |
| VS2017/2019 FullStatic | 263 tests in both runners on each; 30 frames | `build_cli/k28-vs{17,19}-runtime-arrays.log` |
| WSL GCC/Clang | Each passes 221 + 303 tests with one expected NRI skip; 30 frames; exit 0 | `build_cli/k28-wsl-{gcc,clang}-runtime.log`; GCC build uses `k28-wsl-gcc-build-arrays.log` |

The exact-name console and UTF conversion tests are included in these counts.
No real-XP claim is added by this audit; K19 remains limited to actual OS and
renderer work separately.

VS2026 could not be rerun because the local installation is incomplete and
requires a reboot. CMake rejects the generator before project compilation;
evidence is `build_cli/k28-default-build.log`. Its earlier 220 + 304 result is
not presented as current K28 coverage. Recheck after completing the IDE update
and rebooting the host.

Tracked C/C++ LOC remains 208,944 kotek and 165,989 zircon after recounting.

The superproject's temporary `build-z38-vs22`, `build-vs13`, `build-vs17` and
`build-vs19` trees were removed after process checks. Logs remain in
`build_cli`; approximately 34 GB was reclaimed (85 GB to 119 GB free).


## 2026-12-26 K19 selectable Sokol GLCORE33 backend

`KOTEK_SOKOL_BACKEND=AUTO|D3D11|GLCORE33` selects GLCORE33 for XP in AUTO mode
and D3D11 otherwise; XP+D3D11 fails at configure time. The GL backend includes
WGL context/present/vsync, GLSL 330 shader payloads, homogeneous depth, and
native GL dynamic CSG buffers with partial updates and binding restoration.
The D3D11/DXBC implementation remains available.

| Configuration | Verified result | Evidence in the zircon root |
|---|---|---|
| VS2022 `v141_xp` GLCORE33 | 118 zircon + 81 framework tests; 30 frames; 51/51 UI | `build_cli/k19-xp-gl-{build,runtime,ui}.log` |
| Modern Sokol D3D11 | 118 + 298; 51/51 UI; `live=0`, `errors=0` | `build_cli/k19-sokol-d3d-{runtime,ui}.log` |
| Ordinary VS2022 BGFX | 221 + 305; 30 frames; `live=0`, `errors=0` | `build_cli/k19-vs22-bgfx-runtime.log` |
| VS2013 GLCORE33 | 255 tests in both runners; 51/51 UI | `build_cli/k19-vs13-{runtime,ui}.log` |
| VS2017/2019 XP GLCORE33 | 265 tests in both runners on each; 51/51 UI on each | `build_cli/k19-vs{17,19}-{runtime,ui}.log` |
| WSL Clang | 221 + 303 with one expected NRI skip; 30 frames | `build_cli/k19-wsl-clang-{build,rebuild,runtime}.log` |

The inspected framebuffer is `build_cli/k19-xp-gl-framebuffer.bmp`; import logs
are `build_cli/k19-xp-gl-imports-{kotek,game}.log`. No D3D11/DXGI dependency is
present in the XP GL binaries, and `game.ktk` imports `OPENGL32.dll`.

Actual Windows XP and a real GL3.3-capable driver remain unverified. VS2026 is
deferred until the owner's reboot. The validated temporary VS trees were
removed after preserving logs, reclaiming approximately 40 GB.


### WSL build-throughput limitation

The zircon GCC experiment with only the build tree on native ext4 completed all
523 steps but did not demonstrate a speedup. Same-output Ninja-log comparison
was approximately 1.9–2.0x slower in command time with `-j8`; sources and
dependencies remained on `/mnt/d`, and the logs are not a controlled benchmark.
No optimization claim is made. A same-revision source+build filesystem and
`-j4`/`-j8` comparison remains pending. Exact figures are in zircon's
`doc/git/en/validation.md` under the same K19 section.


### Final VS2022 recheck

After the zircon test-only namespace-wrapper cleanup, a fresh VS2022 build and
runtime passed 221 zircon + 304 framework tests, completed 30 frames and exited
0. Evidence in the zircon root:
`build_cli/k19-vs22-final-{configure,build,runtime}.log`. This gate has the
process tracker off; the separate 221 + 305 `live=0` BGFX gate is the
tracker-enabled configuration.


The verified temporary `build-vs22-final` tree was removed, reclaiming 18 GB;
the zircon root retains all cited logs in `build_cli`.


## 2026-12-27 K19 final full WSL GCC gate

The original GCC tree with `KOTEK_NRI=ON` built all 140 remaining steps and
passed **221 zircon + 303 framework tests**, one expected NRI skip, 30 frames
and exit 0. Evidence in the zircon root:
`build_cli/k19-wsl-gcc-full-{build,runtime}.log`.

The reduced ext4 `KOTEK_NRI=OFF` experiment passed its available 207 + 298
tests but is not the full compatibility gate. Clang likewise passes 221 + 303
with one expected NRI skip and 30 frames
(`build_cli/k19-wsl-clang-{rebuild,runtime}.log`).


The temporary `/tmp/zircon-build-gcc-fast` experiment tree was removed after
log preservation; the maintained GCC/Clang, dependency and tool trees remain.


## 2026-12-27 validation cadence and VS2026-only check

Routine gates are VS2022/VS2013/VS2026 plus affected tests. VS2017/2019 and
BOTH WSL compilers now run with every configuration and complete UI coverage
after each ten completed implementation tasks, not after every task.

The VS2026-only check was blocked before compilation. `vswhere` still reports
`isComplete=false`, `isLaunchable=false`, `isRebootRequired=true`; CMake rejects
the instance as unknown to the Visual Studio Installer. Evidence in the zircon
root: `build_cli/vs26-check-configure.log`. No build or tests were run. This is
an environment blocker, not a source regression.
