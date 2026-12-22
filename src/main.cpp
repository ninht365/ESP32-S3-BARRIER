#include <Arduino.h>
#include <esp_task_wdt.h>
#include "config_manager.h"
#include "relay_control.h"
#include "ethernet_driver.h"
#include "tcp_push.h"
#include "web_server.h"
#include "diag.h"

static void initWatchdog() {
    // Arduino core đã khởi tạo sẵn TWDT 5s → chỉ nới thời gian và đăng ký thêm loopTask
    esp_task_wdt_config_t cfg = {};
    cfg.timeout_ms     = 15000;
    cfg.idle_core_mask = 1 << 0;
    cfg.trigger_panic  = true;
    if (esp_task_wdt_reconfigure(&cfg) != ESP_OK) esp_task_wdt_init(&cfg);
    if (esp_task_wdt_add(NULL) != ESP_OK) Diag_Log("[WDT] LOI: khong bat duoc watchdog!");
}

void setup() {
    Serial.begin(115200);
    initWatchdog();

    // Relay trước tiên: sau reset do watchdog, TCA9554 vẫn giữ relay đang bật cho tới khi được ghi 0
    Relay_Init();

    unsigned long start = millis();
    while (!Serial && (millis() - start < 3000)) { Relay_Loop(); delay(1); }

    Diag_Log("=== ESP32-S3 BARRIER SYSTEM (4 Barrier) ===");
    Diag_Log("[BOOT] Ly do reset: %s", Diag_ResetReason());

    // Đọc cấu hình IP từ NVS (phải chạy trước Ethernet_Init)
    Config_Init();
    Ethernet_Init();
    TcpPush_Init();     // Port 8080
    WebServer_Init();   // Port 80

    Diag_Log("[READY] Web UI: http://%s | TCP Push: port %d",
             Ethernet.localIP().toString().c_str(), TCP_PUSH_PORT);
}

// W5500 bị EMI/brownout reset sẽ mất IP. hardwareStatus() chỉ trả giá trị cache nên phải đọc lại IP từ chip.
static void checkNetwork() {
    static unsigned long lastCheck = 0;
    if (millis() - lastCheck < 5000) return;
    lastCheck = millis();
    if (Ethernet.localIP() == Config_GetIP()) return;
    delay(5);
    if (Ethernet.localIP() == Config_GetIP()) return; // Lỗi đọc SPI thoáng qua

    Diag_Log("[ETH] W5500 mat cau hinh, khoi tao lai...");
    TcpPush_Reset();
    Ethernet_Init();
    if (Ethernet.localIP() == Config_GetIP()) {
        TcpPush_Init();
        WebServer_Init();
    }
    lastCheck = millis();
}

void loop() {
    static unsigned long lastHeartbeat = 0;

    esp_task_wdt_reset();
    Relay_Loop();       // Xử lý pulse timer non-blocking + trạng thái DI
    TcpPush_Loop();     // Chấp nhận client TCP mới, dọn client chết
    WebServer_Loop();   // Xử lý HTTP request
    checkNetwork();

    // Heartbeat mỗi 3 phút
    if (millis() - lastHeartbeat > 180000) {
        lastHeartbeat = millis();
        Diag_Log("[HEARTBEAT] IP:%s Link:%s B1:%s B2:%s B3:%s B4:%s TCP:%d Heap:%u",
            Ethernet.localIP().toString().c_str(),
            (Ethernet.linkStatus() == LinkON) ? "OK" : "OFF",
            Relay_BarrierStateName(Relay_GetBarrierState(1)),
            Relay_BarrierStateName(Relay_GetBarrierState(2)),
            Relay_BarrierStateName(Relay_GetBarrierState(3)),
            Relay_BarrierStateName(Relay_GetBarrierState(4)),
            TcpPush_ClientCount(), (unsigned)ESP.getFreeHeap());
    }
}
