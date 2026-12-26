# kotek

[![build](https://github.com/wh1t3lord/kotek/actions/workflows/build.yml/badge.svg?branch=main)](https://github.com/wh1t3lord/kotek/actions/workflows/build.yml)
[![modules](https://github.com/wh1t3lord/kotek/actions/workflows/modules.yml/badge.svg?branch=main)](https://github.com/wh1t3lord/kotek/actions/workflows/modules.yml)
[![tests](https://github.com/wh1t3lord/kotek/actions/workflows/tests.yml/badge.svg?branch=main)](https://github.com/wh1t3lord/kotek/actions/workflows/tests.yml)
[![matrix](https://github.com/wh1t3lord/kotek/actions/workflows/matrix.yml/badge.svg)](https://github.com/wh1t3lord/kotek/actions/workflows/matrix.yml)
[![kotek LOC](https://img.shields.io/badge/kotek%20C%2FC%2B%2B%20LOC-216k-blue)](https://github.com/wh1t3lord/kotek)
[![zircon LOC](https://img.shields.io/badge/zircon%20C%2FC%2B%2B%20LOC-171k-blue)](https://github.com/wh1t3lord/zircon)

kotek is a modular C++ framework for building game engines and real-time
applications. It is the foundation of a layered stack — **kotek** (core
framework) → **zircon** (game engine) → game content — and is equally suited to
tools, simulations, and other real-time software.

For non-specialists: kotek is the carefully engineered groundwork that lets a
team build an engine of their own — and replace any part of it later without
breaking what already works.

## The stack at a glance

| Layer | Contract | Consumer choice |
|---|---|---|
| **kotek** | Narrow `ktkI*` interfaces, switchable aliases, four-entry module lifecycle, generated manifests | Register another implementation, load a plugin, or replace everything |
| **zircon** | Engine-level proof: ECS, editor/game sessions, rendering, resources, CSG, localization | Use as `game.ktk`, replace its modules, or add a higher layer |
| **Game content** | Business logic isolated from framework and engine internals | Build a product without forking the lower layers |

## Framework map

| Subsystem | Provided implementations and contracts |
|---|---|
| Containers | ETL static, bounded hybrid, and dynamic aliases; legacy compilers use static-only ETL |
| Memory | Bounded allocation, owner-scoped lifetimes, process-wide leak accounting, cross-CRT rules |
| Data | OWN/Boost.JSON, packed and plain files, zlib archives, streaming VFM, embedded defaults |
| Platform | GLFW/Win32 windows, input, runtime flags, OS-specific code behind platform macros |
| Rendering/UI | bgfx, Sokol, NRI, ImGui; shared render-graph glue without duplicating vendor state |
| Testing | Independent `kotek.core.testing`, behavior/stress suites, no third-party test framework |
| Build | CMake for VS2022+, generated VS2013/2017/2019 solutions, C++17/static-only XP presets |

See [HISTORY.md](HISTORY.md) for verified implementation history and
[TASKS.md](TASKS.md) for remaining work. Full-DLL/arbitrary mixed layouts and
actual Windows XP execution are not presented as completed support.

## What kotek standardizes

<p align="center">
  <img src="doc/git/architecture-layers.svg" alt="kotek layered architecture — game content on zircon on kotek on platform" width="780"/>
</p>

- **Interface-first modularity.** Every subsystem — math, logging, JSON,
  containers, windowing, rendering, video, memory — sits behind a small, stable
  interface. Implementations can be re-registered at initialization or replaced
  at runtime by dropping a DLL into `plugins/`, with no changes to dependent
  code. The interface surface is designed to remain unchanged for decades: code
  written against kotek is not meant to become legacy.
- **Switchable backends, with a no-dependency floor.** Modules ship with
  backends built on widely adopted, community-proven libraries (GLM, DirectXMath,
  bgfx, spdlog, Boost, dav1d) **and** with kotek's own zero-dependency
  implementations — its own streaming JSON parser, its own logger, its own Win32
  window backend, its own math. Users may also register their own libraries
  without forking the framework.

<p align="center">
  <img src="doc/git/module-backends.svg" alt="the backend matrix — every module offers proven open-source backends, kotek's own zero-dependency implementation, and user implementations" width="860"/>
</p>

- **Three explicit memory models for containers.** Static (fixed capacity, never
  reallocates), hybrid (bounded buffer, grows only when permitted), and dynamic —
  selected at configure time. Moving between a PC budget and a console/embedded
  budget becomes a build flag, not a rewrite.

<p align="center">
  <img src="doc/git/containers.svg" alt="the three container memory models — static, hybrid, dynamic" width="860"/>
</p>
- **A complete output matrix.** The same source builds as one static
  executable, as per-module static/shared mixtures, or as runtime-loadable
  plugins — including the classic layout of a launcher executable plus a single
  game module. (Full dynamic linking is a documented limitation: the module
  graph is intentionally being decoupled toward it.)

<p align="center">
  <img src="doc/git/output-matrix.svg" alt="the linkage matrix — all-static, default launcher+engine, mixed per-module, plugin override" width="860"/>
</p>
- **A C++/CMake-only toolchain.** No Python, no scripting languages, no
  external generators: every tool in the pipeline is written in C/C++ and built
  by CMake.
- **No exceptions, explicit diagnostics, bounded memory.** Error handling is
  assert/status-based; capacities are named compile-time constants; streaming is
  preferred over materializing data in RAM.

## Why it is interesting

- **For experienced engineers:** the discipline is the point — interface
  stability treated as a design constraint, cross-module memory rules written
  down and enforced, and a backend matrix that is compile-tested on CI rather
  than promised.
- **For students and self-taught developers:** the repository is a readable
  reference architecture of how an engine framework is structured — every
  abstraction exists because a concrete problem demanded it, and the reasoning
  is documented in the repository (`AGENTS.md`, module by module).
- **For teams and managers:** replaceability removes both vendor lock-in and
  abandonment risk. If upstream development of any module — or of kotek itself —
  stops, a community or a team can maintain that part as a plugin without
  waiting for anyone's permission or roadmap.

## How it differs from popular game engines

Unity, Unreal, and Godot are complete production engines with editors, content
pipelines, and marketplaces. kotek is not a competitor to them in features; it
is the layer such products are built *on*. It is closer in spirit to a standard
library for engine construction: smaller, stricter, dependency-lean, designed
for constrained hardware, and committed to never breaking its consumers. If the
goal is to ship a game next quarter, a full engine is the right choice. If the
goal is to *build* an engine, port a classic game, teach engine architecture, or
own the entire stack down to the allocator — that is the problem kotek exists
to solve.

## Status and verification

Windows-first, with portable backend boundaries for other desktop, console,
and embedded targets. Every module is compile-tested in isolation on CI and the
backend matrix builds nightly. Local verification on **2026-12-27**:

| Configuration | Result |
|---|---|
| VS2022 with zircon | 221 engine + 305 framework tests, 51/51 UI, `live=0` |
| VS2026 with zircon | Previous gate: 220 + 304; the K28 rerun awaits completion of the pending IDE update/reboot |
| WSL GCC / Clang | 221 engine + 303 framework tests on each, one expected NRI skip, 30 frames |
| VS2022 `v141_xp` GLCORE33 | 118 engine + 81 framework tests, 51/51 UI, OPENGL32 imports |
| Modern Sokol D3D11 | 118 engine + 298 framework tests, 51/51 UI, `live=0` |
| Offline VS2013/2017/2019 GLCORE33 | 255 / 265 / 265 tests in both runners; 51/51 UI on each |

Full-DLL/arbitrary mixed layouts remain under K18 validation. Sokol AUTO
selects GLCORE33 for XP and D3D11 otherwise. XP results come from a modern
Windows host, not an actual Windows XP boot with a GL3.3-capable driver.

## Building

Modern builds require a C++20 compiler and CMake 3.21+.

```bash
git clone https://github.com/wh1t3lord/kotek.git
cd kotek
cmake -S . -B build
cmake --build build --config Debug --parallel 4
cmake -S . -B build-help -DKOTEK_HELP=ON
```

`KOTEK_HELP` prints the supported options without doing the heavy build.
CMake accepts Visual Studio 2022+ generators. Every Windows configure also
builds the bounded C++ offline generator and refreshes one solution each for
VS2013, VS2017, and VS2019; VS2017/2019 include C++17/static-only `v141_xp`
configurations. The zircon superproject additionally exposes isolated modern
output presets under `p/<id>`.

## Documentation map

| Document | Contents |
|---|---|
| [AGENTS.md](AGENTS.md) | Module, container, linkage, backend, and compatibility rules |
| [TASKS.md](TASKS.md) | Remaining work and implementation plans |
| [HISTORY.md](HISTORY.md) | Dated verified changes |
| [configuration.md](doc/git/en/configuration.md) | Dependencies, CMake options, offline solutions, testing |
| [validation.md](doc/git/en/validation.md) | Exact verification matrices and log paths |

## LOC metric

The badges show rounded tracked C/C++ LOC, measured on **2026-12-26**:
**215,566** lines for kotek and **171,154** for zircon. Counts include C, C++
and inline sources in each repository, excluding `external/`, `vcpkg/`,
`nuget/`, `ide/`, and ignored build trees. kotek is counted once in its own
repository, not again as zircon's submodule. Recount before publishing so the
badges stay current.

## About the author

kotek — and the zircon engine built on it — is designed and implemented by a
single engineer ([wh1t3lord](https://github.com/wh1t3lord)): the architecture,
the module and plugin systems, the container library, the build and CI
infrastructure, and the test suites. The project represents sustained,
deliberate systems work: interfaces designed to outlive their implementations,
embedded-grade memory discipline, and a consistent refusal of convenience
dependencies. The name means "cat"; the engineering is entirely serious.
