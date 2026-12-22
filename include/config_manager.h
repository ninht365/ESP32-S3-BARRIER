#ifndef CONFIG_MANAGER_H
#define CONFIG_MANAGER_H

#include <Arduino.h>
#include <Preferences.h>
#include <Ethernet.h>

// Đọc cấu hình mạng từ NVS khi khởi động
void Config_Init();

// Lấy giá trị IP hiện tại (đã đọc từ NVS hoặc mặc định)
IPAddress Config_GetIP();
IPAddress Config_GetGateway();
IPAddress Config_GetSubnet();

// Lưu cấu hình mạng mới vào NVS, trả về true nếu IP hợp lệ
bool Config_SaveNetwork(const String& ip, const String& gateway, const String& subnet);

// Tên barrier do người dùng đặt (UTF-8), rỗng nếu chưa đặt. barrier_id: 1 đến 4
String Config_GetBarrierName(uint8_t barrier_id);

// Lưu tên vào NVS, tên rỗng là xóa. Trả về false nếu tên không hợp lệ hoặc ghi NVS lỗi
bool Config_SetBarrierName(uint8_t barrier_id, const String& name);

// Lấy JSON thông tin cấu hình hiện tại
String Config_GetJson();

#endif // CONFIG_MANAGER_H
