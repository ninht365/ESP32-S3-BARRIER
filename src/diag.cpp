#include "diag.h"
#include <esp_system.h>

static const int LOG_LINES = 48;
static char     logLines[LOG_LINES][128];
static uint32_t logCount = 0;

void Diag_Log(const char* fmt, ...) {
    char* line = logLines[logCount++ % LOG_LINES];
    int n = snprintf(line, sizeof(logLines[0]), "%lu.%03lus ", millis() / 1000, millis() % 1000);
    va_list args;
    va_start(args, fmt);
    vsnprintf(line + n, sizeof(logLines[0]) - n, fmt, args);
    va_end(args);
    Serial.println(line);
}

String Diag_GetLogs() {
    String out;
    out.reserve(sizeof(logLines));
    for (uint32_t i = (logCount > LOG_LINES) ? logCount - LOG_LINES : 0; i < logCount; i++) {
        out += logLines[i % LOG_LINES];
        out += '\n';
    }
    return out;
}

const char* Diag_ResetReason() {
    switch (esp_reset_reason()) {
        case ESP_RST_POWERON:  return "POWERON";
        case ESP_RST_EXT:      return "EXTERNAL";
        case ESP_RST_SW:       return "SOFTWARE";
        case ESP_RST_PANIC:    return "PANIC";
        case ESP_RST_INT_WDT:  return "INT_WDT";
        case ESP_RST_TASK_WDT: return "TASK_WDT";
        case ESP_RST_WDT:      return "WDT";
        case ESP_RST_BROWNOUT: return "BROWNOUT";
        case ESP_RST_USB:      return "USB";
        default:               return "UNKNOWN";
    }
}
