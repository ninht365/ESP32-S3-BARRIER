#include "relay_control.h"
#include "config.h"
#include "tcp_push.h"
#include "diag.h"
#include <Wire.h>
#include <esp_task_wdt.h>

static const uint32_t NO_DI_TIMEOUT_MS   = 2000; // Không tải: không có tín hiệu DI nào sau lệnh → tự hoàn tất
static const uint32_t LOST_DI_TIMEOUT_MS = 5000; // Có tải: mất tín hiệu DI chừng này mới coi là hết chạy, đèn nháy muộn không thành báo xong giả
static const uint32_t NO_DI_OPEN_HOLD_MS = 3000; // Không có DI: giữ OPEN thêm chừng này rồi nhả về IDLE
static const uint32_t CLOSE_GRACE_MS     = 1200; // Sau lệnh đóng, chờ cần rời công tắc hành trình mở
static const uint8_t  DI_FILTER_MS       = 45;   // DI phải mất tín hiệu liên tục chừng này mới coi là 0
static const uint32_t TCA_CHECK_MS       = 1000;

// ==========================================
// TRẠNG THÁI NỘI BỘ
// ==========================================
static unsigned long relayPulseStart[8] = {0};
static uint16_t      relayPulseMs[8]    = {0};
static bool          relayPulsing[8]    = {false};
static uint8_t       currentRelayState  = 0x00;
static bool          tcaOk              = true;

struct BarrierContext {
    uint8_t relayOpenCh;
    uint8_t relayCloseCh;
    uint8_t diFullyOpen;    // Số thứ tự DI (1..8)
    uint8_t diMovingClosed;
    BarrierState state = BARRIER_IDLE;
    unsigned long lastDIToggleTime = 0;
    bool lastDIMovingState = false;
    unsigned long cmdTime = 0;
    uint32_t noDiTimeout = NO_DI_TIMEOUT_MS;
    bool diActive = false;   // Đã thấy tín hiệu DI kể từ lệnh gần nhất
    bool closeGrace = false; // Đang bỏ qua DI_Open sau lệnh đóng
    unsigned long lastSignalTime = 0; // Lần cuối có ít nhất 1 DI kích
    // Hướng chạy: theo lệnh, hoặc ngược với vị trí đầu vừa xác nhận (vòng từ/remote chạy cần mà không qua mạch).
    // Chưa rõ thì chọn CLOSE: CLOSING vẫn nhận lệnh mở, còn OPENING thì bỏ qua.
    BarrierAction direction = ACTION_CLOSE;
};

static BarrierContext barriers[4] = {
    {B1_RELAY_OPEN, B1_RELAY_CLOSE, 2, 1}, // Ô tô 1
    {B2_RELAY_OPEN, B2_RELAY_CLOSE, 4, 3}, // Xe máy 1
    {B3_RELAY_OPEN, B3_RELAY_CLOSE, 6, 5}, // Xe máy 2
    {B4_RELAY_OPEN, B4_RELAY_CLOSE, 8, 7}, // Dự phòng
};

// ==========================================
// BỘ LỌC DI
// ==========================================
static const uint8_t DI_PINS[8] = {DI1_PIN, DI2_PIN, DI3_PIN, DI4_PIN, DI5_PIN, DI6_PIN, DI7_PIN, DI8_PIN};
static uint8_t diCount[8] = {0};
static bool    diLevel[8] = {false};

// Bộ tích phân có trễ: có tín hiệu cộng 2, mất tín hiệu trừ 1 mỗi ms. Khe hở 1-2ms quanh điểm 0V
// của 24V AC không kéo được về 0, còn xung nhiễu đơn lẻ không lên được tới ngưỡng.
static void sampleDI(uint8_t elapsedMs) {
    for (int i = 0; i < 8; i++) {
        // Optocoupler Active-LOW: LOW nghĩa là có điện áp kích vào chân DI
        if (digitalRead(DI_PINS[i]) == LOW) diCount[i] = min(diCount[i] + 2 * elapsedMs, (int)DI_FILTER_MS);
        else                                diCount[i] = max(diCount[i] - elapsedMs, 0);

        if (diCount[i] == DI_FILTER_MS) diLevel[i] = true;
        else if (diCount[i] == 0)       diLevel[i] = false;
    }
}

bool Relay_GetDI(uint8_t di) {
    return di >= 1 && di <= 8 && diLevel[di - 1];
}

