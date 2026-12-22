#include "config_manager.h"
#include "diag.h"

static Preferences prefs;
static IPAddress storedIP(192, 168, 1, 200);
static IPAddress storedGW(192, 168, 1, 1);
static IPAddress storedSN(255, 255, 255, 0);

static const char* const NAME_KEYS[4] = {"name1", "name2", "name3", "name4"};
static const size_t NAME_MAX_BYTES = 60; // 20 ký tự tiếng Việt
static String barrierNames[4];

// IPAddress::fromString() nhận cả IPv6, W5500 thì chỉ có IPv4
static bool parseIPv4(const String& s, IPAddress& ip) {
    return s.indexOf(':') == -1 && ip.fromString(s);
}

static uint32_t toNumber(const IPAddress& ip) {
    return ((uint32_t)ip[0] << 24) | ((uint32_t)ip[1] << 16) | ((uint32_t)ip[2] << 8) | ip[3];
}

// Loại 0.x, loopback, multicast và broadcast: đặt vào là không truy cập được mạch nữa
static bool isUnicast(const IPAddress& ip) {
    return ip[0] != 0 && ip[0] != 127 && ip[0] < 224;
}

// Mask liền bit, còn ít nhất 2 địa chỉ dùng được; IP và gateway cùng dải, không phải địa chỉ mạng/broadcast
static bool isValidNetwork(const IPAddress& ip, const IPAddress& gw, const IPAddress& sn) {
    uint32_t mask = toNumber(sn), host = ~mask;
    if (mask == 0 || host < 3 || (host & (host + 1)) != 0) return false;
    for (uint32_t a : {toNumber(ip), toNumber(gw)}) {
        if ((a & host) == 0 || (a & host) == host) return false;
    }
    return isUnicast(ip) && isUnicast(gw) && ((toNumber(ip) ^ toNumber(gw)) & mask) == 0;
}

void Config_Init() {
    prefs.begin("netcfg", false); // read-write

    String ip = prefs.getString("ip", "192.168.1.200");
    String gw = prefs.getString("gw", "192.168.1.1");
    String sn = prefs.getString("sn", "255.255.255.0");
    prefs.end();

    // Chỉ kiểm tra mức tối thiểu: cấu hình lạ nhưng đang chạy được ngoài hiện trường phải được giữ nguyên
    if (!parseIPv4(ip, storedIP) || !isUnicast(storedIP)) storedIP = IPAddress(192, 168, 1, 200);
    if (!parseIPv4(gw, storedGW)) storedGW = IPAddress(192, 168, 1,   1);
    if (!parseIPv4(sn, storedSN)) storedSN = IPAddress(255, 255, 255, 0);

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
    if (!parseIPv4(ip, testIP) || !parseIPv4(gateway, testGW) || !parseIPv4(subnet, testSN)
        || !isValidNetwork(testIP, testGW, testSN)) {
        Diag_Log("[CONFIG] Tu choi: IP=%s GW=%s SN=%s", ip.c_str(), gateway.c_str(), subnet.c_str());
        return false;
    }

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
