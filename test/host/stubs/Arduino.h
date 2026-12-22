// Bản giả lập tối thiểu của Arduino core để chạy src/relay_control.cpp trên máy tính
#pragma once
#include <algorithm>
#include <cstdint>
#include <cstdio>
#include <string>
using std::max;
using std::min;

enum { LOW = 0, HIGH = 1, INPUT_PULLUP = 5, OUTPUT_OPEN_DRAIN = 19 };

struct String : std::string {
    String(const char* s = "") : std::string(s) {}
    String(const std::string& s) : std::string(s) {}
    String(int v) : std::string(std::to_string(v)) {}
    String(unsigned long v) : std::string(std::to_string(v)) {}
    int indexOf(char c) const { size_t i = find(c); return i == npos ? -1 : (int)i; }
};
inline String operator+(const String& a, const String& b) { return String((const std::string&)a + (const std::string&)b); }
inline String operator+(const String& a, const char* b)   { return String((const std::string&)a + b); }
inline String operator+(const char* a, const String& b)   { return String(a + (const std::string&)b); }

uint32_t millis32();
#define millis() ((unsigned long)millis32())
void delay(unsigned long ms);
inline void delayMicroseconds(unsigned) {}
int  digitalRead(uint8_t pin);
inline void digitalWrite(uint8_t, uint8_t) {}
inline void pinMode(uint8_t, uint8_t) {}
