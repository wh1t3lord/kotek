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
- Offline generation currently emits only full-static and static-kotek +
  explicit shared-`game.ktk` variants. It does **not** emit full-DLL or arbitrary
  per-module mixed solutions. Those variants remain K2/K18, blocked by real
  dependency cycles rather than by project-file syntax.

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
  `build-plugin/module-runtime-clean-{build,boot}.log`. Zero gtest cases is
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
- K19: `v141_xp` is not installed on the validation machine.
- K17 / zircon Z36: Sokol editor UI exists, but scene-pass and framebuffer parity
  with bgfx is incomplete.
- K24: mutable static-storage purge, logger ownership and UI-DLL forwarding.
- K25 / zircon Z37: the graphics-development `game.ktk` export surface reached
  111,898 entries (81,587 functions + 30,311 data), above the 65,535 export-limit
  warning. Curate the public surface; do not hide the warning.
- No CI result exists for this checkpoint until it is committed and pushed.
