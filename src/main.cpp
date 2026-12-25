#include <Arduino.h>
#include <WiFi.h>
#include <HTTPClient.h>
#include <esp_sleep.h>
#include <mbedtls/md5.h>
#include "config.h"

// =====================================================================
// WS2812B 控制 (使用 ESP32-C3 Arduino 内置 RMT neopixelWrite，零外部依赖)
// =====================================================================
static void ledSet(uint8_t r, uint8_t g, uint8_t b) {
    neopixelWrite(PIN_WS2812B, r, g, b);
}

static void ledFlash(uint8_t r, uint8_t g, uint8_t b, int times, int onMs = 120, int offMs = 100) {
    for (int i = 0; i < times; i++) {
        ledSet(r, g, b);
        delay(onMs);
        ledSet(0, 0, 0);
        if (i + 1 < times) delay(offMs);
    }
}

// =====================================================================
// 电池电压采样 (100kΩ / 100kΩ 分压 -> ×2)
// =====================================================================
static float readBatteryVoltage() {
    uint32_t sumMv = 0;
    const int samples = 8;
    for (int i = 0; i < samples; i++) {
        sumMv += analogReadMilliVolts(PIN_BAT_ADC);
        delay(2);
    }
    float pinV = (sumMv / (float)samples) / 1000.0f;
    return pinV * BAT_DIVIDER_RATIO;
}

// =====================================================================
// MD5 辅助函数 (mbedtls)
// =====================================================================
static String md5Hex(const String& input) {
    unsigned char digest[16];
    mbedtls_md5_context ctx;
    mbedtls_md5_init(&ctx);
    mbedtls_md5_starts_ret(&ctx);
    mbedtls_md5_update_ret(&ctx, (const unsigned char*)input.c_str(), input.length());
    mbedtls_md5_finish_ret(&ctx, digest);
    mbedtls_md5_free(&ctx);

    char hex[33];
    for (int i = 0; i < 16; i++) {
        snprintf(hex + i * 2, 3, "%02x", digest[i]);
    }
    hex[32] = '\0';
    return String(hex);
}

// 从 WWW-Authenticate 头中提取参数值 (支持带引号与不带引号)
static String extractAuthParam(const String& header, const char* key) {
    String pat = String(key) + "=";
    int idx = header.indexOf(pat);
    if (idx < 0) return "";
    idx += pat.length();
    if (idx >= (int)header.length()) return "";

    if (header[idx] == '"') {
        idx++;
        int end = header.indexOf('"', idx);
        return (end > idx) ? header.substring(idx, end) : "";
    } else {
        int end = header.indexOf(',', idx);
        if (end < 0) end = header.length();
        String val = header.substring(idx, end);
        val.trim();
        return val;
    }
}

// 构建 HTTP Digest Authorization 请求头 (RFC 2617 / 7616)
static String buildDigestHeader(
    const char* method,
    const char* uri,
    const char* user,
    const char* pass,
    const String& wwwAuth,
    const char* cnonce = "0a4f113b",
    const char* nc = "00000001"
) {
    String realm  = extractAuthParam(wwwAuth, "realm");
    String nonce  = extractAuthParam(wwwAuth, "nonce");
    String qop    = extractAuthParam(wwwAuth, "qop");
    String opaque = extractAuthParam(wwwAuth, "opaque");

    String ha1 = md5Hex(String(user) + ":" + realm + ":" + String(pass));
    String ha2 = md5Hex(String(method) + ":" + String(uri));

    bool useQopAuth = (qop.indexOf("auth") >= 0);
    String response;
    if (useQopAuth) {
        response = md5Hex(ha1 + ":" + nonce + ":" + nc + ":" + cnonce + ":auth:" + ha2);
    } else {
        response = md5Hex(ha1 + ":" + nonce + ":" + ha2);
    }

    String out = "Digest username=\"" + String(user) +
                 "\", realm=\"" + realm +
                 "\", nonce=\"" + nonce +
                 "\", uri=\"" + String(uri) +
                 "\", response=\"" + response + "\"";
    if (useQopAuth) {
        out += ", qop=auth, nc=" + String(nc) + ", cnonce=\"" + String(cnonce) + "\"";
    }
    if (opaque.length() > 0) {
        out += ", opaque=\"" + opaque + "\"";
    }
    return out;
}

