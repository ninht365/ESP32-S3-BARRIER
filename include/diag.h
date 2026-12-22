#ifndef DIAG_H
#define DIAG_H

#include <Arduino.h>

// Ghi 1 dòng log ra Serial và ring-buffer trong RAM (không cần '\n' ở cuối)
void Diag_Log(const char* fmt, ...) __attribute__((format(printf, 1, 2)));

// Các dòng log gần nhất, cũ trước mới sau
String Diag_GetLogs();

// Lý do reset gần nhất (esp_reset_reason)
const char* Diag_ResetReason();

#endif // DIAG_H
