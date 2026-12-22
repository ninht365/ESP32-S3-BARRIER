#pragma once
#include <Arduino.h>
struct EthernetClient {};
// Giống Arduino core: fromString() nhận cả IPv6
struct IPAddress {
    uint8_t b[4] = {0, 0, 0, 0};
    IPAddress() {}
    IPAddress(uint8_t a, uint8_t c, uint8_t d, uint8_t e) : b{a, c, d, e} {}
    uint8_t operator[](int i) const { return b[i]; }
    bool fromString(const String& s) {
        if (s.find(':') != std::string::npos) return true;
        unsigned v[4]; char extra;
        if (sscanf(s.c_str(), "%u.%u.%u.%u%c", &v[0], &v[1], &v[2], &v[3], &extra) != 4) return false;
        for (int i = 0; i < 4; i++) { if (v[i] > 255) return false; b[i] = v[i]; }
        return true;
    }
    String toString() const { char t[16]; snprintf(t, sizeof(t), "%u.%u.%u.%u", b[0], b[1], b[2], b[3]); return t; }
};
