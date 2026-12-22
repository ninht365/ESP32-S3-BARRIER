#ifndef RELAY_CONTROL_H
#define RELAY_CONTROL_H

#include <Arduino.h>

// ==========================================
// CẤU HÌNH BARRIER
// ==========================================

// Lệnh điều khiển Barrier
typedef enum {
    ACTION_OPEN  = 1,
    ACTION_CLOSE = 2
} BarrierAction;

// Trạng thái Barrier (Dựa trên đọc tín hiệu DI)
typedef enum {
    BARRIER_UNKNOWN  = 0,
    BARRIER_IDLE     = 1,   // Trạng thái rảnh ban đầu khi chưa đọc được tín hiệu
    BARRIER_OPENING  = 2,   // Đang nâng
    BARRIER_OPEN     = 3,   // Đã mở hoàn toàn
    BARRIER_CLOSING  = 4,   // Đang hạ
    BARRIER_CLOSED   = 5,   // Đã đóng hoàn toàn
} BarrierState;

// Kết quả trả về khi gọi lệnh Barrier
typedef enum {
    BARRIER_CMD_OK        = 0,  // Lệnh được chấp nhận và thực thi
    BARRIER_CMD_BUSY      = 1,  // Đang bận, yêu cầu bị từ chối
    BARRIER_CMD_PREEMPTED = 2,  // Đã chen ngang thành công
    BARRIER_CMD_ERR_ID    = 3,  // Sai ID barrier (hỗ trợ từ 1 đến 4)
    BARRIER_CMD_IGNORED   = 4,  // Bỏ qua do trùng trạng thái
    BARRIER_CMD_ERR_RELAY = 5,  // Không bật được relay (lỗi I2C), barrier không chạy
} BarrierResult;

// ==========================================
// HÀM ĐIỀU KHIỂN RELAY NGUYÊN THUỶ (8 kênh)
// ==========================================
void Relay_Init();
void Relay_Loop();                                    // Gọi trong loop() để xử lý pulse timer và DI State Machine
// Trả về false nếu ghi I2C lỗi. Bật 1 kênh sẽ tự tắt kênh ngược chiều của cùng barrier.
bool Relay_Pulse(uint8_t ch, uint16_t duration_ms);  // Xung kênh ch trong duration_ms ms
bool Relay_On(uint8_t ch);                            // Bật kênh ch giữ nguyên
bool Relay_Off(uint8_t ch);                           // Tắt kênh ch
uint8_t Relay_GetState();                             // Trả về byte trạng thái 8 kênh
bool Relay_GetDI(uint8_t di);                         // DI1..DI8 sau bộ lọc, true = đang có điện áp kích

// ==========================================
// HÀM ĐIỀU KHIỂN BARRIER (Hỗ trợ 4 Barrier)
// ==========================================
// barrier_id: 1 đến 4
BarrierResult  Relay_BarrierCmd(uint8_t barrier_id, BarrierAction action, uint16_t duration_ms = 400);
BarrierState   Relay_GetBarrierState(uint8_t barrier_id);
const char*    Relay_BarrierStateName(BarrierState state);

// ==========================================
// HÀM CHẨN ĐOÁN
// ==========================================
String Relay_I2CScan();
bool   Relay_WriteRaw(uint8_t data);

#endif // RELAY_CONTROL_H
