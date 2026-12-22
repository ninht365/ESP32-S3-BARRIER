// TCA9554 giả lập: 2 thanh ghi output (0x01) và config (0x03)
#pragma once
#include <cstddef>
#include <cstdint>
struct FakeWire {
    uint8_t regs[4] = {0, 0xFF, 0, 0xFF};
    int failNext = 0;                 // Số giao dịch I2C sắp tới sẽ lỗi
    bool allOnGlitch = false;         // Relay từng bị kích bởi output mặc định 0xFF
    uint8_t buf[4]; int len = 0;
    void begin(int, int) {}
    void end() {}
    void beginTransmission(uint8_t) { len = 0; }
    void write(uint8_t b) { if (len < 4) buf[len++] = b; }
    uint8_t endTransmission(bool = true) {
        if (failNext > 0) { failNext--; return 2; }
        if (len == 2) regs[buf[0]] = buf[1];
        if (regs[3] == 0x00 && regs[1] == 0xFF) allOnGlitch = true;
        return 0;
    }
    size_t requestFrom(uint8_t, size_t) { return 1; }
    int read() { return regs[buf[0]]; }
};
extern FakeWire Wire;
