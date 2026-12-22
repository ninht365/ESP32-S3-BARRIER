// Test cấu hình mạng và tên barrier trên máy tính, không cần mạch. Chạy từ thư mục gốc:
//   g++ -std=c++17 -Itest/host/stubs -Iinclude test/host/test_config.cpp src/config_manager.cpp -o .pio/test_config && .pio/test_config
#include "config_manager.h"

#define CHECK(cond) do { if (!(cond)) { printf("FAIL dong %d: %s\n", __LINE__, #cond); failures++; } } while (0)
static int failures = 0;
void Diag_Log(const char*, ...) {}

int main() {
    // Cấu hình đang có ngoài hiện trường phải được giữ nguyên khi lên firmware mới, kể cả gateway khác dải
    NVS["netcfg/ip"] = "10.158.22.8"; NVS["netcfg/gw"] = "192.168.1.1"; NVS["netcfg/sn"] = "255.255.255.0";
    Config_Init();
    CHECK(Config_GetIP().toString() == "10.158.22.8" && Config_GetGateway().toString() == "192.168.1.1");

    // Lưu được
    CHECK(Config_SaveNetwork("192.168.1.150", "192.168.1.1", "255.255.255.0"));
    CHECK(Config_SaveNetwork("10.0.5.255", "10.0.0.1", "255.255.0.0")); // .255 hợp lệ trong dải /16
    CHECK(Config_SaveNetwork("172.16.0.2", "172.16.0.1", "255.255.255.252"));
    CHECK(NVS["netcfg/ip"] == "172.16.0.2");

    // Từ chối và không đụng tới cấu hình đang lưu
    const char* bad[][3] = {
        {"0.0.0.0", "192.168.1.1", "255.255.255.0"},       {"fe80::1", "192.168.1.1", "255.255.255.0"},
        {"192.168.1.5", "::", "255.255.255.0"},            {"192.168.1.5", "192.168.1.1", "ffff::"},
        {"255.255.255.255", "192.168.1.1", "255.255.255.0"}, {"127.0.0.1", "127.0.0.2", "255.0.0.0"},
        {"224.0.0.5", "224.0.0.1", "255.255.255.0"},       {"192.168.1.0", "192.168.1.1", "255.255.255.0"},
        {"192.168.1.255", "192.168.1.1", "255.255.255.0"}, {"192.168.1.5", "192.168.2.1", "255.255.255.0"},
        {"192.168.1.5", "0.0.0.0", "255.255.255.0"},       {"192.168.1.5", "192.168.1.1", "0.0.0.0"},
        {"192.168.1.5", "192.168.1.1", "255.0.255.0"},     {"192.168.1.5", "192.168.1.1", "255.255.255.255"},
        {"192.168.1", "192.168.1.1", "255.255.255.0"},     {"abc", "192.168.1.1", "255.255.255.0"},
    };
    for (auto& c : bad) {
        if (Config_SaveNetwork(c[0], c[1], c[2])) { printf("FAIL: nhan nham %s / %s / %s\n", c[0], c[1], c[2]); failures++; }
    }
    CHECK(NVS["netcfg/ip"] == "172.16.0.2" && Config_GetIP().toString() == "172.16.0.2");

    // Mạch lỡ lưu IP hỏng từ bản cũ: khởi động lại thì về IP mặc định thay vì mất kết nối
    for (const char* ip : {"0.0.0.0", "fe80::1", "255.255.255.255"}) {
        NVS["netcfg/ip"] = ip;
        Config_Init();
        CHECK(Config_GetIP().toString() == "192.168.1.200");
    }

    CHECK(Config_SetBarrierName(4, "Ô tô 2") && Config_GetBarrierName(4) == "Ô tô 2");
    CHECK(!Config_SetBarrierName(4, "a\"b") && !Config_SetBarrierName(5, "a"));

    printf(failures ? "%d LOI\n" : "PASS\n", failures);
    return failures != 0;
}
