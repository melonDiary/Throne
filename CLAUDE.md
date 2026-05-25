# CLAUDE.md

This file provides guidance to Claude Code (claude.ai/code) when working with code in this repository.

## Project Overview

Throne is a Qt6-based cross-platform GUI proxy utility (Windows/Linux/macOS). It is a continuation of the abandoned Nekoray project. The GUI is C++/Qt; the proxy engine ("Core") is a separate Go binary built around sing-box and xray-core. The two halves communicate over a local Unix/named-pipe socket using a custom length-prefixed RPC framing of protobuf messages.

## Build

The project has **two independent builds** that produce artifacts which are then combined for deployment:

### 1. Go core (`core/server/`)
Builds the proxy engine binary that gets shipped alongside the GUI.

```bash
# Generate protobuf bindings (required first time / after libcore.proto changes)
cd core/server/gen && protoc -I . --go_out=. --go-grpc_out=. libcore.proto && cd ../../..

# Build via the canonical script (sets all required build tags & CGO flags)
DEST=$PWD/deployment/<os>-<arch> GOOS=<os> GOARCH=<arch> ./script/build_go.sh
```

Build tags vary by platform — `script/build_go.sh` is authoritative. Linux/macOS require CGO; Windows mainline uses CGO_ENABLED=0 with `with_purego`. The `*legacy` GOOS values (e.g. `windowslegacy`, `darwinlegacy`) use a pinned legacy Go toolchain fetched from a custom GitHub release.

### 2. C++/Qt GUI
Standard CMake + Ninja. Requires Qt6 (Widgets, Network, LinguistTools, DBus) and a C++20 compiler.

```bash
mkdir build && cd build
# srslist.h is fetched at CI time from the routeprofiles repo's rule-set branch — needed for compile
curl -fLso srslist.h "https://raw.githubusercontent.com/throneproj/routeprofiles/rule-set/srslist.h"
cmake -GNinja -DCMAKE_BUILD_TYPE=RelWithDebInfo ..
ninja
```

Platform-specific CMake flags (from `.github/workflows/build.yml`):
- **Linux**: `-DCMAKE_EXE_LINKER_FLAGS="-static-libgcc -static-libstdc++"`
- **macOS**: `-DNKR_PACKAGE_MACOS=1 -DCMAKE_OSX_DEPLOYMENT_TARGET=10.15 -DCMAKE_OSX_ARCHITECTURES=<arm64|x86_64>`
- **Windows (legacy Qt 6.2)**: link uses `-static-libgcc` only

`INPUT_VERSION` env var is baked in as `NKR_VERSION`. `NKR_PACKAGE` / `NKR_PACKAGE_MACOS` toggles `NKR_CPP_USE_APPDATA` (stores config in OS appdata vs. cwd).

### Formatting & Translation
- C++ format: `./script/format_cpp.sh` (runs clang-format on tracked .cpp/.h, skipping `3rdparty`)
- Update translations: `./script/translate.sh` (invokes `cmake --build ./build --target update_translations`)

There is **no test target** in CMake and no Go test suite wired into CI — manual testing only.

## Architecture

### Two-process model: GUI ↔ Core

The C++ GUI process spawns the Go core binary as a child process. They communicate via a local socket whose name is passed to the core through the `THRONE_CORE_SOCKET` env var. The core uses `parentcheck` to exit if the GUI dies (Windows: `Wait()` on parent handle; Unix: periodic `kill -0` signal probe). The GUI's [api/RPC.cpp](src/api/RPC.cpp) tears down and replaces the socket on core restart while keeping the `Client` object stable so worker threads never see a dangling pointer.

**Wire protocol** (see header of `src/api/RPC.cpp` for the bit-level spec): custom length-prefixed framing over QLocalSocket, NOT gRPC over the wire. Payloads are protobuf messages defined in [core/server/gen/libcore.proto](core/server/gen/libcore.proto). Both sides import the generated bindings (`libcore.pb.h` / `gen/`). The `LibcoreService` proto service definition is the source of truth for available RPCs — when adding/changing a method, edit the proto, regenerate Go bindings, and implement on both sides.

### C++ layout (`include/` headers, `src/` impls — mirrored trees)