// ==========================================
// THAO TÁC I2C THẤP
// ==========================================
static bool writeReg(uint8_t reg, uint8_t data) {
    Wire.beginTransmission(TCA9554_I2C_ADDR);
    Wire.write(reg);
    Wire.write(data);
    return Wire.endTransmission() == 0;
}

static bool readReg(uint8_t reg, uint8_t& data) {
    Wire.beginTransmission(TCA9554_I2C_ADDR);
    Wire.write(reg);
    if (Wire.endTransmission(false) != 0 || Wire.requestFrom((uint8_t)TCA9554_I2C_ADDR, (size_t)1) != 1) return false;
    data = Wire.read();
    return true;
}

// Ghi output (0x01) trước rồi mới bật chế độ OUTPUT (0x03): sau reset, thanh ghi output của
// TCA9554 là 0xFF nên làm ngược lại sẽ kích thoáng qua cả 8 relay.
static bool configureTCA9554() {
    return writeReg(0x01, currentRelayState) && writeReg(0x03, 0x00);
}

static void setTcaOk(bool ok) {
    if (ok != tcaOk) Diag_Log("[RELAY] TCA9554 %s", ok ? "DA PHUC HOI" : "LOI I2C! Dang thu phuc hoi...");
    tcaOk = ok;
}

// Chip I2C bị nhiễu có thể giữ SDA ở LOW mãi: phát 9 xung SCL + STOP để giải phóng bus
static void recoverI2C() {
    Wire.end();
    pinMode(I2C_SDA_PIN, INPUT_PULLUP);
    pinMode(I2C_SCL_PIN, OUTPUT_OPEN_DRAIN);
    for (int i = 0; i < 9; i++) {
        digitalWrite(I2C_SCL_PIN, LOW);  delayMicroseconds(5);
        digitalWrite(I2C_SCL_PIN, HIGH); delayMicroseconds(5);
    }
    digitalWrite(I2C_SCL_PIN, LOW);
    pinMode(I2C_SDA_PIN, OUTPUT_OPEN_DRAIN);
    digitalWrite(I2C_SDA_PIN, LOW);  delayMicroseconds(5);
    digitalWrite(I2C_SCL_PIN, HIGH); delayMicroseconds(5);
    digitalWrite(I2C_SDA_PIN, HIGH);
    Wire.begin(I2C_SDA_PIN, I2C_SCL_PIN);
    setTcaOk(configureTCA9554());
}

static bool writeTCA9554() {
    if (writeReg(0x01, currentRelayState)) return true;
    setTcaOk(false);
    recoverI2C();
    return tcaOk;
}

// Brownout/EMI làm TCA9554 reset về 0xFF (toàn bộ INPUT, relay nhả) mà không báo lỗi I2C.
// Phải so cả thanh ghi output: lệnh tắt relay bị mất do nhiễu sẽ để relay kẹt ON.
static void checkTCA9554() {
    uint8_t cfg, out;
    if (!readReg(0x03, cfg) || !readReg(0x01, out)) {
        setTcaOk(false);
        recoverI2C();
        return;
    }
    if (cfg != 0x00 || out != currentRelayState) {
        Diag_Log("[RELAY] TCA9554 sai lech (0x03 = 0x%02X, relay = 0x%02X, dung ra 0x%02X), ghi lai", cfg, out, currentRelayState);
        setTcaOk(configureTCA9554());
    } else {
        setTcaOk(true);
    }
}

// ==========================================
// KHỞI TẠO
// ==========================================
void Relay_Init() {
    Wire.begin(I2C_SDA_PIN, I2C_SCL_PIN);
    delay(10);

    // Tắt tất cả relay, cấu hình cả 8 chân TCA9554 là OUTPUT
    if (configureTCA9554()) Diag_Log("[RELAY] TCA9554 PHAT HIEN OK!");
    else                    setTcaOk(false);

    // Cấu hình DI Pins với INPUT_PULLUP (Optocoupler cách ly của Waveshare kích khi kéo xuống LOW)
    for (uint8_t pin : DI_PINS) pinMode(pin, INPUT_PULLUP);

    // Nạp sẵn bộ lọc để barrier đang OPEN/CLOSED được nhận đúng ngay, không báo OPENING giả lúc khởi động
    for (int i = 0; i < DI_FILTER_MS; i++) { sampleDI(1); delay(1); }
    for (BarrierContext& b : barriers) {
        b.lastDIMovingState = Relay_GetDI(b.diMovingClosed);
        b.lastDIToggleTime  = millis() - 3000;
    }

    Diag_Log("[RELAY] Khoi tao xong 4 Barrier.");
}

