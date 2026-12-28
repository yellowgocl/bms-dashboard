# 技术栈：电动摩托辅助仪表盘（ESP32-S3 + ST7789V + LVGL 9）

> 与 `docs/00-BRIED.md` 的语言风格一致。本文记录 Phase 1 的工具链、版本、构建命令与 VS Code 环境配置。
> 阶段一（Windows 纯本地开发）的 PC 模拟器 **不走 PlatformIO**，直接由 MinGW-w64 + SDL2 + LVGL 源码编译为 `.exe`；PlatformIO 仅用于 ESP32-S3 固件。

---

## 1. 工具链与版本

| 层级 | 技术 | 版本 / 型号 | 用途说明 |
|------|------|-------------|----------|
| 操作系统 | Windows 11 | 最新稳定版（22H2 及以上） | 本地开发与模拟器运行平台 |
| 构建系统 | PlatformIO Core | 最新稳定版（PlatformIO CLI `pio`） | 仅用于 ESP32-S3 固件编译（`pio run -e esp32s3_prod`）；PC 模拟器不使用 PlatformIO 环境 |
| 图形库 | LVGL | 9.x（LVGL 源码，见 `src/ui/` 直接引用头文件与源码） | UI 渲染核心；两端复用同一套 UI 代码，**仅编写符合 LVGL 9 API 的代码**（与 v8 不兼容） |
| PC 模拟器编译器 | MinGW-w64（MSYS2） | `x86_64-posix-seh`（推荐） | 编译 PC 端 SDL2 窗口程序 `.exe` |
| PC 模拟器窗口库 | SDL2（SDL 2.x） | SDL2-devel MinGW 打包版 | 弹出 320×240 像素精确预览窗口；提供 `SDL_main` 入口、帧缓冲与键盘按键映射 |
| PC 模拟器图形后端 | LVGL 9 源码 + SDL2 驱动 | 源码直接集成 | LVGL 通过 SDL2 渲染到 320×240 窗口，LVGL 9 API 风格 |
| ESP32 显示驱动 | LovyanGFX | 最新稳定版（Arduino 库形式） | 驱动 ST7789V（SPI，320×240 IPS，开启 DMA） |
| ESP32 屏幕驱动芯片 | ST7789V | 中景园 2.8 寸 320×240 IPS SPI 屏 | 实机目标显示硬件 |
| ESP32 BLE 库 | NimBLE-Arduino | 最新稳定版（PlatformIO 依赖） | 直连 ANT BMS，协议帧拼接与 `7E A1` / `AA 55` 自动识别（Phase 1 为 stub + 解析器骨架） |
| 协议参考库（嵌入式） | syssi/esphome-ant-bms | GitHub 参考实现 | 新版 `7E A1` BLE 协议与旧版 `AA 55` 协议参考 |
| Python 工具链 | Python 3.12+ | `uv` 环境管理 | Mock Server 与 BLE 桥接脚本运行环境 |
| Python 蓝牙库 | bleak | 最新稳定版 | `tools/mock_server/real_ble_bridge.py`（可选），Windows 自带蓝牙直连真实保护板并以标准 JSON 推送 |
| Mock Server | 自研 `mock_bms_server.py` | — | WebSocket 10Hz 模拟服务端，默认 `127.0.0.1:8765`；正常骑行 / 急加速 / 低 SOC 告警场景 |

### 关键约定（由计划锁定，不得变更）

- **LVGL 版本锁定 9.x**：PC 模拟器与 ESP32 固件均按 LVGL 9 头文件编写。
- **PC 模拟器不通过 PlatformIO 编译**：无 `[env:pc_sim]`；`.exe` 由 MinGW-w64 直接编译，无 PlatformIO 环境（计划 Q2 决议）。
- **PlatformIO 仅编译 ESP32**：`[env:esp32s3_prod]` 唯一构建环境，命令 `pio run -e esp32s3_prod`。
- **UI 代码两端 100% 复用**：`src/ui/` 严禁包含任何 ESP32 硬件驱动或蓝牙底层头文件；底层差异由 `src/hal/` + `src/provider/` 隔离。

---

## 2. 构建命令

### 2.1 ESP32-S3 固件（PlatformIO）

```
pio run -e esp32s3_prod
```

- 编译目标：ESP32-S3（N8R2 / N16R8），启用 `hal_esp32_st7789` + `provider_esp32_ble`。
- 固件烧录（实机联调阶段使用）：

```
pio run -e esp32s3_prod -t upload
```

- 串口监视：

```
pio device monitor -e esp32s3_prod
```

### 2.2 PC 模拟器 `.exe`（MinGW-w64 + SDL2 + LVGL 9，无 PlatformIO）

在 Windows 命令行（PowerShell / CMD）或 MSYS2 终端中，直接编译：

