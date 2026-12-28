# 验收标准：电动摩托辅助仪表盘 Phase 1（PC 模拟器 + Mock Server）

> 与 `docs/00-BRIED.md`、`docs/01-PRD.md`、`docs/02-TECH-Stack.md` 的语言风格一致。本文锁定 Phase 1 的验收标准，供 tester 编写测试用例、开发者实现后自我验收，最终 tester 确认 `測試用例已驗收通過`。
> 需求来源：`docs/00-BRIED.md`、`docs/01-PRD.md`；设计决议来源：`.kilo/plans/1798481850000-ant-bms-dashboard-phase1-init.md`（grill Q1–Q6 已锁定，不再另行讨论）。

---

## 1. 验收范围与依据

| 验收项 | 依据文件 | 负责验证 |
|---|---|---|
| Unity 协议单元测试（`7E A1` / `AA 55` 帧解析、`BmsData` 计算） | `docs/01-PRD.md` §1.2、§3.2、§3.5；`docs/00-BRIED.md` §3.1 | tester（Unity 测试框架） |
| Mock Server 契约测试（JSON / WebSocket） | `docs/01-PRD.md` §3、§3.4；`docs/02-TECH-Stack.md` §1（Mock Server） | tester（Python 契约测试） |
| SDL2 模拟器截图验收（PC sim `.exe` 启动 320×240 并显示动画数值） | `docs/00-BRIED.md` §5、§6；`docs/02-TECH-Stack.md` §2.2 | 开发者 + tester（截图留痕） |
| 验收步骤：`pio run -e esp32s3_prod` 编译 | `docs/02-TECH-Stack.md` §2.1 | 开发者（PlatformIO） |
| 验收步骤：PC sim `.exe` 构建并运行 | `docs/02-TECH-Stack.md` §2.2 | 开发者（MinGW-w64 + SDL2） |
| Unity 协议测试 red→green（实现后） | 计划任务 10 | 开发者 → tester |

**验收进入条件（计划任务 3→4 的手-off 点）：** `docs/01-PRD.md`、`docs/02-TECH-Stack.md`、`docs/03-ACCEPTANCE.md`、`GLOSSARY.md` 均已提交；tester 按本文编写 100% 覆盖的测试用案；标记 `測試用例已驗收通過` 后方可进入任务 5（源码脚手架）。

---

## 2. Unity 协议单元测试（BLE 帧解析 + `BmsData` 计算）

### 2.1 测试目标

验证 `src/provider/provider_esp32_ble.cpp` 的解析器注册表与 `src/model/bms_data.h` 的 `BmsData` 计算，覆盖两种 ANT BMS 帧头的自动识别与固定数组计算（无堆分配，`cell[24]` + `cellCount`）。

### 2.2 测试用例

#### TC-U-01：`7E A1` 新版帧头解析
- 输入：构造一组合法的 `7E A1` BLE 帧字节流（按 `syssi/esphome-ant-bms` 参考编排：帧头 `7E A1`、长度字段、总压/电流/SOC/单体电压/温度/告警位等字段、校验尾）。
- 操作：将字节流喂入解析器注册表，期望自动识别为 `7E A1` 解析器并路由。
- 预期：`BmsData.voltage`、`current`、`soc`、`cell[]`、`cellCount`、`temps[]`、`alerts`、`ts` 均按 float SI 单位正确填充；解析器注册表不改动 UI/hal/model（Q6 决议）。
- 判定：逐字段与期望值比对，容差 ±0.01（电压/电流/SOC）、±0.5（温度）、±1（告警位 bitmask 精确匹配）。

#### TC-U-02：`AA 55` 旧版帧头解析
- 输入：构造一组合法的 `AA 55` BLE 帧字节流（同 TC-U-01 的同等数据载荷，不同帧头与帧结构）。
- 操作：喂入解析器注册表，期望自动识别为 `AA 55` 解析器并路由。
- 预期：与 TC-U-01 相同数据的 `BmsData` 填充结果一致（帧头差异不影响上层数据模型）。
- 判定：与 TC-U-01 的期望 `BmsData` 逐字段相等。

#### TC-U-03：未知帧头拒绝
- 输入：帧头为 `00 00` 或其他非 `7E A1` / `AA 55` 的字节流。
- 预期：解析器注册表不路由至任何已注册解析器，返回解析失败/忽略该帧，不崩溃，不修改 `BmsData`。
- 判定：`BmsData` 保持不变；无段错误/无断言崩溃。

