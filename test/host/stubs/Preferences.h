// NVS giả lập trong RAM
#pragma once
#include <Arduino.h>
#include <map>
inline std::map<std::string, std::string> NVS; // "namespace/key" -> giá trị
struct Preferences {
    std::string ns;
    bool begin(const char* name, bool) { ns = std::string(name) + "/"; return true; }
    void end() {}
    String getString(const char* k, const char* def) { auto i = NVS.find(ns + k); return i == NVS.end() ? String(def) : String(i->second); }
    size_t putString(const char* k, const String& v) { NVS[ns + k] = v; return v.length(); }
    bool isKey(const char* k) { return NVS.count(ns + k) > 0; }
    bool remove(const char* k) { return NVS.erase(ns + k) > 0; }
};