- **`ui/`** — Qt widgets. [`mainwindow`](include/ui/mainwindow.h) is the central controller; per-protocol profile editors live in `ui/profile/edit_<proto>.{h,cpp,ui}`; group/route/settings dialogs in their respective subdirs. [`mainwindow_rpc.cpp`](src/ui/mainwindow_rpc.cpp) is the GUI-side RPC orchestration split out from the main window logic.
- **`configs/`** — Outbound config models per protocol (`outbounds/<proto>.{h,cpp}`) + shared building blocks (`common/`: TLS, DialFields, multiplex, transport). [`generate.cpp`](src/configs/generate.cpp) assembles the final sing-box JSON config from a profile graph (with chain support). `sub/` handles subscription parsing (`GroupUpdater`, `clash.cpp`, `warp.cpp`).
- **`database/`** — SQLite via vendored SQLiteCpp. `DatabaseManager` owns four repos (Profiles, Groups, Routes, Settings). Global singleton: `Configs::dataManager`. Entities live in `database/entities/`.
- **`api/`** — RPC client to the Go core (`Client` class, single instance).
- **`stats/traffic/`** — `TrafficLooper` polls `QueryStats` on a timer for traffic charts.
- **`sys/`** — Platform-specific code split into `windows/`, `linux/`, `macos/`. `Process.cpp` is cross-platform shell.
- **`global/`** — `Configs::dataStore` global settings, HTTP helper, country/device detection.

### Go core layout (`core/server/`)

- [`main.go`](core/server/main.go) — Entrypoint. Connects back to the GUI socket, then enters `runDispatch`. Has a 1.5 GB heap watchdog that panics if exceeded.
- [`dispatch.go`](core/server/dispatch.go) — Reads RPC frames from the socket, dispatches to handlers implementing the `LibcoreService` proto methods.
- `internal/boxmain/`, `internal/boxbox/`, `internal/boxdns/` — sing-box wrappers and DNS plumbing.
- `internal/xray/` — xray-core integration (optional, gated by `need_xray` in `LoadConfigReq`).
- `internal/distro/all` — blank import that pulls in all sing-box outbound/inbound implementations.
- `ipc/` — Per-OS socket connect logic (`ipc_unix.go`, `ipc_windows.go`, `ipc_peer_darwin.go`, `ipc_peer_linux.go`).
- `parentcheck/` — Parent-process liveness watchdog.

### Resources & UI files

- `res/` — Qt resource files (`.qrc`), icons, fonts, translations (`zh_CN.ts`, `fa_IR.ts`, `ru_RU.ts`).
- `.ui` files are Qt Designer XML; Qt's `AUTOUIC` generates `ui_*.h` headers automatically. Do not edit the generated headers.

### Adding a new protocol

A protocol typically requires changes in all of these places (look at any existing proto, e.g. `trojan`, for the template):
1. `include/configs/outbounds/<proto>.h` + `src/configs/outbounds/<proto>.cpp` — the config model.
2. `include/ui/profile/edit_<proto>.{h,ui}` + `src/ui/profile/edit_<proto>.cpp` — the editor dialog.
3. Wire-up in [`generate.cpp`](src/configs/generate.cpp) so the protocol can be emitted into sing-box JSON.
4. Subscription/share-link parsing in `src/configs/sub/GroupUpdater.cpp` if applicable.
5. Add all new sources to [`CMakeLists.txt`](CMakeLists.txt) `PROJECT_SOURCES` — this project does NOT glob, every file is listed explicitly.

### Vendored third-party (`3rdparty/`)

`QHotkey`, `SQLiteCpp`, `fkYAML`, `quirc` (QR decoding), `simple-protobuf`, `qv2ray` UI snippets, `WinCommander` (Windows admin elevation helper). Don't reformat these — `format_cpp.sh` explicitly skips this directory.

## Conventions

- C++20, Qt6 only. UNITY_BUILD is on — be cautious with anonymous namespaces and `using` directives at file scope; they leak across translation units in unity mode.
- All sources are explicitly listed in `CMakeLists.txt` (no globbing). New files must be added there.
- Headers in `include/`, impls in `src/`, with parallel directory structure.
- The `Configs::` namespace covers config models, database, and the global data store.
- Platform-specific code is `#ifdef`-gated in shared files and routed to `src/sys/<platform>/` for substantial pieces, selected via `cmake/<platform>/<platform>.cmake`.

## Release / deploy

`script/deploy_<platform>.sh` produces the final shipping bundle by combining the Go artifacts (downloaded from the `build-go` CI job) with the freshly built Qt app. On macOS the bundle is `Throne.app` populated with `macdeployqt`, ad-hoc codesigned, and stripped. The Go core for Linux/Windows is shipped alongside a prebuilt `updater` binary fetched from the `throneproj/updater` releases.
