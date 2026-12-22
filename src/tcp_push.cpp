#include "tcp_push.h"
#include "ethernet_driver.h"
#include "diag.h"
#include <utility/w5100.h>

static const uint32_t SEND_STALL_MS = 5000; // Client không nhận dữ liệu quá lâu → đóng

struct PushSlot {
    EthernetClient client;
    char     buf[1024];          // Dữ liệu chờ gửi
    size_t   len = 0;
    bool     sending = false;    // W5500 đang gửi, chưa có SEND_OK
    unsigned long sendStart = 0;
};

static FixedEthernetServer pushServer(TCP_PUSH_PORT);
static PushSlot slots[TCP_PUSH_MAX_CLIENTS];

void TcpPush_Reset() {
    for (PushSlot& p : slots) {
        p.client  = EthernetClient();
        p.len     = 0;
        p.sending = false;
    }
}

void TcpPush_Init() {
    TcpPush_Reset();
    pushServer.begin();
    Diag_Log("[TCP PUSH] Server lang nghe tren Port %d (toi da %d client)",
             TCP_PUSH_PORT, TCP_PUSH_MAX_CLIENTS);
}

static void closeSlot(PushSlot& p, const char* reason) {
    Diag_Log("[TCP PUSH] Dong slot %d: %s", (int)(&p - slots), reason);
    p.client.stop();
    p.len     = 0;
    p.sending = false;
}

// Đẩy dữ liệu chờ xuống W5500, không bao giờ chờ
static void flushSlot(PushSlot& p) {
    if (p.sending) {
        if (!Eth_SendDone(p.client)) return;
        p.sending = false;
    }
    if (p.len == 0) return;
    size_t n = Eth_SendStart(p.client, (const uint8_t*)p.buf, p.len);
    if (n == 0) return;
    p.len -= n;
    memmove(p.buf, p.buf + n, p.len);
    p.sending   = true;
    p.sendStart = millis();
}

static void queueLine(PushSlot& p, const String& json) {
    if (p.len + json.length() + 2 > sizeof(p.buf)) {
        closeSlot(p, "client khong nhan kip du lieu");
        return;
    }
    memcpy(p.buf + p.len, json.c_str(), json.length());
    p.len += json.length();
    p.buf[p.len++] = '\r';
    p.buf[p.len++] = '\n';
    flushSlot(p);
}

void TcpPush_Loop() {
    for (PushSlot& p : slots) {
        if (!p.client) continue;
        // Xả RX: byte chưa đọc làm connected() vẫn true ở CLOSE_WAIT (buffer nullptr = bỏ dữ liệu)
        if (p.client.available()) p.client.read(nullptr, 2048);

        if (p.client.status() != SnSR::ESTABLISHED) {
            closeSlot(p, "client ngat ket noi");
        } else if (p.sending && !Eth_SendDone(p.client) && millis() - p.sendStart >= SEND_STALL_MS) {
            closeSlot(p, "gui qua thoi gian cho");
        } else {
            flushSlot(p);
        }
    }

    EthernetClient newClient = pushServer.accept();
    if (!newClient) return;
    newClient.setConnectionTimeout(100); // Giới hạn thời gian stop() chờ đóng kết nối

    for (PushSlot& p : slots) {
        if (p.client) continue;
        p.client = newClient;
        Eth_EnableKeepAlive(p.client);
        Diag_Log("[TCP PUSH] Client moi ket noi (slot %d)", (int)(&p - slots));
        queueLine(p, "{\"event\":\"connected\",\"ip\":\"" + Ethernet.localIP().toString()
                     + "\",\"port\":" + String(TCP_PUSH_PORT) + ",\"version\":\"1.0\"}");
        return;
    }

    // Đã đầy slot - từ chối
    static const char REJECT[] = "{\"event\":\"rejected\",\"reason\":\"max_clients\"}\r\n";
    Eth_Write(newClient, REJECT, sizeof(REJECT) - 1, 100);
    newClient.stop();
    Diag_Log("[TCP PUSH] Tu choi client moi: da du slot!");
}

void TcpPush_Broadcast(const String& json) {
    for (PushSlot& p : slots) {
        if (p.client) queueLine(p, json);
    }
}

uint8_t TcpPush_ClientCount() {
    uint8_t cnt = 0;
    for (PushSlot& p : slots) {
        if (p.client) cnt++;
    }
    return cnt;
}