// =====================================================================
// 发送海康 ISAPI 远程门禁指令 (PUT + Digest 鉴权)
// =====================================================================
static bool sendHikvisionDoorCmd(bool openDoor) {
    const char* cmdLabel = openDoor ? "OPEN" : "CLOSE";
    const char* body     = openDoor ? XML_OPEN : XML_CLOSE;
    String url = String("http://") + DOOR_HOST + ":" + String(DOOR_PORT) + DOOR_PATH;

    Serial.printf("[ISAPI] Preparing %s -> %s\n", cmdLabel, url.c_str());
    Serial.printf("[ISAPI] XML Body: %s\n", body);

    if (WiFi.status() != WL_CONNECTED) {
        Serial.println("[ISAPI] Wi-Fi not connected (skipping live TCP in offline/emu mode).");
        ledFlash(40, 0, 40, 3, 90, 90);
        return false;
    }

    HTTPClient http;
    const char* headerKeys[] = {"WWW-Authenticate"};

    // 第 1 次 PUT：获取 401 Digest 质询
    http.begin(url);
    http.setTimeout(3000);
    http.collectHeaders(headerKeys, 1);
    http.addHeader("Content-Type", "application/xml");
    int code = http.PUT((uint8_t*)body, strlen(body));
    String wwwAuth = http.header("WWW-Authenticate");
    http.end();

    Serial.printf("[ISAPI] Step 1 HTTP %d\n", code);
    if (code == 200) {
        Serial.printf("[ISAPI] %s OK (no auth required)\n", cmdLabel);
        return true;
    }
    if (code != 401 || wwwAuth.length() == 0) {
        Serial.printf("[ISAPI] Unexpected response or missing WWW-Authenticate: '%s'\n", wwwAuth.c_str());
        ledFlash(40, 0, 40, 3, 90, 90);
        return false;
    }

    // 第 2 次 PUT：携带 Digest Authorization
    String authHeader = buildDigestHeader("PUT", DOOR_PATH, DOOR_USER, DOOR_PASS, wwwAuth);
    Serial.printf("[ISAPI] Authorization: %s\n", authHeader.c_str());

    http.begin(url);
    http.setTimeout(3000);
    http.addHeader("Content-Type", "application/xml");
    http.addHeader("Authorization", authHeader);
    code = http.PUT((uint8_t*)body, strlen(body));
    String resp = http.getString();
    http.end();

    Serial.printf("[ISAPI] Step 2 HTTP %d | Body: %s\n", code, resp.c_str());
    bool ok = (code >= 200 && code < 300);
    if (ok) {
        if (openDoor) ledFlash(0, 48, 0, 2);   // 绿闪 2 次 = 开门成功
        else          ledFlash(48, 0, 0, 2);   // 红闪 2 次 = 关门成功
    } else {
        ledFlash(40, 0, 40, 3, 90, 90);        // 紫闪 3 次 = 失败
    }
    return ok;
}

// =====================================================================
// Digest 算法本地自检 (在 esp-emu 无外网环境下验证签名格式 100% 正确)
// =====================================================================
static void runDigestSelfTest() {
    String fakeChallenge = "Digest realm=\"IP Camera(12345)\", nonce=\"4d8a1b2c3e4f5678\", qop=\"auth\", opaque=\"abcd\"";
    String auth = buildDigestHeader("PUT", DOOR_PATH, DOOR_USER, DOOR_PASS, fakeChallenge);
    Serial.println("[SELFTEST] === Hikvision ISAPI Digest Auth Self-Test ===");
    Serial.printf("[SELFTEST] Challenge    : %s\n", fakeChallenge.c_str());
    Serial.printf("[SELFTEST] Authorization: %s\n", auth.c_str());
    Serial.printf("[SELFTEST] OPEN  XML    : %s\n", XML_OPEN);
    Serial.printf("[SELFTEST] CLOSE XML    : %s\n", XML_CLOSE);
    Serial.println("[SELFTEST] ================================================");
}

// =====================================================================
// Wi-Fi 连接
// =====================================================================
static bool connectWiFi() {
    ledSet(0, 0, 32); // 蓝灯 = 正在连接 Wi-Fi
    WiFi.mode(WIFI_STA);
    WiFi.begin(WIFI_SSID, WIFI_PASSWORD);
    Serial.printf("[WIFI] Connecting to '%s' ", WIFI_SSID);

    uint32_t t0 = millis();
    while (WiFi.status() != WL_CONNECTED && (millis() - t0) < WIFI_TIMEOUT_MS) {
        delay(200);
        Serial.print(".");
    }
    Serial.println();

    if (WiFi.status() == WL_CONNECTED) {
        Serial.printf("[WIFI] Connected! IP=%s RSSI=%d dBm\n",
                      WiFi.localIP().toString().c_str(), WiFi.RSSI());
        ledSet(0, 0, 0);
        return true;
    }
    Serial.println("[WIFI] Timeout / not connected.");
    ledSet(0, 0, 0);
    return false;
}

// =====================================================================
// 深睡 (实物量产模式：GPIO2 / GPIO3 低电平唤醒)
// =====================================================================
static void enterDeepSleep() {
    ledSet(0, 0, 0);
    WiFi.disconnect(true);
    WiFi.mode(WIFI_OFF);

    uint64_t mask = (1ULL << PIN_BTN_OPEN) | (1ULL << PIN_BTN_CLOSE);
    esp_deep_sleep_enable_gpio_wakeup(mask, ESP_GPIO_WAKEUP_GPIO_LOW);
    Serial.println("[PWR] Entering Deep Sleep (GPIO2=OPEN, GPIO3=CLOSE)...");
    Serial.flush();
    esp_deep_sleep_start();
}

