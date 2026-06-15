# 未完成任务检查清单 —— Throne 新 UI 迭代

**日期**：2026-06-15  
**分支**：`dev`  
**背景**：最近 20 个提交集中做了一波 Surge 风格的新 UI 改造（仪表盘、侧栏、设置页等）。本清单列出这一轮改造中尚未完成或仅有占位实现的项，按用户可见度和风险排序。

---

## 1. ⚠️ 设置页（SettingsPage）改动不保存 —— 最高优先级

- **现象**：`SettingsPage::saveSetting()` 已完整实现（`src/ui/SettingsPage.cpp:389-440`），但从头文件到全仓库都**没有任何地方调用它**。
- **影响**：用户在新的 Settings 页面修改的所有选项（端口、测试 URL、MUX、证书等）只是更新了 UI，不会落库/生效。
- **根因**：`src/ui/mainwindow.cpp` 里切到 Settings 页时只调用了 `loadSettings()`，没有连接 `saveSetting()`。
- **修复方向**：
  - 方案 A：在对应的 `QLineEdit`、`QCheckBox`、`QComboBox` 的 `editingFinished/clicked/currentIndexChanged` 信号上直接调用 `saveSetting()`。
  - 方案 B：添加显式 Save/Apply 按钮，点击时调用 `saveSetting()`，并持久化到 `SettingsRepo`。
- **验收标准**：修改设置后重启应用，设置保持最新；`saveSetting()` 在代码中被实际调用。

---

## 2. ⚠️ core 的 SetSystemDNS RPC 只在 Windows 上真正实现

- **现象**：
  - `libcore.proto:16` 声明了 `SetSystemDNS` RPC；C++ 客户端主动调用（`src/ui/mainwindow_rpc.cpp:669-671`）。
  - Go 侧真正的处理函数只存在于 `core/server/server_windows.go`。
  - `core/server/internal/sys/set_dns_stub.go` 在非 macOS 平台返回 `"not implemented for this OS"`。
  - `core/server/internal/sys/set_dns_darwin.go` 只有 macOS 实现，没有 Linux。
  - `core/server/dispatch.go:221-226` 对所有平台都无条件分发该方法。
- **影响**：在 macOS 以外的非 Windows 平台，设置系统 DNS 会失败；在最坏情况下，Go core 若在非 Windows 上注册 handler 缺失可能导致链接或运行时错误。
- **修复方向**：补齐 macOS 以外的平台 handler，或让 C++ 客户端在平台不支持时优雅降级；至少保证 Linux/macOS 的 `server.go` 调用链可用。
- **验收标准**：在 Windows/macOS/Linux 上都能成功调用 `SetSystemDNS` 或被明确禁用并提示用户。

---

## 3. 仪表盘延迟探测：ROUTER / PROXY 为占位值

- **现象**：
  - `src/ui/mainwindow.cpp:3637-3664` 的 `probeLatency()` 只探测了 INTERNET（TCP 连接 1.1.1.1:443）和 DNS（`QHostInfo::lookupHost`）。
  - 注释明确说明：*“ROUTER/PROXY stay placeholders (need ICMP / proxy-tunneled probe — add when worth it)”*。
  - ROUTER 延迟目前只有 Windows 实现（`Windows_PingGatewayMs()`，ICMP），macOS/Linux 始终显示 `--`。
  - PROXY 延迟始终传 `-1`。
- **影响**：新仪表盘上的网络介质/延迟卡片在非 Windows 平台 incomplete，`PROXY` 指标永远为占位。
- **修复方向**：
  - 非 Windows 通过 `QNetworkInterface` + 原始/辅助 socket 探测默认网关 RTT。
  - PROXY 延迟可通过向代理发起一次类似 `connectToHost` 的探测（如经核心 socks 出站连接 1.1.1.1:443）实现。
- **验收标准**：Dashboard 的四个延迟值在三大平台上都有合理值（失败时显示 `--`）。

---

## 4. 新页面（DNS / Policy / Rule）只是只读快照

- **现象**：
  - `DNSPage`（`src/ui/DNSPage.cpp`）在构造时快照 DNS 配置，注释说明*“DNS config changes need a relaunch to reflect”*。
  - Policy 页和 Rule 页都是把现有配置读出来展示，加一个按钮跳转到旧版管理对话框；它们本身不是可交互编辑器。
- **影响**：用户 Eric 新版本侧栏中只能看，不能在这些页面上直接增删改查。
- **修复方向**：取决于设计意图：
  - 当前阶段：**明确标注为只读快照**即可。
  - 完整实现：把 `DialogManageGroups` 和 `DialogManageRoutes` 的功能搬到新页面。
