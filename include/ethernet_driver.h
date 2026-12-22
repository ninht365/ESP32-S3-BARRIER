#ifndef ETHERNET_DRIVER_H
#define ETHERNET_DRIVER_H

#include <Arduino.h>
#include <SPI.h>
#include <Ethernet.h>

// EthernetServer là abstract class trên ESP32 → phải override begin(uint16_t)
class FixedEthernetServer : public EthernetServer {
public:
    FixedEthernetServer(uint16_t port) : EthernetServer(port) {}
    void begin(uint16_t port = 0) {
        (void)port;
        EthernetServer::begin();
    }
};

// Reset W5500 và nạp cấu hình mạng tĩnh. Gọi lại được để phục hồi khi chip mất cấu hình.
void Ethernet_Init();

// EthernetClient::write() của thư viện chờ SEND_OK không có timeout → dùng các hàm dưới đây thay thế.
// Đưa dữ liệu vào W5500 rồi trả về ngay số byte đã nhận (0 = hết chỗ hoặc mất kết nối).
// Chỉ được gọi lần tiếp theo khi Eth_SendDone() đã trả về true.
size_t Eth_SendStart(EthernetClient& client, const uint8_t* data, size_t len);
bool   Eth_SendDone(EthernetClient& client);

// Gửi hết dữ liệu, vẫn chạy Relay_Loop() trong lúc chờ. false nếu mất kết nối hoặc quá timeout.
bool   Eth_Write(EthernetClient& client, const char* data, size_t len, uint32_t timeoutMs = 5000);

// Bật TCP keepalive phần cứng (chu kỳ 10s) để W5500 tự đóng kết nối zombie
void   Eth_EnableKeepAlive(EthernetClient& client);

#endif // ETHERNET_DRIVER_H