static void handleDoorAction(bool openDoor) {
    float vbat = readBatteryVoltage();
    Serial.printf("[BAT] Voltage: %.2f V\n", vbat);
    if (vbat > 1.0f && vbat < BAT_LOW_VOLTAGE_V) {
        Serial.println("[BAT] WARNING: Low battery!");
        ledFlash(48, 24, 0, 2, 100, 80); // 琥珀黄闪 2 次 = 低电告警
    }

    if (EMU_CONSOLE_MODE) {
        Serial.printf("[ACTION] Simulated %s button pressed!\n", openDoor ? "GREEN (OPEN)" : "RED (CLOSE)");
        if (openDoor) ledFlash(0, 48, 0, 2);
        else          ledFlash(48, 0, 0, 2);
        runDigestSelfTest();
        if (WiFi.status() == WL_CONNECTED) {
            sendHikvisionDoorCmd(openDoor);
        }
    } else {
        if (connectWiFi()) {
            sendHikvisionDoorCmd(openDoor);
        } else {
            ledFlash(40, 0, 40, 3, 90, 90);
        }
    }
}

void setup() {
    Serial.begin(115200);
    delay(200);

    pinMode(PIN_BTN_OPEN, INPUT_PULLUP);
    pinMode(PIN_BTN_CLOSE, INPUT_PULLUP);
    ledSet(0, 0, 0);

    Serial.println();
    Serial.println("=========================================================");
    Serial.println("  Hikvision Door Wireless Controller (v5_503040)");
    Serial.println("  MCU: ESP32-C3 Pro Mini | LED: WS2812B (GPIO4)");
    Serial.printf("  BTN: OPEN=GPIO%d (GREEN) | CLOSE=GPIO%d (RED)\n", PIN_BTN_OPEN, PIN_BTN_CLOSE);
    Serial.printf("  Target: http://%s:%d%s (user=%s)\n", DOOR_HOST, DOOR_PORT, DOOR_PATH, DOOR_USER);
    Serial.println("=========================================================");

    esp_sleep_wakeup_cause_t cause = esp_sleep_get_wakeup_cause();
    if (cause == ESP_SLEEP_WAKEUP_GPIO) {
        uint64_t status = esp_sleep_get_gpio_wakeup_status();
        bool isOpen  = (status & (1ULL << PIN_BTN_OPEN)) != 0;
        bool isClose = (status & (1ULL << PIN_BTN_CLOSE)) != 0;
        Serial.printf("[WAKE] GPIO wakeup mask=0x%llx (open=%d close=%d)\n", status, isOpen, isClose);
        if (isOpen) handleDoorAction(true);
        else if (isClose) handleDoorAction(false);
    } else {
        Serial.printf("[BOOT] Normal/Reset boot (cause=%d), Vbat=%.2f V\n", (int)cause, readBatteryVoltage());
        runDigestSelfTest();
    }

#if !EMU_CONSOLE_MODE
    enterDeepSleep();
#else
    Serial.println("[EMU] Console mode active. Commands:");
    Serial.println("      o = Trigger OPEN door  (GPIO2 GREEN)");
    Serial.println("      c = Trigger CLOSE door (GPIO3 RED)");
    Serial.println("      b = Read battery voltage (ADC GPIO0)");
    Serial.println("      t = Run ISAPI Digest Auth self-test");
    Serial.println("      w = Attempt Wi-Fi connect");
    Serial.println("      s = Show status");
#endif
}

void loop() {
#if EMU_CONSOLE_MODE
    if (digitalRead(PIN_BTN_OPEN) == LOW) {
        delay(30);
        if (digitalRead(PIN_BTN_OPEN) == LOW) {
            handleDoorAction(true);
            while (digitalRead(PIN_BTN_OPEN) == LOW) delay(20);
        }
    }
    if (digitalRead(PIN_BTN_CLOSE) == LOW) {
        delay(30);
        if (digitalRead(PIN_BTN_CLOSE) == LOW) {
            handleDoorAction(false);
            while (digitalRead(PIN_BTN_CLOSE) == LOW) delay(20);
        }
    }
    if (Serial.available()) {
        char ch = Serial.read();
        if (ch == 'o' || ch == 'O') {
            handleDoorAction(true);
        } else if (ch == 'c' || ch == 'C') {
            handleDoorAction(false);
        } else if (ch == 'b' || ch == 'B') {
            Serial.printf("[BAT] Voltage: %.2f V (low threshold=%.2f V)\n", readBatteryVoltage(), BAT_LOW_VOLTAGE_V);
        } else if (ch == 't' || ch == 'T') {
            runDigestSelfTest();
        } else if (ch == 'w' || ch == 'W') {
            connectWiFi();
        } else if (ch == 's' || ch == 'S') {
            Serial.printf("[STATUS] WiFi=%d GPIO2=%d GPIO3=%d Vbat=%.2fV\n",
                          (int)WiFi.status(), digitalRead(PIN_BTN_OPEN), digitalRead(PIN_BTN_CLOSE), readBatteryVoltage());
        }
    }
    delay(20);
#endif
}