- **验收标准**：页面行为与设计意图一致，用户不会因不能编辑而感到困惑。

---

## 5. 仪表盘 Devices / 客户端计数始终为 0

- **现象**：`DashboardPage` 保存了 `m_devicesValue`，但 `MainWindow::UpdateDashboardConnStats()` 只计算连接数和不同进程数，devices 数没有实现。
- **影响**：Dashboard 上的设备数卡显示为 0 或 `--`。
- **修复方向**：在统计连接时按源 IP（或 proxy 的远程地址维度）去重求 distinct device count。
- **验收标准**：devices 值根据活跃连接实际变化。

---

## 6. mainwindow.ui 中存在未连接的孤儿 Action

- **现象**：`include/ui/mainwindow.ui` 中声明了以下 action，但 `src/ui/mainwindow.cpp` 没有把它们加入任何菜单或连接信号：
  - `menu_full_test`
  - `menu_move`
  - `menu_open_routing_manager`
  - `menu_profile_debug_info`
  - `menu_tcp_ping`
  - `menu_url_test`
  - `menu_copy_link`
- **影响**：这些 action 对当前用户不可见，但保留了旧版菜单的“僵尸入口”。
- **修复方向**：要么重新接入新 UI（比如侧栏或设置页的功能），要么从 `.ui` 文件中删除。

---

## 7. 代码中的 TODO / FIXME（非阻塞，但需要清理）

| 文件 | 行 | 内容 | 建议 |
|---|---|---|---|
| `src/configs/common/utils.cpp` | 49 | `useXrayVless()` TODO：需要用户可配置项 | 如果 xray-vless 已支持，移除 TODO；如不支持，加 setting item |
| `src/ui/profile/ProxyItem.cpp` | 40 | 删除 item 时是否需要回调 | 确认与 group/profile 的联动后补回调或删除注释 |
| `include/database/entities/RouteRule.h` | 138 | 是否给 route options 加 dial fields | 若不需要，删除 TODO |
| `core/server/internal/boxbox/box.go` | 236, 281, 408, 427 | 临时 context 注入和 panic 恢复 wrapper | 评估正确性后移除或替换为正式修复 |
| `src/sys/macos/AutoRun.cpp` | 57 | 启动登录代码 Nextcloud 复制 | 维护债，低优先级重构 |
| `src/database/entities/RouteRule.cpp` | 117, 140, 162 | magic number、sniffer 定制、JSON 字段常量 | 代码质量清理 |

---

## 8. 仓库/构建卫生问题

- **`.codegraph/` 未加入到 `.gitignore`**：目前工作树里有未跟踪的 `.codegraph/codegraph.db`（约 20MB），应加入 `.gitignore` 防误提交。
- **`protoc_install/` 已提交**：最近的兼容更新把完整本地 `protoc` 工具链提交进仓库，可能不是预期行为，需确认是否保留或改为下载脚本。
- **`build/` 已过期**：当前 `build/` 最后编译产物为 2026-05-24，而最新的新 UI 代码为 2026-06-14 提交，尚未被实际构建验证。重新 configure + ninja 可能会暴露最新改动中的编译/链接问题，尤其是跨平台 `#ifdef` 代码和新增 Windows 专用 latency helper。

---

## 推荐处理顺序

1. **先编译验证** —— 重新跑 CMake configure + ninja，确定新 UI 代码在目标平台上能否编译链接通过。
2. **SettingsPage 保存** —— 这是用户感知最明显的问题，应最先修复。
3. **SetSystemDNS 跨平台补全或优雅降级** —— 否则设置系统 DNS 在 Linux/macOS 上会失败。
4. **延迟探测补上台/PROXY 占位** —— 提升仪表盘完成度。
5. **清理 TODO、孤儿 action、.gitignore 和 protoc_install**。

---

## 验收清单（用于验证本轮改造是否真正完成）

- [ ] Settings 页面任何修改后重启仍保留。
- [ ] Windows/macOS/Linux 均能通过 RPC 设置/清除系统 DNS，或在不适配平台给出明确提示。
- [ ] Dashboard 在三大平台均显示 INTERNET / ROUTER / DNS / PROXY 延迟，失败时显示 `--` 而非常量占位。
- [ ] Dashboard 的 Devices 数随连接变化。
- [ ] 仓库不再包含 `.codegraph/` 这类本地工具文件作为未跟踪项。
- [ ] `protoc_install/` 的去留已确认。
- [ ] 重新构建通过且无明显新 warning。
