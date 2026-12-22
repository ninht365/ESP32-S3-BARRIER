#include "ethernet_driver.h"
#include "config.h"
#include "config_manager.h"
#include "relay_control.h"
#include "diag.h"
#include <utility/w5100.h>

// Chờ nhưng vẫn nhả xung relay đúng hẹn và theo dõi DI
static void waitMs(uint32_t ms) {
    unsigned long start = millis();
    while (millis() - start < ms) { Relay_Loop(); delay(1); }
}

void Ethernet_Init() {
    Diag_Log("[ETH] Reset phan cung W5500 (GPIO %d)...", ETH_RST_PIN);
    pinMode(ETH_RST_PIN, OUTPUT);
    digitalWrite(ETH_RST_PIN, LOW);
    waitMs(100);
    digitalWrite(ETH_RST_PIN, HIGH);
    waitMs(300);

    SPI.begin(ETH_SPI_SCK, ETH_SPI_MISO, ETH_SPI_MOSI, ETH_SPI_CS);
    Ethernet.init(ETH_SPI_CS);

    // MAC duy nhất theo eFuse, chuyển thành locally administered + unicast
    uint64_t efuse = ESP.getEfuseMac();
    byte mac[6];
    memcpy(mac, &efuse, sizeof(mac));
    mac[0] = (mac[0] & 0xFE) | 0x02;
    Diag_Log("[ETH] MAC: %02X:%02X:%02X:%02X:%02X:%02X", mac[0], mac[1], mac[2], mac[3], mac[4], mac[5]);

    // Đọc IP từ NVS (Config_Manager đã đọc trong Config_Init trước đó)
    IPAddress gw = Config_GetGateway();
    Ethernet.begin(mac, Config_GetIP(), gw, gw, Config_GetSubnet());

    if (Ethernet.hardwareStatus() == EthernetNoHardware) {
        Diag_Log("[ETH] LOI: CHIP W5500 KHONG PHAT HIEN! Kiem tra nguon hoac CS:%d", ETH_SPI_CS);
        return;
    }

    // Chờ tối đa 3s để W5500 hoàn tất thương lượng tín hiệu lớp vật lý (Auto-negotiation)
    unsigned long startCheck = millis();
    while (Ethernet.linkStatus() != LinkON && millis() - startCheck < 3000) waitMs(100);

    Diag_Log("[ETH] Link %s | IP Tinh: %s",
             (Ethernet.linkStatus() == LinkON) ? "ON" : "OFF (chua cam cap mang)",
             Ethernet.localIP().toString().c_str());
}

size_t Eth_SendStart(EthernetClient& client, const uint8_t* data, size_t len) {
    size_t n = min(len, (size_t)client.availableForWrite());
    if (n == 0) return 0;
    uint8_t s = client.getSocketNumber();
    SPI.beginTransaction(SPI_ETHERNET_SETTINGS);
    uint16_t ptr = W5100.readSnTX_WR(s);
    W5100.write(W5100.SBASE(s) + (ptr & W5100.SMASK), data, n); // W5500 tự quay vòng buffer
    W5100.writeSnTX_WR(s, ptr + n);
    W5100.writeSnIR(s, SnIR::SEND_OK);
    W5100.execCmdSn(s, Sock_SEND);
    SPI.endTransaction();
    return n;
}

bool Eth_SendDone(EthernetClient& client) {
    SPI.beginTransaction(SPI_ETHERNET_SETTINGS);
    bool done = W5100.readSnIR(client.getSocketNumber()) & SnIR::SEND_OK;
    SPI.endTransaction();
    return done;
}

bool Eth_Write(EthernetClient& client, const char* data, size_t len, uint32_t timeoutMs) {
    unsigned long start = millis();
    size_t inFlight = 0;
    while (len > 0) {
        if (inFlight == 0) {
            inFlight = Eth_SendStart(client, (const uint8_t*)data, len);
        } else if (Eth_SendDone(client)) {
            data += inFlight;
            len  -= inFlight;
            inFlight = 0;
            continue;
        }
        uint8_t st = client.status();
        if ((st != SnSR::ESTABLISHED && st != SnSR::CLOSE_WAIT) || millis() - start >= timeoutMs) return false;
        Relay_Loop();
    }
    return true;
}

void Eth_EnableKeepAlive(EthernetClient& client) {
    // Thanh ghi Sn_KPALVTR (0x2F) của W5500, đơn vị 5 giây; thư viện chưa khai báo thanh ghi này
    SPI.beginTransaction(SPI_ETHERNET_SETTINGS);
    W5100.write(0x1000 + client.getSocketNumber() * 0x100 + 0x2F, (uint8_t)2);
    SPI.endTransaction();
}
