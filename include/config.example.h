#pragma once

// =====================================================================
// 复制本文件为 include/config.h 后填入真实配置 (config.h 已被 .gitignore 忽略)
// =====================================================================

// --- 硬件引脚定义 (对应 hardware/bom.csv) ---
#define PIN_BTN_OPEN    2   // 绿键：开门 (低电平有效，支持 Deep Sleep 唤醒)
#define PIN_BTN_CLOSE   3   // 红键：关门 (低电平有效，支持 Deep Sleep 唤醒)
#define PIN_WS2812B     4   // WS2812B DIN (串 330Ω 电阻)
#define PIN_BAT_ADC     0   // ADC1_CH0：电池 100k/100k 分压中点

// --- Wi-Fi 配置 (请修改为实际门禁局域网 Wi-Fi) ---
#define WIFI_SSID       "YOUR_WIFI_SSID"
#define WIFI_PASSWORD   "YOUR_WIFI_PASSWORD"
#define WIFI_TIMEOUT_MS 8000

// --- 海康门禁 ISAPI 配置 ---
#define DOOR_HOST       "192.168.1.100"
#define DOOR_PORT       80
#define DOOR_PATH       "/ISAPI/AccessControl/RemoteControl/door/1"
#define DOOR_USER       "admin"
#define DOOR_PASS       "YOUR_DOOR_PASSWORD"

#define XML_OPEN  "<RemoteControlDoor xmlns=\"http://www.isapi.org/ver20/XMLSchema\" version=\"2.0\"><cmd>open</cmd></RemoteControlDoor>"
#define XML_CLOSE "<RemoteControlDoor xmlns=\"http://www.isapi.org/ver20/XMLSchema\" version=\"2.0\"><cmd>close</cmd></RemoteControlDoor>"

// --- 电池与低功耗参数 ---
#define BAT_DIVIDER_RATIO   2.0f    // 100k / 100k 分压
#define BAT_LOW_VOLTAGE_V   3.45f   // 低电告警阈值 (V)

// 仿真测试模式：true = 不进深睡，支持串口指令模拟；实物烧录前请改为 false
#define EMU_CONSOLE_MODE    true
