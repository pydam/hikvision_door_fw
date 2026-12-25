# 海康门禁无线“核按钮”双键控制器 (`v5_503040`)

基于 **ESP32-C3 Pro Mini** + **503040 锂电池** + **WS2812B 指示灯小板** + **矮身 30mm 街机按键** + **嘉立创 X 树脂 SLA 3D 打印外壳** 的无线门禁遥控器完整工程（固件 + PCB Gerber + 3D 模型 + BOM + 装配图 + WSL2 `esp-emu` 仿真）。

> **Why（为什么做这个项目）**  
> 监控室遇到陌生人来访时，经常需要从工位来来回回跑去内部开门。为了省掉来回走动，设计了这套无线遥控开门器，用来远程触发 **海康 `DS-K1T671M`** 门禁开门；整个方案**优先复用手头现有设备与物料**。
>
> **已验证设备与前置建议**  
> - **已验证机型**：**海康 `DS-K1T671M`** 人脸识别门禁终端  
> - **前置建议**：建议在装配/烧录前，**先用下方 `curl --digest` 命令验证海康 ISAPI 接口与 Digest 鉴权**，确认门禁可以正常远程开门后再继续。

![爆炸装配图](docs/Assemble.jpeg)

---

## 一、目录结构

```text
hikvision_door_fw/
├── README.md                                  # 本项目总说明
├── .gitignore                                 # Git 忽略规则
├── platformio.ini                             # PlatformIO 工程配置 (esp32-c3-devkitm-1)
├── .vscode/
│   └── tasks.json                             # VSCode 一键编译与 esp-emu 仿真任务
├── include/
│   ├── config.example.h                       # 配置模板（公开提交，不含真实密码/IP）
│   └── config.h                               # 本地私密配置（已 .gitignore 忽略）
├── src/
│   └── main.cpp                               # 主固件 (Digest 鉴权 + WS2812B + Deep Sleep)
├── scripts/
│   ├── merge_bin.py                           # 编译后自动合成 merged-binary.bin
│   └── run_esp_emu.ps1                        # WSL2 esp-emu 一键启动脚本
├── docs/
│   └── Assemble.jpeg                          # 爆炸装配指导图
└── hardware/
    ├── bom.csv                                # v5_503040 完整物料清单
    ├── enclosure/
    │   ├── hikvision_door_enclosure_lite-v5_503040_sla.scad  # OpenSCAD 源码 (X 树脂优化版)
    │   ├── top_shell_v5_503040.stl                           # 顶壳 STL (单一封闭流形)
    │   └── bottom_lid_v5_503040.stl                          # 底盖 STL (单一封闭流形)
    └── pcb/
        └── Gerber_PCB_Panel_5x6_2026-12-24.zip               # WS2812B_mini 5×6 伪单片 Gerber
```

---

## 二、硬件与结构概览

### 1. 核心物料（完整清单见 [hardware/bom.csv](hardware/bom.csv)）
| 模块 | 规格选型 | 数量 | 说明 |
| :--- | :--- | :---: | :--- |
| 主控 | `ESP32-C3 Pro Mini`（ESP32-C3FN4，不焊排针，带 IPEX） | 1 | 深睡唤醒 + RMT 驱动 WS2812B |
| 天线 | `2.4GHz` 内置 FPC 贴片天线（IPEX 1代） | 1 | 贴于后侧内壁塑料面，封闭左侧 SMA 孔 |
| 电池 | `503040` 聚合物锂电池（3.7V `600mAh`，`5×30×40 mm`） | 1 | 放入底盖左侧 `31×41 mm` 限位框 |
| 充电板 | `TP4056` Type-C 双 IC 保护板（`28×17 mm`） | 1 | 装入底盖右侧一体限位托槽 |
| 按键 | 矮身 `30mm` 卡式街机按键（绿=开门 / 红=关门） | 2 | 开孔 `Ø30.2 mm`，卡扣适配 `1.5~3.0 mm` |
| 灯板 | `WS2812B_mini`（`10.0×14.0 mm`，`5050` 4脚） | 1 | `LED1(5.0,4.8)` 对齐顶壳 `Ø5.2 mm` 透光孔 |
| 分压 | `100kΩ 1%` 电阻 | 2 | `BAT+` 与 `GND` 分压接 `GPIO0 (ADC)` |
| 紧固 | `M3` 沉头螺丝（`M3×8/10 mm`） | 4 | 底盖四角沉头孔锁入顶壳通高螺柱 |

### 2. LED 小板 PCB（`WS2812B_mini`）
- 单板尺寸：`10.0 × 14.0 mm`（双层板，嘉立创EDA原生工程，DRC **0 错误 / 0 警告**）
- 拼版策略：**`5 × 6` 伪单片**（`50.0 × 84.0 mm` 整板闭合外框 + 顶/底层白色丝印裁剪线，**无 V 割、无邮票孔**，规避 `<1.5 cm` 微割费）
- 器件面：顶层 `LED1`、`C1(100nF)`、`R1(330Ω)`；**底层 `J1(PH2.0-3P)`**，双面标注 `V / D / G` 丝印
- 线宽与过孔：电源/地 `0.40 mm`、信号 `0.30 mm`（45° 倒角）；2 个 GND 过孔 `1.00 / 0.55 mm`
- 铜皮距板边：左 `0.90 mm`、右 `0.95 mm`，总孔数 `150`（远低于 `50×84 mm` 板面 `630` 孔阈值）