// ==========================================
// ĐIỀU KHIỂN KÊNH
// ==========================================
static void endPulse(uint8_t ch);

bool Relay_On(uint8_t ch) {
    if (ch < 1 || ch > 8) return false;

    // Interlock: không bao giờ để relay MỞ và ĐÓNG của cùng barrier (CH1/2, 3/4, 5/6, 7/8) bật đồng thời
    uint8_t opposite = ((ch - 1) ^ 1) + 1;
    if (relayPulsing[opposite - 1])                     endPulse(opposite);
    else if (currentRelayState & (1 << (opposite - 1))) Relay_Off(opposite);

    checkTCA9554(); // Chip vừa bị reset thì vẫn nhận lệnh ghi nhưng relay không đóng
    relayPulsing[ch - 1] = false;
    currentRelayState |= (1 << (ch - 1));
    if (writeTCA9554()) return true;
    currentRelayState &= ~(1 << (ch - 1)); // Đã báo lỗi thì không để relay tự bật muộn khi I2C sống lại
    return false;
}

bool Relay_Off(uint8_t ch) {
    if (ch < 1 || ch > 8) return false;
    relayPulsing[ch - 1] = false;
    currentRelayState &= ~(1 << (ch - 1));
    return writeTCA9554();
}

bool Relay_Pulse(uint8_t ch, uint16_t duration_ms) {
    if (!Relay_On(ch)) return false;
    relayPulseStart[ch - 1] = millis();
    relayPulseMs[ch - 1]    = duration_ms;
    relayPulsing[ch - 1]    = true;
    return true;
}

uint8_t Relay_GetState() {
    return currentRelayState;
}

static void endPulse(uint8_t ch) {
    Relay_Off(ch);
    TcpPush_Broadcast("{\"event\":\"relay_off\",\"channel\":" + String(ch)
                      + ",\"timestamp_ms\":" + String(millis()) + "}");
    Diag_Log("[RELAY] CH%d -> OFF (ket thuc xung)", ch);
}

static void broadcastState(uint8_t barrier_id) {
    TcpPush_Broadcast("{\"event\":\"barrier_state\",\"barrier\":" + String(barrier_id)
                      + ",\"state\":\"" + Relay_BarrierStateName(barriers[barrier_id - 1].state)
                      + "\",\"timestamp_ms\":" + String(millis()) + "}");
}

