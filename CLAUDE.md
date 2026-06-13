# CLAUDE.md

This file provides guidance to Claude Code (claude.ai/code) when working with code in this repository.

## What this is

Throne (formerly Nekoray) is a Qt6 desktop GUI proxy client. It is two cooperating
programs in one repo:

- **C++ Qt6 GUI** (repo root, built with CMake) — the user-facing app.
- **Go core** (`core/server/`, module `ThroneCore`) — wraps [sing-box](https://github.com/SagerNet/sing-box)
  and [xray-core](https://github.com/xtls/xray-core) to actually run the proxy/TUN.

The GUI spawns the core as a **child process** and talks to it over a local socket.
Understanding this GUI⇄core split is the key to navigating the codebase.

## Building

The Go core and C++ GUI build separately.

### Go core

`script/build_go.sh` drives the build; it is parameterized by environment variables
(see `.github/workflows/build.yml` for the canonical invocation):

```sh
GOOS=windows GOARCH=amd64 DEST=/abs/path/to/output ./script/build_go.sh
```

It runs `protoc` on `core/server/gen/libcore.proto` first, then `go build` with a large
`-tags` set (`with_gvisor`, `with_quic`, `with_wireguard`, `with_tailscale`, …). It also
downloads the `updater` binary and (on Windows non-legacy) `libcronet.dll` into `$DEST`.
`GOOS` values ending in `legacy` (e.g. `windowslegacy`) use a pinned older Go toolchain.

### C++ GUI

Standard CMake + Ninja, C++20, Qt6 (`Widgets Network DBus LinguistTools`):

```sh
mkdir build && cd build
curl -fLso srslist.h "https://raw.githubusercontent.com/throneproj/routeprofiles/rule-set/srslist.h"
cmake -GNinja -DCMAKE_BUILD_TYPE=RelWithDebInfo ..
ninja
```

Critical gotchas:
- **`srslist.h` must exist in the build directory before configuring.** `include/global/Configs.hpp`
  does `#include <srslist.h>`; it is *not* in the repo and must be fetched from the
  `routeprofiles` repo (rule-set branch) as shown above. Builds fail without it.
- **Clone with submodules** (`git submodule update --init --recursive`). `3rdparty/` vendors
  simple-protobuf, QHotkey, SQLiteCpp, fkYAML, quirc, etc.
- The release version string comes from the `INPUT_VERSION` env var (becomes `NKR_VERSION`).
- `UNITY_BUILD` is ON; AUTOUIC/AUTOMOC/AUTORCC are ON.
- Platform CMake lives in `cmake/{windows,linux,macos}/`; deploy scripts in `script/deploy_*.sh`.

### Protobuf — generated twice from one file

`core/server/gen/libcore.proto` is the single RPC contract, compiled for both sides:
- **Go**: `protoc --go_out --go-grpc_out` inside `build_go.sh` → `libcore.pb.go`, `libcore.pb.protorpc.go`.
- **C++**: `cmake/myproto.cmake` runs `spb_protobuf_generate_cpp` (the vendored
  **simple-protobuf**, not standard protobuf) at configure time into the `myproto` target.

If you change `libcore.proto`, both sides must be regenerated.

## Formatting

`script/format_cpp.sh` runs `clang-format -i` over all tracked `.cpp`/`.h` files except `3rdparty/`.

## Architecture

### GUI ⇄ core IPC (read this before touching `src/api/` or `core/server/`)

The GUI does **not** use gRPC-over-network. It uses a custom length-prefixed, request-ID
multiplexed protobuf framing over a single local socket (QLocalSocket / named pipe on
Windows, unix socket elsewhere). The wire format is documented identically in two places —
keep them in sync:
- C++ side: `src/api/RPC.cpp` (`LocalSocketChannel`, `Client`)
- Go side: `core/server/dispatch.go` (`runDispatch`)

Lifecycle details that matter:
- `Configs_sys::CoreProcess` (`src/sys/Process.cpp`, a `QProcess` subclass) launches the core,
  passing the socket name via the `THRONE_CORE_SOCKET` env var.
- The core monitors its parent and exits if the GUI dies (`core/server/parentcheck/`).
- `defaultClient` (C++) is created **once and never recreated**. On core restart only the
  underlying connection is swapped via `Client::Reconnect()`, so worker threads holding
  `defaultClient` never touch freed memory. Respect this invariant.
- The RPC service surface is `LibcoreService` in `libcore.proto` (Start/Stop/Test/QueryStats/
  ListConnections/SetSystemDNS/SpeedTest/IPTest/…). GUI call sites are mostly in
  `src/ui/mainwindow_rpc.cpp`.

### Config generation

A user's proxy is stored as a `Profile` entity and turned into a sing-box JSON config by
`src/configs/generate.cpp`. Per-protocol outbound serialization lives in
`src/configs/outbounds/` (one file per protocol: vmess, vless, trojan, hysteria, tuic, …).
Shared building blocks (TLS, transport, multiplex, DialFields) are in `src/configs/common/`.
Xray-specific variants are the `xray*` files. Subscription parsing/import is in
`src/configs/sub/` (`GroupUpdater`, `clash`, `warp`).

### Persistence

SQLite via the vendored **SQLiteCpp**. `src/database/` is a repository-pattern layer:
`DatabaseManager` + `ProfilesRepo`/`GroupsRepo`/`RoutesRepo`/`SettingsRepo` over entities in
`database/entities/` (`Profile`, `Group`, `RouteProfile`, `RouteRule`).

### UI

Qt Widgets. `src/ui/mainwindow.cpp` is the hub; per-protocol editor dialogs are
`src/ui/profile/edit_<protocol>.{cpp,ui}`. Settings/route/group dialogs are under
`src/ui/setting/` and `src/ui/group/`. Theme/icons in `src/ui/setting/`.

### Platform-specific code

`src/sys/{windows,linux,macos}/`. Notable: TUN mode and System DNS need elevated privileges
(SUID/cap on Linux, handled via `LinuxCap.cpp`/`systemChecks.cpp`; DBus is a link dependency).
The core's networking internals (`core/server/internal/`) also have `_windows`/`_linux`/`_darwin`
files, especially `boxdns/` for system DNS management.

## CI / releases

`.github/workflows/build.yml` is `workflow_dispatch`-only. It builds the Go core across a 9-entry
OS/arch matrix (incl. legacy targets), caches it, then builds the C++ GUI across an 11-entry
Qt/platform matrix, then packs installers (NSIS for Windows, `pack_debian.sh` for .deb) and
publishes via `ghr`. There is no automatic CI on push/PR.