### 3. 3D 打印外壳（嘉立创 X 树脂 / SLA 优化版）
- 外形尺寸：**`92 × 64 × 31 mm`**，壁厚/底厚 **`1.8 mm`**，圆角细分 `$fn = 96`
- 结构优化：
  - 四角 M3 螺柱通高直连顶壁并加双方向加强筋熔合侧壁（消除浮空孤岛）
  - 螺柱底孔 `Ø2.85 mm` + `0.4 mm` 防裂导角，配合公差 `0.30 mm`
  - 底盖止口改为 4 段直边定位筋，避开四角螺柱与圆角
  - `TP4056` 限位挡槽与底托台阶移至底盖一体成型
- 网格全检（均通过）：
  - `top_shell_v5_503040.stl`：`7180` 面，`shells=1`，`degen=0`，`bad_edges=0`，`flipped=0`，`26.65 cm³`
  - `bottom_lid_v5_503040.stl`：`3708` 面，`shells=1`，`degen=0`，`bad_edges=0`，`flipped=0`，`13.46 cm³`

---

## 三、完整引脚映射与接线说明

> 所有线材均对应 [hardware/bom.csv](hardware/bom.csv)（含 `PH2.0 2P`、`PH2.0 3P` 与 `2.8mm` 母插簧端子）。

### 1. 主控 `ESP32-C3 Pro Mini` 引脚总表

| 器件 / 功能 | 连接端 A（器件引脚） | 连接端 B（`ESP32-C3` / 电源） | 线材与电气说明 |
| :--- | :--- | :--- | :--- |
| **开门键（绿）** | 街机微动引脚 1（`NO`） | **`GPIO2`** | `2.8mm` 母插簧 + `PH2.0 2P`，内部上拉，按下接 `GND` 唤醒 |
| **开门键（绿）** | 街机微动引脚 2（`COM`） | **`GND`** | 与红键可共地 |
| **关门键（红）** | 街机微动引脚 1（`NO`） | **`GPIO3`** | `2.8mm` 母插簧 + `PH2.0 2P`，内部上拉，按下接 `GND` 唤醒 |
| **关门键（红）** | 街机微动引脚 2（`COM`） | **`GND`** | 与绿键可共地 |
| **WS2812B 小板** | `J1.1`（丝印 **`V`**） | **`3V3`**（或 `OUT+`） | `PH2.0 3P` 母头线；建议接 `3V3`（稳压干净），单颗灯珠低亮度电流极小 |
| **WS2812B 小板** | `J1.2`（丝印 **`D`**） | **`GPIO4`** | `PH2.0 3P` 母头线；小板内已串 **`R1 (330Ω)`** 限流电阻直连 `LED1.4 (DIN)` |
| **WS2812B 小板** | `J1.3`（丝印 **`G`**） | **`GND`** | `PH2.0 3P` 母头线；`LED1.2 (DOUT)` 悬空（NC）不接 |
| **电池分压检测** | `R_div1 (100kΩ)` 上端 | **`TP4056 OUT+`**（`BAT+`） | `100kΩ 1%` 电阻串联，套 `Ø2mm` 热缩管绝缘 |
| **电池分压中点** | `R_div1` 与 `R_div2` 节点 | **`GPIO0`**（`ADC1_CH0`） | 分压比 `1:1`（固件 `×2.0` 还原真实锂电池电压） |
| **电池分压下端** | `R_div2 (100kΩ)` 下端 | **`GND`** | 接地端 |
| **内置天线** | `2.4GHz FPC` 贴片天线 | **`IPEX 1代`** 天线座 | 扣紧后贴于外壳后侧内壁塑料面，避开电池与金属 |

### 2. 电源与充电板（`503040` ↔ `TP4056` ↔ `ESP32-C3`）

| 起点 | 终点 | 说明 |
| :--- | :--- | :--- |
| `503040` 电池红线（`+`） | **`TP4056 B+`** | 建议经 `PH2.0 2P` 端子对插，方便拆卸换电池 |
| `503040` 电池黑线（`-`） | **`TP4056 B-`** | 切勿接反 |
| **`TP4056 OUT+`** | **`ESP32-C3 5V / BAT+`**（或 `VCC`） | 锂电池经 `DW01+8205A` 保护后给开发板供电 |
| **`TP4056 OUT-`** | **`ESP32-C3 GND`** | 系统总地（所有按键/灯板/分压电阻共地） |