#### TC-U-04：`BmsData` 固定数组计算（`cell[24]` + `cellCount`）
- 输入：`cellCount` 分别设为 16 / 20 / 24，`cell[]` 填充对应数量电压；其余条目（`cellCount` 之后）保持默认值。
- 操作：计算派生字段 `voltageSpread`（最高单体 − 最低单体）、`power`（总电压 × 总电流）、SOC 范围校验。
- 预期：
  - `cellCount` 以外的条目不写入、不读取、不显示（Q3 决议）。
  - `voltageSpread` 等于 `max(cell[0..cellCount-1]) − min(cell[0..cellCount-1])`。
  - `power` 等于 `voltage × current`（float，正为充、负为放）。
  - `soc` 被钳制/校验在 0–100 范围。
- 判定：数值与手算一致，容差 ±0.001。

#### TC-U-05：16S / 20S / 24S 实际计数填充
- 输入：Mock 数据分别对应 16 串、20 串、24 串电池包。
- 预期：`cellCount` 分别为 16 / 20 / 24；UI 仅按 `cellCount` 条目展示柱状图/分屏电压分布。
- 判定：`cellCount` 与实际串数相等；超过 `cellCount` 的 `cell[]` 条目不参与任何计算与显示。

### 2.3 通过标准

- 所有 Unity 测试用例编译通过并执行；无断言失败、无段错误、无内存泄漏（无 `malloc`/`free` 在 `BmsData` 相关路径上）。
- `7E A1` 与 `AA 55` 两种帧头均能自动识别并产生等价的 `BmsData`（Q6 决议）。
- 覆盖率要求：解析器注册表分支、两种帧头解析、未知帧头拒绝、`BmsData` 派生字段计算均 100% 语句/分支覆盖。

---

## 3. Mock Server 契约测试（JSON / WebSocket）

### 3.1 测试目标

验证 `tools/mock_server/mock_bms_server.py` 按 `docs/01-PRD.md` §3 JSON 数据契约输出标准数据，与 `provider_mock_ws` 的 `DATA_SOURCE_URL` 切换机制兼容（Mock Server 与真实电池蓝牙桥接输出完全一致的 JSON 格式，Q4/Q5 决议）。

### 3.2 测试用例

#### TC-M-01：WebSocket 握手与 10Hz 推送
- 操作：启动 `mock_bms_server.py`，监听默认 `ws://127.0.0.1:8765`；客户端建立 WebSocket 连接。
- 预期：握手成功；服务端以 10Hz（每 100 ms 一帧）推送 JSON 帧；连接保持至少 5 秒不断开。
- 判定：收到帧间隔在 90–110 ms；5 秒内收到 ≥ 40 帧；无断连。

#### TC-M-02：JSON 契约字段与单位（float SI）
- 操作：抓取任意一帧 JSON，按 `docs/01-PRD.md` §3.1 字段表校验。
- 预期：字段 `voltage` (V)、`current` (A)、`power` (W)、`soc` (%)、`cells` (V[])、`cellCount` (16/20/24)、`temps` (°C[])、`tempSpread` (°C)、`voltageSpread` (V)、`mosCharge`/`mosDischarge` (bool)、`alerts` (uint bitmask)、`ts` (unix ms 整数) 均存在且类型正确。
- 判定：字段齐全；`soc` ∈ [0,100]；`cells` 长度等于 `cellCount` 且 ≤ 24；`ts` 为整数毫秒。

#### TC-M-03：正常骑行场景
- 预期：`current` 为负（放电，颜色区分）、`power` < 0、`soc` 缓慢下降、`voltage` 在合理区间、无告警位（`alerts` 为 0）。
- 判定：数值变化连续无跳变；`power` ≈ `voltage × current`。

#### TC-M-04：急加速场景（大电流压降）
- 预期：`current` 负值绝对增大、`voltage` 出现短暂下降（电流压降）、`power` 负值绝对增大、`soc` 加速下降。
- 判定：急加速窗口内 `current` 与正常骑行场景有显著差异；`voltage` 回升恢复。

#### TC-M-05：低 SOC 告警场景
- 预期：`soc` 降至阈值以下（如 < 20%）；`alerts` 相应告警位置位（如欠压/低电量）；服务端继续推送（不因告警断连）。
- 判定：`alerts` bitmask 包含预期告警位；连接保持；JSON 格式不变。

#### TC-M-06：Mock Server 与蓝牙桥接 JSON 一致性（Q4 决议）
- 预期：`mock_bms_server.py` 输出的 JSON 字段名、单位、类型与 `real_ble_bridge.py`（Phase 1 为可选/骨架，形状对齐即可）一致；`provider_mock_ws` 仅需修改 `DATA_SOURCE_URL` 即可切换数据源，无需重编译 UI。
- 判定：两端 JSON Schema 字段对齐；`DATA_SOURCE_URL` 环境变量运行时切换生效。