// ==========================================
// LOOP & STATE MACHINE
// ==========================================
void Relay_Loop() {
    static unsigned long lastRun = 0;
    static unsigned long lastTcaCheck = 0;
    unsigned long now = millis();
    if (now == lastRun) return; // Chạy tối đa 1 lần/ms để gọi được từ các vòng chờ
    // Giới hạn 5ms: loop bị trễ lâu không được để 1 mẫu đơn lẻ vượt qua bộ lọc
    sampleDI(min(now - lastRun, 5UL));
    lastRun = now;

    // 1. Tắt các relay đã hết thời gian pulse
    for (int i = 0; i < 8; i++) {
        if (relayPulsing[i] && now - relayPulseStart[i] >= relayPulseMs[i]) endPulse(i + 1);
    }

    if (now - lastTcaCheck >= TCA_CHECK_MS) {
        lastTcaCheck = now;
        checkTCA9554();
    }

    // 2. Cập nhật trạng thái 4 Barrier theo DI
    for (int i = 0; i < 4; i++) {
        BarrierContext& b = barriers[i];
        bool fullyOpen    = Relay_GetDI(b.diFullyOpen);
        bool movingClosed = Relay_GetDI(b.diMovingClosed);

        if (movingClosed != b.lastDIMovingState) {
            b.lastDIMovingState = movingClosed;
            b.lastDIToggleTime  = now;
        }

        // Vừa ra lệnh đóng: cần chưa kịp rời công tắc hành trình nên DI_Open cũ không có giá trị
        if (b.closeGrace) {
            if (!fullyOpen || now - b.cmdTime >= CLOSE_GRACE_MS) b.closeGrace = false;
            else fullyOpen = false;
        }

        if (fullyOpen || movingClosed) {
            b.diActive = true;
            b.lastSignalTime = now;
        }

        BarrierState newState = b.state;
        if (fullyOpen) {
            // Mở hoàn toàn: DI_Open = 1 (không quan tâm DI_MovingClosed)
            newState = BARRIER_OPEN;
            b.direction = ACTION_CLOSE;
            b.lastDIToggleTime = now; // 2s xác nhận đóng chỉ tính từ lúc rời vị trí mở
        } else if (movingClosed && now - b.lastDIToggleTime < 2000) {
            // Đang nâng/hạ: DI_Open = 0, DI_MovingClosed nhấp nháy 0/1 trong vòng 2s
            newState = (b.direction == ACTION_CLOSE) ? BARRIER_CLOSING : BARRIER_OPENING;
        } else if (movingClosed) {
            // Đóng hoàn toàn: DI_Open = 0, DI_MovingClosed = 1 giữ liên tục >= 2s
            newState = BARRIER_CLOSED;
            b.direction = ACTION_OPEN;
        } else if (!b.diActive && now - b.cmdTime >= b.noDiTimeout) {
            // Test không tải / đứt dây DI: tự hoàn tất để Web UI không bị khóa nút mãi
            if (b.state == BARRIER_OPENING)      newState = BARRIER_OPEN;
            else if (b.state == BARRIER_CLOSING) newState = BARRIER_CLOSED;
            // Vòng từ hạ cần mà mạch không biết: giữ OPEN mãi thì lệnh mở cho xe sau bị bỏ qua
            else if (b.state == BARRIER_OPEN && now - b.cmdTime >= b.noDiTimeout + NO_DI_OPEN_HOLD_MS) newState = BARRIER_IDLE;
        } else if (b.diActive && b.state != BARRIER_CLOSED && now - b.lastSignalTime >= LOST_DI_TIMEOUT_MS) {
            // Tuột dây DI hoặc cần dừng giữa chừng: không biết vị trí nữa, nhả ra để lệnh sau không bị bỏ qua.
            // CLOSED giữ nguyên: chân [7] của ZL38 có thể là lệnh đảo chiều, đóng lặp sẽ làm cần nâng lên.
            newState = BARRIER_IDLE;
            b.direction = ACTION_CLOSE;
        } else if (b.diActive && b.state == BARRIER_OPEN) {
            // Vừa rời vị trí mở, chưa đợi đèn nháy: báo ngay để xe đến lúc này mở lại được
            newState = BARRIER_CLOSING;
        }
        // Còn lại (cả 2 DI = 0): giữ nguyên trạng thái đang di chuyển, không có STOPPED

        if (newState != b.state) {
            b.state = newState;
            broadcastState(i + 1);
            Diag_Log("[BARRIER %d] DI_Close:%d DI_Open:%d%s => %s", i + 1, movingClosed, fullyOpen,
                     b.diActive ? "" : " (khong co DI)", Relay_BarrierStateName(newState));
        }
    }
}

// ==========================================
// BARRIER INTERLOCK STATE MACHINE
// ==========================================
BarrierState Relay_GetBarrierState(uint8_t barrier_id) {
    if (barrier_id < 1 || barrier_id > 4) return BARRIER_UNKNOWN;
    return barriers[barrier_id - 1].state;
}

const char* Relay_BarrierStateName(BarrierState state) {
    switch (state) {
        case BARRIER_IDLE:     return "IDLE";
        case BARRIER_OPENING:  return "OPENING";
        case BARRIER_OPEN:     return "OPEN";
        case BARRIER_CLOSING:  return "CLOSING";
        case BARRIER_CLOSED:   return "CLOSED";
        default:               return "UNKNOWN";
    }
}