> **供电注意事项**
> - 若通过 `TP4056` Type-C 充电，请确认 `ESP32-C3` 自身板载 Type-C **不要**同时插线调试，以免电源倒灌。
> - `WS2812B` 小板 `J1` 为**背面反焊**（顶层只露 `LED1/C1/R1`），插线前请核对小板正反面丝印 **`V / D / G`**，切勿反插。
> - 实物接通前可用万用表先测 `OUT+` 对 `OUT-` 电压（满电 `~4.2V`，低电告警阈值 `3.45V`），以及分压中点 `GPIO0` 对 `GND` 电压（应约为 `VBAT / 2`）。

### 3. 接线简图

```text
  503040 电池 (3.7V 600mAh)
     (+) ──► TP4056 B+
     (-) ──► TP4056 B-
                │
                ├── OUT+ ──┬──► ESP32-C3 5V/BAT+
                │          └──► 100kΩ ──┬──► GPIO0 (ADC 电量检测)
                │                       └──► 100kΩ ──► GND
                └── OUT- ──► ESP32-C3 GND (总地)

  ESP32-C3 Pro Mini
     ├── GPIO2 ◄── [绿键: 开门] ── GND   (INPUT_PULLUP, 低电平唤醒)
     ├── GPIO3 ◄── [红键: 关门] ── GND   (INPUT_PULLUP, 低电平唤醒)
     ├── 3V3   ──► WS2812B小板 J1.1 (V)
     ├── GPIO4 ──► WS2812B小板 J1.2 (D) ── R1(330Ω) ── LED1.4(DIN)
     ├── GND   ──► WS2812B小板 J1.3 (G)
     └── IPEX  ──► 2.4GHz FPC 贴片天线 (贴后侧内壁)
```

---

## 四、海康 ISAPI 接口与 Digest 鉴权

参考命令（请替换为实际门禁地址与账号密码）：
```bash
curl -s --digest -u <DOOR_USER>:<DOOR_PASS> -X PUT -H "Content-Type: application/xml" \
  -d '<RemoteControlDoor xmlns="http://www.isapi.org/ver20/XMLSchema" version="2.0"><cmd>open</cmd></RemoteControlDoor>' \
  http://<DOOR_HOST>/ISAPI/AccessControl/RemoteControl/door/1
```

- 固件使用内置 `mbedtls/md5.h` 实现完整 **HTTP Digest 质询-响应鉴权（RFC 2617/7616）**，支持 `qop="auth"` 与无 `qop` 两种挑战格式，零外部库依赖。
- 默认状态灯语义：
  - 蓝灯常亮：正在连接 Wi-Fi
  - 绿闪 2 次：开门成功
  - 红闪 2 次：关门成功
  - 琥珀黄闪 2 次：电池低电（`< 3.45 V`）
  - 紫闪 3 次：Wi-Fi 或 HTTP 异常

---

## 五、编译与 `esp-emu` 仿真（WSL2）

### 0. 初始化本地私密配置（首次克隆后必做）
```powershell
Copy-Item include/config.example.h include/config.h
```
然后编辑 `include/config.h`，填入实际的：
- `WIFI_SSID` / `WIFI_PASSWORD`
- `DOOR_HOST` / `DOOR_PORT` / `DOOR_PATH`
- `DOOR_USER` / `DOOR_PASS`

> `include/config.h` 已加入 `.gitignore`，不会提交到 Git 仓库。

### 1. PlatformIO 编译与镜像合成
```powershell
pio run -e esp32-c3
```
在 VSCode 中直接按 **`Ctrl + Shift + B`** 即可编译，[scripts/merge_bin.py](scripts/merge_bin.py) 会自动合成：
- `.pio/build/esp32-c3/merged-binary.bin`（`0x0` bootloader + `0x8000` partitions + `0xe000` boot_app0 + `0x10000` firmware）

### 2. 在 WSL2（`Ubuntu-24.04`）的 `esp-emu v1.6.0` 中模拟
```powershell
powershell -ExecutionPolicy Bypass -File scripts/run_esp_emu.ps1
```
或在 VSCode 菜单执行：**`终端` → `运行任务` → `esp-emu (WSL2): Run Firmware`**。

控制台交互指令（`EMU_CONSOLE_MODE = true` 时可用）：
- `o`：模拟按下绿键（开门，`GPIO2`）
- `c`：模拟按下红键（关门，`GPIO3`）
- `b`：读取电池分压电压（`GPIO0`）
- `t`：执行海康 ISAPI Digest 鉴权自检
- `s`：查看 Wi-Fi / GPIO / 电压状态
- `w`：尝试连接 Wi-Fi

> 也可直接使用官方浏览器版 WASM 模拟器 <https://espressif.github.io/esp-emulator/> ，选择 `ESP32-C3` 并拖入 `merged-binary.bin` 即可运行。

---

## 六、实物烧录前检查清单
1. 打开 [include/config.h](include/config.h)，核对 `WIFI_SSID` / `WIFI_PASSWORD`、`DOOR_HOST`、`DOOR_USER`、`DOOR_PASS`。
2. 将 **`EMU_CONSOLE_MODE`** 改为 **`false`** 以启用 Deep Sleep 超低功耗模式（仅按下绿/红键时唤醒联网发指令）。
3. 使用 `pio run -e esp32-c3 -t upload` 烧录至 ESP32-C3 Pro Mini。