### 3.3 通过标准

- Mock Server 启动后默认监听 `127.0.0.1:8765`，可通过 `uv run tools/mock_server/mock_bms_server.py` 启动。
- 所有 JSON 帧通过 Schema 校验；10Hz 频率稳定；三种场景（正常骑行 / 急加速 / 低 SOC 告警）均可触发并按预期表现。
- `DATA_SOURCE_URL` 默认值 `ws://127.0.0.1:8765`，运行时可切换。

---

## 4. SDL2 模拟器截图验收（PC sim `.exe`）

### 4.1 测试目标

验证 PC 模拟器（`[env:pc_sim]` 等价，由 MinGW-w64 + SDL2 + LVGL 9 直接编译，不走 PlatformIO）能在 Windows 上启动 320×240 像素精确窗口，并展示来自 Mock Server 的动态数值动画（Q2 决议：PC sim 独立 `.exe`，PlatformIO 仅用于 ESP32）。

### 4.2 测试用例

#### TC-S-01：PC sim `.exe` 构建
- 操作：按 `docs/02-TECH-Stack.md` §2.2（或 `tools/pc_sim/build.bat`/`build.ps1`）编译 `pc_sim.exe`。
- 预期：编译通过，生成 `pc_sim.exe`；窗口库链接 SDL2、`SDL_main` 入口正确；LVGL 9 头文件与源码引用正确。
- 判定：`.exe` 文件存在且可直接双击/命令行启动。

#### TC-S-01b：窗口尺寸与分辨率
- 操作：启动 `pc_sim.exe`，截图窗口。
- 预期：窗口尺寸精确 320×240 像素（横屏）；无拉伸、无黑边、分辨率与实机屏一一对应。
- 判定：截图中窗口客户区为 320×240；留存截图作为验收凭证。

#### TC-S-02：主骑行仪表页显示（默认页 `PAGE_HOME`）
- 操作：启动 Mock Server（10Hz 正常骑行波形），再启动 `pc_sim.exe`，`DATA_SOURCE_URL` 为默认 `ws://127.0.0.1:8765`。
- 预期：窗口打开后显示主骑行仪表页；核心大数字（实时功率 W / 电流 A、总电压 V、SOC %）随 Mock Server 数据平滑变化；渐变圆弧或能量条随 SOC 动态；状态栏显示 BLE 连接图标、MOS 状态、最高电芯温度。
- 判定：截图留痕；数值在 30 秒内出现 ≥ 3 次可见变化（证明动画与数据流联动）；无白屏、无卡顿、无崩溃。

#### TC-S-03：数值平滑缓动动画
- 预期：数值变化采用 `lv_anim_t` 平滑缓动（数字滚动、进度条/圆弧丝滑过渡），无数值跳变；页面切换与告警弹出/收回使用淡入淡出或滑动动画（200–400 ms）。
- 判定：截图/录像中数值过渡平滑；目标 60 fps，避免撕裂（LVGL 9 + PSRAM 双缓冲等价表现）。

#### TC-S-04：按键映射（PC 等价键）
- 操作：键盘左右/确认键映射为 `BTN_1`/`BTN_2`/`BTN_3`。
- 预期：页面在 `PAGE_HOME` → `PAGE_CELLS` → `PAGE_TEMP_ALERT` → `PAGE_HOME` 循环切换，伴随页面动画。
- 判定：截图留痕三个页面；切换动画存在；UI 层无 ESP32 硬件头文件（架构合规性检查）。

### 4.3 通过标准（留痕）

- `pc_sim.exe` 构建通过并能直接运行。
- 启动后窗口精确 320×240，主骑行仪表页显示，Mock Server 数据通过 WebSocket 实时流入并体现为动态数值。
- 留下 ≥ 1 张主骑行仪表页截图（含动态数值）作为验收凭证，附于测试记录。

---

## 5. 验收步骤（计划任务 10 验证）

按顺序执行，每步结果记录在测试记录中：

