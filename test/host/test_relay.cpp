// Test state machine barrier trên máy tính, không cần mạch. Chạy từ thư mục gốc:
//   g++ -std=c++17 -Itest/host/stubs -Iinclude test/host/test_relay.cpp src/relay_control.cpp -o .pio/test_relay && .pio/test_relay
#include <Arduino.h>
#include <Wire.h>
#include <cstdarg>
#include <functional>
#include <vector>
#include "config.h"
#include "relay_control.h"

#define CHECK(cond) do { if (!(cond)) { printf("FAIL dong %d: %s (t=%u)\n", __LINE__, #cond, nowMs); failures++; } } while (0)

FakeWire Wire;
static uint32_t nowMs = 0xFFFFFFFFu - 20000; // millis() tràn giữa chừng bài test
static int failures = 0;
static std::vector<std::string> events;
static std::function<bool(uint8_t)> diActive = [](uint8_t) { return false; }; // theo số GPIO

uint32_t millis32() { return nowMs; }
void delay(unsigned long ms) { nowMs += ms; }
int digitalRead(uint8_t pin) { return diActive(pin) ? LOW : HIGH; }
void Diag_Log(const char*, ...) {}
void TcpPush_Broadcast(const String& json) { events.push_back(json); }

static void run(uint32_t ms) { while (ms--) { nowMs++; Relay_Loop(); } }
static int count(const std::string& s) { int n = 0; for (auto& e : events) n += e.find(s) != std::string::npos; return n; }
static bool ac() { return nowMs % 10 < 8; }                 // 24V AC 50Hz: mất 2ms mỗi 10ms
static bool blink() { return (nowMs / 500) % 2 && ac(); }   // Đèn báo chạy 1Hz
static BarrierState st(int id) { return Relay_GetBarrierState(id); }

