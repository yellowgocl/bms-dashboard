# 术语表（GLOSSARY）

本文为 `ant-bms-dashboard` Phase 1 项目的域术语表，与 `docs/00-BRIED.md`、`docs/01-PRD.md`、`docs/02-TECH-Stack.md`、`docs/03-ACCEPTANCE.md` 语言风格一致。新增术语须在此处补充，并同步更新相关文档引用。

---

## 1. 核心域术语

| 术语 | 含义 | 代码/文档引用 |
|---|---|---|
| **BmsData** | 统一电池数据模型结构体。固定数组 `float cell[24]` + `uint8_t cellCount`（无堆分配，Q3 决议），包含总电压、总电流、实时功率、SOC（0–100）、单体电压数组、温度数组、电压/温度压差、MOS 充放电状态、保护告警位 bitmask、unix ms 时间戳及连接状态。UI 层仅订阅/读取该结构体刷新画面，与 `src/ui/` 完全解耦。 | `src/model/bms_data.h`；`docs/01-PRD.md` §1.3、§3.2 |
| **provider** | 数据源提供层（无缝切换点）。PC 端 `provider_mock_ws` 通过 WebSocket/UDP/HTTP JSON 连接 Mock Server（由环境变量 `DATA_SOURCE_URL` 指定，运行时切换）；ESP32 实机端 `provider_esp32_ble` 通过 NimBLE-Arduino 直连 ANT BMS、拼接帧并解析。两端对 UI 层输出完全一致的 `BmsData`。 | `src/provider/`；`docs/00-BRIED.md` §3.1、§3.2；`docs/01-PRD.md` §3.4 |
| **hal** | 硬件与显示抽象层。通过 `platformio.ini` 编译宏自动切换：PC 端 `hal_pc_sdl.cpp` 使用 SDL2 弹出 320×240 窗口模拟屏幕，键盘映射物理按键；ESP32-S3 端 `hal_esp32_st7789.cpp` 使用 LovyanGFX（DMA）驱动 ST7789V 屏与实体 GPIO 按键。 | `src/hal/`；`docs/00-BRIED.md` §3.1；`docs/02-TECH-Stack.md` §1 |
| **pc_sim** | PC 模拟器构建目标/产物。由 MinGW-w64 + SDL2 + LVGL 9 源码直接编译为 Windows 原生 `.exe`（**不走 PlatformIO**，Q2 决议），窗口尺寸精确 320×240，数据源由 `DATA_SOURCE_URL` 控制（默认 `ws://127.0.0.1:8765`）。与 ESP32 固件共用 100% 同一套 LVGL UI 代码。 | `docs/02-TECH-Stack.md` §2.2；`docs/01-PRD.md` §1.4 |
| **esp32s3_prod** | ESP32-S3 固件 PlatformIO 构建环境（`[env:esp32s3_prod]`），PlatformIO 唯一编译目标。启用 `hal_esp32_st7789` + `provider_esp32_ble`，面向 ESP32-S3-N8R2/N16R8 + ST7789V 实机；命令 `pio run -e esp32s3_prod`。 | `platformio.ini`；`docs/02-TECH-Stack.md` §2.1 |
| **7E A1** | ANT BMS 新版 BLE 协议帧头（按 `syssi/esphome-ant-bms` 参考）。解析器注册表自动识别并路由至对应解析器，解析后填充 `BmsData`。新电池板仅新增解析器模块，UI/hal/model 均不改动（Q6 决议）。 | `src/provider/provider_esp32_ble.cpp`（解析器骨架）；`docs/01-PRD.md` §1.2、§3.5 |
| **AA 55** | ANT BMS 旧版 BLE 协议帧头。与 `7E A1` 并列在解析器注册表中自动识别，产生等价的 `BmsData`，上层数据模型不受帧头差异影响。 | `src/provider/provider_esp32_ble.cpp`（解析器骨架）；`docs/01-PRD.md` §1.2、§3.5 |

---

## 2. 相关约定（快速索引）

- 帧头识别：`7E A1`（新版）+ `AA 55`（旧版），自动分派，解析器注册表（Q6）。
- 单位：float SI 单位，V / A / W / °C / SOC 0–100 / unix ms（Q4）。
- 数组：固定 `cell[24]` + `cellCount`，无堆分配（Q3）。
- 数据源切换：环境变量 `DATA_SOURCE_URL`，默认 `ws://127.0.0.1:8765`，运行时切换无需重编译（Q5）。
- PC 模拟器：MinGW-w64 + SDL2 + LVGL 9，直接生成 `.exe`，PlatformIO 仅用于 ESP32（Q2）。

---

*本文为 Phase 1 文档，与 `docs/00-BRIED.md`、`docs/01-PRD.md`、`docs/02-TECH-Stack.md` 共同构成项目领域知识基线；如需调整术语定义，须先更新本表与相关文档。*