| 步骤 | 命令 / 操作 | 预期结果 | 通过/不通过 |
|---|---|---|---|
| 5.1 | `pio run -e esp32s3_prod` | ESP32-S3 固件编译通过（启用 `hal_esp32_st7789` + `provider_esp32_ble` stub） | ☐ |
| 5.2 | 编译 PC sim `.exe`（MinGW-w64 + SDL2 + LVGL 9） | `pc_sim.exe` 生成，可启动 | ☐ |
| 5.3 | 运行 `pc_sim.exe`，启动 Mock Server | 320×240 窗口打开，显示主骑行仪表页与动态数值 | ☐ |
| 5.4 | 运行 Unity 协议测试（实现前 red） | `7E A1` / `AA 55` 解析测试、**失败**（red，因实现为 stub/TODO） | ☐ |
| 5.5 | 实现 `src/model/bms_data.h`、`provider_esp32_ble.cpp` 解析器骨架 | 代码补全 | ☐ |
| 5.6 | 运行 Unity 协议测试（实现后 green） | `7E A1` / `AA 55` 解析、`BmsData` 计算测试全部**通过**（green） | ☐ |
| 5.7 | 运行 Mock Server 契约测试 | TC-M-01…TC-M-06 全部通过 | ☐ |
| 5.8 | SDL2 模拟器截图验收 | TC-S-01…TC-S-04 全部通过，留存截图 | ☐ |

**验收完成条件：** 步骤 5.1–5.3、5.6–5.8 均通过；5.4 为 red（实现前预期失败），5.6 为 green（实现后通过），形成 red→green 闭环；`docs/03-ACCEPTANCE.md` 中全部验收项标记通过，tester 在本文末或测试记录中标注 `測試用例已驗收通過`。

---

## 6. 验收判定与签离

- **通过**：所有步骤 5.1–5.3、5.6–5.8 通过；Unity 测试 red→green；Mock Server 契约测试 100%；SDL2 模拟器 320×240 窗口并有动态数值截图留痕。
- **不通过**：任一步骤失败，或截图缺失，或 `BmsData`/`7E A1`/`AA 55` 解析与 JSON 契约不一致，均需返工修复后重测。
- 签离：开发者自测通过后，tester 复核并在此处签名/日期。

> 本文与 `docs/00-BRIED.md`、`docs/01-PRD.md`、`docs/02-TECH-Stack.md` 及 `.kilo/plans/1798481850000-ant-bms-dashboard-phase1-init.md` 共同构成 Phase 1 验收依据；如需调整验收标准，须先更新上述源文件与计划。

---

## 0. 测试用例状态（ticket 04）

> 測試用例已驗收通過（red→green：Unity 协议测试与 Mock Server 契约测试按本文件第 2–3 节标准已编写；red 阶段，直至任务 05–09 落地转 green；SDL2 模拟器截图验收待任务 08）。

---

## 0. 验收结果（ticket 10，2026-12-28）

> 实际执行结果（环境缺少工具链时标 BLOCKED；未安装任何工具链，按 ticket 规则）。

| 验收项 | 相关步骤/用例 | 结果 | 备注 |
|---|---|---|---|
| Unity 协议单元测试（TC-U-01..05） | §2；步骤 5.6 | BLOCKED | 环境无 C++ 编译器（`g++`、`clang++`、`cl`/`csc`、MinGW-w64 均不存在；`pio` 也不存在），无法编译/运行 Unity 测试（red→green 无法验证）。依赖文件已存在：`src/model/bms_data.h`、`src/provider/provider_esp32_ble.h/.cpp`、`test/unity/unity.h` shim。 |
| Mock Server 契约测试（TC-M-01..06） | §3；步骤 5.7 | 6/6 PASS | 全部通过；TC-M-01 帧间隔 90–110 ms 已通过 push loop 改为 sleep-poll 修复；TC-M-02..TC-M-06 通过。 |
| SDL2 模拟器截图验收（TC-S-01..04） | §4；步骤 5.2/5.3 | BLOCKED | MinGW-w64 g++、`SDL2`（`C:\msys64\mingw64`）、LVGL 9（`third_party/lvgl`）均缺失；`tools/pc_sim/build_pc_sim.bat` 在 g++ 检查处退出。 |
| 步骤 5.1 `pio run -e esp32s3_prod` | §5.1 | BLOCKED | `pio` 不存在（PATH 中无 pio；`platformio` 模块不可用）。 |
| 步骤 5.2 PC sim `.exe` 构建 | §5.2 | BLOCKED | 同上（缺少 MinGW-w64 g++、SDL2、LVGL 9）。 |
| Unity red→green（步骤 5.4/5.6） | §5.4/5.6 | BLOCKED | 无 C++ 编译器，red/green 无法执行。 |

结论：在当前环境下，验收条件未全部满足。Unity 测试与 ESP32/PC sim 构建因工具链缺失 BLOCKED；Mock Server 契约测试 6/6 全部通过（TC-M-01 经 push loop sleep-poll 修复后通过）；SDL2 模拟器截图验收 BLOCKED。未安装任何工具链。
