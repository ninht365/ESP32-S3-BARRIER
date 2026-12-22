#include "config_manager.h"
#include "diag.h"

static Preferences prefs;
static IPAddress storedIP(192, 168, 1, 200);
static IPAddress storedGW(192, 168, 1, 1);
static IPAddress storedSN(255, 255, 255, 0);

static const char* const NAME_KEYS[4] = {"name1", "name2", "name3", "name4"};
static const size_t NAME_MAX_BYTES = 60; // 20 ký tự tiếng Việt
static String barrierNames[4];

void Config_Init() {
    prefs.begin("netcfg", false); // read-write

    String ip = prefs.getString("ip", "192.168.1.200");
    String gw = prefs.getString("gw", "192.168.1.1");
    String sn = prefs.getString("sn", "255.255.255.0");
    prefs.end();

    if (!storedIP.fromString(ip)) storedIP = IPAddress(192, 168, 1, 200);
    if (!storedGW.fromString(gw)) storedGW = IPAddress(192, 168, 1,   1);
    if (!storedSN.fromString(sn)) storedSN = IPAddress(255, 255, 255, 0);

    prefs.begin("barrier", false); // Namespace riêng, không đụng tới cấu hình mạng
    for (int i = 0; i < 4; i++) barrierNames[i] = prefs.getString(NAME_KEYS[i], "");
    prefs.end();

    Diag_Log("[CONFIG] Doc NVS: IP=%s GW=%s SN=%s",
                  storedIP.toString().c_str(),
                  storedGW.toString().c_str(),
                  storedSN.toString().c_str());
}

IPAddress Config_GetIP()      { return storedIP; }
IPAddress Config_GetGateway() { return storedGW; }
IPAddress Config_GetSubnet()  { return storedSN; }

bool Config_SaveNetwork(const String& ip, const String& gateway, const String& subnet) {
    IPAddress testIP, testGW, testSN;
    if (!testIP.fromString(ip))      { Diag_Log("[CONFIG] IP khong hop le: %s", ip.c_str());      return false; }
    if (!testGW.fromString(gateway)) { Diag_Log("[CONFIG] GW khong hop le: %s", gateway.c_str()); return false; }
    if (!testSN.fromString(subnet))  { Diag_Log("[CONFIG] SN khong hop le: %s", subnet.c_str());  return false; }

    prefs.begin("netcfg", false); // read-write
    prefs.putString("ip", ip);
    prefs.putString("gw", gateway);
    prefs.putString("sn", subnet);
    prefs.end();

    storedIP = testIP;
    storedGW = testGW;
    storedSN = testSN;
    Diag_Log("[CONFIG] Da luu: IP=%s GW=%s SN=%s", ip.c_str(), gateway.c_str(), subnet.c_str());
    return true;
}

String Config_GetBarrierName(uint8_t barrier_id) {
    return (barrier_id >= 1 && barrier_id <= 4) ? barrierNames[barrier_id - 1] : String();
}

bool Config_SetBarrierName(uint8_t barrier_id, const String& name) {
    if (barrier_id < 1 || barrier_id > 4 || name.length() > NAME_MAX_BYTES) return false;
    // Tên được chép thẳng vào JSON của /api/status nên chặn các ký tự làm hỏng JSON
    for (unsigned int i = 0; i < name.length(); i++) {
        char c = name[i];
        if ((uint8_t)c < 0x20 || c == '"' || c == '\\') return false;
    }

    const char* key = NAME_KEYS[barrier_id - 1];
    prefs.begin("barrier", false);
    bool saved = true;
    if (name.length() > 0)     saved = prefs.putString(key, name) > 0;
    else if (prefs.isKey(key)) saved = prefs.remove(key);
    prefs.end();
    if (saved) barrierNames[barrier_id - 1] = name;
    return saved;
}

String Config_GetJson() {
    return "{\"ip\":\"" + storedIP.toString()
         + "\",\"gateway\":\"" + storedGW.toString()
         + "\",\"subnet\":\"" + storedSN.toString() + "\"}";
}