BarrierResult Relay_BarrierCmd(uint8_t barrier_id, BarrierAction action, uint16_t duration_ms) {
    if (barrier_id < 1 || barrier_id > 4) return BARRIER_CMD_ERR_ID;
    BarrierContext& b = barriers[barrier_id - 1];

    bool isOpen = (action == ACTION_OPEN);
    BarrierState moving = isOpen ? BARRIER_OPENING : BARRIER_CLOSING;
    BarrierState done   = isOpen ? BARRIER_OPEN    : BARRIER_CLOSED;
    const char* actionName = isOpen ? "open" : "close";

    // OPEN chỉ là suy đoán (không có DI) thì vẫn mở lại: cần có thể đã tự hạ, bỏ qua là xe sau bị kẹt
    bool guessedOpen = isOpen && b.state == BARRIER_OPEN && !b.diActive;
    if ((b.state == moving || b.state == done) && !guessedOpen) {
        Diag_Log("[BARRIER %d] Bo qua lenh %s vi dang %s", barrier_id, actionName, Relay_BarrierStateName(b.state));
        return BARRIER_CMD_IGNORED;
    }

    // Pulse lệnh điều khiển nút bấm. Relay không bật được thì giữ nguyên trạng thái barrier.
    uint8_t ch = isOpen ? b.relayOpenCh : b.relayCloseCh;
    if (!Relay_Pulse(ch, duration_ms)) {
        Diag_Log("[BARRIER %d] LOI: khong bat duoc CH%d, lenh %s khong duoc thuc hien", barrier_id, ch, actionName);
        return BARRIER_CMD_ERR_RELAY;
    }

    b.state            = moving;
    b.direction        = action;
    b.noDiTimeout      = b.diActive ? LOST_DI_TIMEOUT_MS : NO_DI_TIMEOUT_MS; // Lượt trước có DI nghĩa là có tải
    b.diActive         = false;
    b.closeGrace       = !isOpen;
    b.cmdTime          = millis();
    b.lastDIToggleTime = b.cmdTime;
    b.lastSignalTime   = b.cmdTime;

    TcpPush_Broadcast("{\"event\":\"barrier_cmd\",\"barrier\":" + String(barrier_id)
                      + ",\"channel\":" + String(ch)
                      + ",\"action\":\"" + actionName
                      + "\",\"duration_ms\":" + String(duration_ms)
                      + ",\"timestamp_ms\":" + String(millis()) + "}");
    broadcastState(barrier_id);

    Diag_Log("[BARRIER %d] Nhan lenh %s (CH%d xung %dms) -> State: %s",
             barrier_id, actionName, ch, duration_ms, Relay_BarrierStateName(b.state));
    return BARRIER_CMD_OK;
}

// ==========================================
// CHẨN ĐOÁN
// ==========================================
// Không quét GPIO 4-11 (DI1-DI8): Wire.begin() sẽ phá cấu hình INPUT_PULLUP của DI
static const uint8_t PIN_CANDIDATES[][2] = {
    {42, 41},  // Waveshare ESP32-S3 (chuẩn)
    {1,  2},
    {21, 47},
    {3,  46},
};
static const int NUM_PIN_CANDIDATES = sizeof(PIN_CANDIDATES) / sizeof(PIN_CANDIDATES[0]);

String Relay_I2CScan() {
    String result = "{\"results\":[";
    bool firstPair = true;
    for (int p = 0; p < NUM_PIN_CANDIDATES; p++) {
        uint8_t sda = PIN_CANDIDATES[p][0];
        uint8_t scl = PIN_CANDIDATES[p][1];
        esp_task_wdt_reset(); // Bus bị kẹt: mỗi địa chỉ chờ tới 50ms
        Wire.end();
        Wire.begin(sda, scl);
        delay(5);

        String devicesFound = "";
        bool firstDev = true;
        for (uint8_t addr = 1; addr < 127; addr++) {
            Wire.beginTransmission(addr);
            if (Wire.endTransmission() == 0) {
                if (!firstDev) devicesFound += ",";
                char buf[8]; sprintf(buf, "\"0x%02X\"", addr);
                devicesFound += buf;
                firstDev = false;
            }
        }
        if (devicesFound.length() > 0) {
            if (!firstPair) result += ",";
            result += "{\"sda\":" + String(sda) + ",\"scl\":" + String(scl)
                    + ",\"devices\":[" + devicesFound + "]}";
            firstPair = false;
        }
    }
    Wire.end();
    Wire.begin(I2C_SDA_PIN, I2C_SCL_PIN); // Khôi phục về chân chuẩn
    result += "],\"current_sda\":" + String(I2C_SDA_PIN)
            + ",\"current_scl\":" + String(I2C_SCL_PIN) + "}";
    return result;
}

bool Relay_WriteRaw(uint8_t data) {
    currentRelayState = data;
    Diag_Log("[RELAY RAW] Ghi 0x%02X vao TCA9554", data);
    return writeTCA9554();
}