int main() {
    // Barrier 3 đang đóng sẵn (DI5 = 1 dạng AC) khi khởi động: không được báo OPENING giả
    diActive = [](uint8_t p) { return p == DI5_PIN && ac(); };
    Relay_Init();
    CHECK(!Wire.allOnGlitch);
    CHECK(Wire.regs[3] == 0x00 && Wire.regs[1] == 0x00);
    run(50);
    CHECK(st(3) == BARRIER_CLOSED);
    CHECK(count("OPENING") == 0);
    CHECK(st(1) == BARRIER_IDLE);
    diActive = [](uint8_t) { return false; };

    // Không tải: tự hoàn tất sau 2s, xung relay 400ms
    events.clear();
    CHECK(Relay_BarrierCmd(1, ACTION_OPEN) == BARRIER_CMD_OK);
    CHECK(Relay_BarrierCmd(1, ACTION_OPEN) == BARRIER_CMD_IGNORED);
    run(399); CHECK(Relay_GetState() == 0x01);
    run(1);   CHECK(Relay_GetState() == 0x00);
    CHECK(count("relay_off") == 1);
    run(1599); CHECK(st(1) == BARRIER_OPENING);
    run(1);    CHECK(st(1) == BARRIER_OPEN);
    CHECK(count("\"state\":\"OPEN\"") == 1);
    CHECK(Relay_BarrierCmd(1, ACTION_CLOSE) == BARRIER_CMD_OK);
    run(1999); CHECK(st(1) == BARRIER_CLOSING);
    run(1);    CHECK(st(1) == BARRIER_CLOSED);

    // Hiện trường không đấu DI: xe nào đến cũng phải mở được, dù không ai gửi lệnh đóng
    for (int car = 0; car < 5; car++) {
        events.clear();
        CHECK(Relay_BarrierCmd(1, ACTION_OPEN) == BARRIER_CMD_OK && Relay_GetState() == 0x01);
        run(2000); CHECK(st(1) == BARRIER_OPEN);
        run(2999); CHECK(st(1) == BARRIER_OPEN);
        run(1);    CHECK(st(1) == BARRIER_IDLE);
        CHECK(count("barrier_state") == 3); // OPENING, OPEN, IDLE
        run(car * 60000); CHECK(st(1) == BARRIER_IDLE);
    }
    // Xe sau bám sát: OPEN chỉ là suy đoán nên lệnh mở vẫn phải kích relay lại
    for (int car = 0; car < 3; car++) {
        CHECK(Relay_BarrierCmd(1, ACTION_OPEN) == BARRIER_CMD_OK && Relay_GetState() == 0x01);
        run(2500); CHECK(st(1) == BARRIER_OPEN);
    }
    run(5000); CHECK(st(1) == BARRIER_IDLE);
    CHECK(Relay_BarrierCmd(1, ACTION_CLOSE) == BARRIER_CMD_OK);
    run(60000); CHECK(st(1) == BARRIER_CLOSED);

    // Đảo chiều giữa xung: relay chiều cũ phải tắt trước, có relay_off, không bật đồng thời
    events.clear();
    Relay_BarrierCmd(1, ACTION_OPEN);
    run(100);
    CHECK(Relay_BarrierCmd(1, ACTION_CLOSE) == BARRIER_CMD_OK);
    CHECK(Relay_GetState() == 0x02 && Wire.regs[1] == 0x02);
    CHECK(count("relay_off\",\"channel\":1") == 1);
    run(350); CHECK(Relay_GetState() == 0x02); // Timer cũ của CH1 không được cắt CH2
    run(50);  CHECK(Relay_GetState() == 0x00);

    // Relay_On giữa lúc đang xung thì giữ nguyên, không bị timer cũ tắt
    Relay_Pulse(8, 400); run(100); Relay_On(8); run(1000);
    CHECK(Relay_GetState() == 0x80);
    Relay_Off(8);

    // Có tải thật trên barrier 2, tín hiệu AC: nâng 7s (quá NO_DI_TIMEOUT) rồi mở hoàn toàn
    events.clear();
    Relay_BarrierCmd(2, ACTION_OPEN);
    diActive = [](uint8_t p) { return p == DI3_PIN && blink(); };
    run(7000); CHECK(st(2) == BARRIER_OPENING);
    diActive = [](uint8_t p) { return p == DI4_PIN && ac(); };
    run(30000); CHECK(st(2) == BARRIER_OPEN); // Có DI xác nhận thì giữ OPEN, không nhả
    CHECK(Relay_BarrierCmd(2, ACTION_OPEN) == BARRIER_CMD_IGNORED);
    CHECK(count("barrier_state\",\"barrier\":2") == 2); // OPENING, OPEN - không nháy

    // Đóng từ OPEN: công tắc hành trình còn = 1 thêm 800ms, không được nhảy ngược về OPEN
    events.clear();
    Relay_BarrierCmd(2, ACTION_CLOSE);
    run(800); CHECK(st(2) == BARRIER_CLOSING);
    // Đèn chạy nháy muộn: có tải thì không được tự báo CLOSED sau 2s
    diActive = [](uint8_t) { return false; };
    run(2500); CHECK(st(2) == BARRIER_CLOSING);
    diActive = [](uint8_t p) { return p == DI3_PIN && blink(); };
    run(6000); CHECK(st(2) == BARRIER_CLOSING);
    diActive = [](uint8_t p) { return p == DI3_PIN && ac(); };
    run(2700); CHECK(st(2) == BARRIER_CLOSED);
    CHECK(count("barrier_state\",\"barrier\":2") == 2); // CLOSING, CLOSED

    // Ra lệnh đóng nhưng cần không nhúc nhích: hết grace phải báo lại OPEN
    diActive = [](uint8_t p) { return p == DI4_PIN && ac(); };
    run(100);  CHECK(st(2) == BARRIER_OPEN);
    Relay_BarrierCmd(2, ACTION_CLOSE);
    run(1190); CHECK(st(2) == BARRIER_CLOSING);
    run(20);   CHECK(st(2) == BARRIER_OPEN);

    // Nhiễu EMI: xung 3ms mỗi 100ms trên DI8 không được tính là tín hiệu
    diActive = [](uint8_t p) { return p == DI8_PIN && nowMs % 100 < 3; };
    run(3000); CHECK(!Relay_GetDI(8) && st(4) == BARRIER_IDLE);
    // Mất tín hiệu thật được nhận sau ~45ms
    diActive = [](uint8_t p) { return p == DI8_PIN; };
    run(40); CHECK(Relay_GetDI(8));
    diActive = [](uint8_t) { return false; };
    run(40); CHECK(Relay_GetDI(8));
    run(10); CHECK(!Relay_GetDI(8));

    // Sơ đồ chân hiện trường: barrier N mở bằng CH(2N-1), đóng bằng CH(2N), DI(2N-1) chạy/đóng, DI(2N) mở hoàn toàn
    static int id;
    for (id = 1; id <= 4; id++) {
        diActive = [](uint8_t p) { return p == DI1_PIN + 2 * id - 1; };
        run(200); CHECK(st(id) == BARRIER_OPEN);
        CHECK(Relay_BarrierCmd(id, ACTION_CLOSE) == BARRIER_CMD_OK && Relay_GetState() == 1 << (2 * id - 1));
        diActive = [](uint8_t p) { return p == DI1_PIN + 2 * id - 2; };
        run(2200); CHECK(st(id) == BARRIER_CLOSED && Relay_GetState() == 0x00);
        CHECK(Relay_BarrierCmd(id, ACTION_OPEN) == BARRIER_CMD_OK && Relay_GetState() == 1 << (2 * id - 2));
        run(400);
    }
    diActive = [](uint8_t) { return false; };
    run(6000);

    // Có DI, vòng từ/remote tự chạy cần mà mạch không ra lệnh: hướng suy từ vị trí đầu, không theo lệnh cuối
    static const auto lamp = [](uint8_t p) { return p == DI1_PIN && blink(); };   // đang chạy
    static const auto top  = [](uint8_t p) { return p == DI2_PIN && ac(); };      // mở hoàn toàn
    static const auto down = [](uint8_t p) { return p == DI1_PIN && ac(); };      // đóng hoàn toàn
    static const auto none = [](uint8_t) { return false; };
    Relay_BarrierCmd(1, ACTION_OPEN);
    diActive = lamp; run(4000); CHECK(st(1) == BARRIER_OPENING);
    diActive = top;  run(10000); CHECK(st(1) == BARRIER_OPEN);
    events.clear();
    diActive = none; run(100); CHECK(st(1) == BARRIER_CLOSING); // Rời vị trí mở là đang hạ, không đợi đèn nháy
    diActive = lamp; run(3000); CHECK(st(1) == BARRIER_CLOSING);
    CHECK(count("OPENING") == 0);
    CHECK(Relay_BarrierCmd(1, ACTION_OPEN) == BARRIER_CMD_OK && Relay_GetState() == 0x01); // Xe đến lúc cần đang hạ
    run(4000); CHECK(st(1) == BARRIER_OPENING);
    diActive = top;  run(5000); CHECK(st(1) == BARRIER_OPEN);
    diActive = lamp; run(4000); CHECK(st(1) == BARRIER_CLOSING);
    diActive = down; run(1000); CHECK(st(1) == BARRIER_CLOSING); // Vừa chạm đáy, chưa đủ 2s: vẫn phải nhận lệnh mở
    CHECK(Relay_BarrierCmd(1, ACTION_OPEN) == BARRIER_CMD_OK);
    diActive = lamp; run(4000);
    diActive = top;  run(1000);
    CHECK(Relay_BarrierCmd(1, ACTION_CLOSE) == BARRIER_CMD_OK);
    diActive = lamp; run(4000);
    diActive = down; run(3000); CHECK(st(1) == BARRIER_CLOSED);
    diActive = lamp; run(4000); CHECK(st(1) == BARRIER_OPENING); // Mở bằng remote sau lệnh đóng
    diActive = top;  run(1000); CHECK(st(1) == BARRIER_OPEN);

    // Đèn sáng cả khi cần ở trên: rời vị trí mở không được báo CLOSED ngay
    diActive = [](uint8_t p) { return (p == DI1_PIN || p == DI2_PIN) && ac(); };
    run(10000); CHECK(st(1) == BARRIER_OPEN);
    diActive = down; run(1000); CHECK(st(1) == BARRIER_CLOSING);
    run(2000); CHECK(st(1) == BARRIER_CLOSED);

    // Mất cả 2 DI khi đang OPEN / OPENING / CLOSING: nhả về IDLE, lệnh mở sau đó phải chạy
    diActive = top;  run(1000); CHECK(st(1) == BARRIER_OPEN);
    diActive = none; run(4900); CHECK(st(1) == BARRIER_CLOSING);
    run(200); CHECK(st(1) == BARRIER_IDLE);
    CHECK(Relay_BarrierCmd(1, ACTION_OPEN) == BARRIER_CMD_OK);
    diActive = lamp; run(2000);
    diActive = none; run(6000); CHECK(st(1) == BARRIER_IDLE);
    CHECK(Relay_BarrierCmd(1, ACTION_CLOSE) == BARRIER_CMD_OK);
    diActive = lamp; run(2000);
    diActive = none; run(6000); CHECK(st(1) == BARRIER_IDLE);
    for (int car = 0; car < 3; car++) { // Tuột hẳn dây DI: các xe sau vẫn mở được
        CHECK(Relay_BarrierCmd(1, ACTION_OPEN) == BARRIER_CMD_OK);
        run(8000); CHECK(st(1) == BARRIER_IDLE);
    }

    // Chỉ đứt dây chân 5: không thấy vị trí mở, cần tự hạ vẫn phải nhận lệnh mở
    CHECK(Relay_BarrierCmd(1, ACTION_OPEN) == BARRIER_CMD_OK);
    diActive = lamp; run(4000);
    diActive = none; run(10000); CHECK(st(1) == BARRIER_IDLE);
    diActive = lamp; run(2000); CHECK(st(1) == BARRIER_CLOSING);
    CHECK(Relay_BarrierCmd(1, ACTION_OPEN) == BARRIER_CMD_OK);
    diActive = none; run(10000);

    // TCA9554 bị reset về 0xFF: khôi phục cấu hình và đúng relay đang bật
    Relay_On(5);
    Wire.regs[1] = Wire.regs[3] = 0xFF;
    run(1001);
    CHECK(Wire.regs[3] == 0x00 && Wire.regs[1] == 0x10 && !Wire.allOnGlitch);

    // Lỗi I2C đúng lúc tắt relay: relay không được kẹt ON
    Wire.failNext = 1; Relay_Off(5);
    CHECK(Wire.regs[1] == 0x00);
    Relay_On(5); Wire.failNext = 3; Relay_Off(5);
    run(1100);
    CHECK(Wire.regs[1] == 0x00);

    // I2C lỗi liên tiếp lúc nhả xung rồi sống lại: relay phải được tắt trong 1s
    for (int fails = 1; fails <= 6; fails++) {
        CHECK(Relay_BarrierCmd(4, ACTION_OPEN) == BARRIER_CMD_OK);
        run(399); CHECK(Wire.regs[1] == 0x40);
        Wire.failNext = fails; run(4000);
        CHECK(Wire.regs[1] == 0x00);
        run(6000);
    }

    // I2C chết hẳn: báo lỗi, giữ nguyên trạng thái, relay không tự bật muộn khi I2C sống lại
    events.clear();
    Wire.failNext = 1 << 30;
    CHECK(Relay_BarrierCmd(4, ACTION_OPEN) == BARRIER_CMD_ERR_RELAY);
    CHECK(!Relay_On(3) && !Relay_Pulse(3, 400) && !Relay_Off(3));
    run(3000); CHECK(st(4) == BARRIER_IDLE && events.empty());
    Wire.failNext = 0; run(2000);
    CHECK(Wire.regs[1] == 0x00 && Relay_GetState() == 0x00);
    // Chip vừa reset, chưa tới lượt kiểm tra định kỳ: lệnh mở vẫn phải đóng được relay
    Wire.regs[1] = Wire.regs[3] = 0xFF;
    CHECK(Relay_BarrierCmd(4, ACTION_OPEN) == BARRIER_CMD_OK && Wire.regs[3] == 0x00 && Wire.regs[1] == 0x40);
    run(8000);

    // Kênh thô cũng có interlock: bật chiều này thì tắt chiều kia
    for (int ch = 1; ch <= 8; ch++) { Relay_On(ch); CHECK((Wire.regs[1] & (Wire.regs[1] >> 1) & 0x55) == 0); }
    CHECK(Wire.regs[1] == 0xAA);
    CHECK(Relay_WriteRaw(0x00) && Wire.regs[1] == 0x00);
    events.clear();
    Relay_Pulse(1, 400); Relay_Pulse(2, 400);
    CHECK(Wire.regs[1] == 0x02 && count("\"relay_off\",\"channel\":1") == 1);
    run(1000); CHECK(Wire.regs[1] == 0x00);

    printf(failures ? "%d LOI\n" : "PASS\n", failures);
    return failures != 0;
}