```
gcc -o pc_sim.exe src/main_pc.c src/hal/hal_pc_sdl.cpp src/ui/*.c -I include -I lvgl -I SDL2/include -lmingw32 -lSDL2main -lSDL2 -lvgl -mwindows
```

> 确切的库文件名与路径随 MSYS2 / MinGW-w64 SDL2 打包版本而异，请以本地安装的 `lib/*.a` 与 `include/` 为准；建议将编译命令封装为 `tools/pc_sim/build.bat`（或 `build.ps1`），供一键构建。

运行模拟器：

```
pc_sim.exe
```

- 窗口尺寸固定 320×240，键盘左右/确认键映射为物理按键（`PIN_BTN_1/2/3` 的 PC 等价键）。
- 数据源由环境变量 `DATA_SOURCE_URL` 控制，默认 `ws://127.0.0.1:8765`；运行前先启动 Mock Server：

```
uv run tools/mock_server/mock_bms_server.py
```

（或按项目约定以 `python` 直接运行，以 `uv` 管理依赖环境。）

---

## 3. VS Code 环境配置（PC 模拟器）

### 3.1 推荐扩展

安装以下 VS Code 扩展（可通过 Extensions 面板搜索安装，或在 `.vscode/extensions.json` 中声明）：

| 扩展 | 用途 |
|------|------|
| C/C++ (ms-vscode.cpptools) | C/C++ 语言支持、IntelliSense、调试 |
| C/C++ Extension Pack | C/C++ 相关工具集合 |
| Python (ms-python.python) | Mock Server / 蓝牙桥接脚本开发 |
| PlatformIO IDE (platformio.platformio-ide) | ESP32 固件构建与上传（PC 模拟器不使用其构建环境） |
| CMake Tools (ms-vscode.cmake-tools)（可选） | 若将 PC 模拟器构建迁移至 CMake 时使用 |

### 3.2 MinGW-w64 + SDL2 配置

1. **安装 MinGW-w64（MSYS2 推荐）**：
   - 安装 MSYS2，通过 `pacman -S mingw-w64-x86_64-gcc mingw-w64-x86_64-SDL2` 获取 GCC 与 SDL2 开发包。
   - 将 `C:\msys64\mingw64\bin` 加入系统 `PATH`，使 `gcc`、`g++`、`pkg-config` 可直接调用。

2. **安装 SDL2 开发库**：
   - 确保 `SDL2/include`（头文件，含 `SDL.h`、`SDL_main.h`）与 `SDL2/lib`（`libSDL2.a`、`libSDL2main.a`）可被编译器找到。
   - 验证：`gcc --version` 与 `pkg-config --libs sdl2` 应输出正常路径。

3. **VS Code `c_cpp_properties.json`**：
   - 添加 MinGW-w64 include 路径与 SDL2 include 路径至 `includePath`。
   - 设置 `compilerPath` 指向 `mingw64/bin/g++.exe`。
   - `intelliSenseMode` 设为 `windows-gcc-x64`。

4. **调试配置（`.vscode/launch.json`）**：
   - 程序为编译出的 `pc_sim.exe`，工作目录设为项目根，便于 `DATA_SOURCE_URL` 环境变量与相对资源路径生效。
   - 可在 `environmentVariables` 中注入 `"DATA_SOURCE_URL": "ws://127.0.0.1:8765"`。

5. **LVGL 9 源码路径**：
   - 将 LVGL 源码根目录（含 `lvgl.h` 与 `src/`）加入 `includePath`，并确保 `lv_conf.h` 已按 LVGL 9 要求生成（`LV_USE_LOG`、`LV_COLOR_DEPTH` 等按 320×240 模拟器需求配置）。

---

## 4. 目录与职责简览（供配置参考）

```
src/ui/          # 纯 LVGL 9 UI 渲染层，无 ESP32 / BLE 头文件
src/model/       # BmsData 统一数据模型（bms_data.h）
src/hal/         # hal_pc_sdl.cpp（PC SDL2 窗口）+ hal_esp32_st7789.cpp（LovyanGFX + ST7789V 引脚宏）
src/provider/    # provider_mock_ws.cpp（WebSocket Mock 数据源）+ provider_esp32_ble.cpp（NimBLE-Arduino 解析器骨架）
tools/mock_server/   # mock_bms_server.py（WebSocket 10Hz 模拟），real_ble_bridge.py（bleak 桥接，可选）
```

---

*本文为 Phase 1 文档，由 `docs/00-BRIED.md` 与 Phase 1 计划（`.kilo/plans/1798481850000-ant-bms-dashboard-phase1-init.md`）的 grill 决议锁定；如需调整 LVGL 版本或 PC 模拟器编译方式，须先更新上述源文件与计划。*
