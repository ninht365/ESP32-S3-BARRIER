#include "web_server.h"
#include "relay_control.h"
#include "config_manager.h"
#include "config.h"
#include "tcp_push.h"
#include "ethernet_driver.h"
#include "diag.h"
#include <Update.h>
#include <esp_app_format.h>
#include <esp_app_desc.h>
#include <esp_task_wdt.h>
#include <utility/w5100.h>

static const uint32_t HTTP_HEADER_TIMEOUT_MS = 800;
static const uint32_t OTA_IDLE_TIMEOUT_MS    = 5000;
static const size_t   HTTP_MAX_LINE          = 256;
static const uint32_t PAGE_STALL_MS          = 5000; // Trình duyệt không nhận thêm dữ liệu quá lâu → đóng

// Web UI đã nén gzip, nhúng bằng board_build.embed_files trong platformio.ini
extern const uint8_t INDEX_GZ_START[] asm("_binary_include_web_index_html_gz_start");
extern const uint8_t INDEX_GZ_END[]   asm("_binary_include_web_index_html_gz_end");

// Trang ~260KB được gửi từng khối xen kẽ trong loop() để không chặn lệnh /api/barrier
struct PageJob {
    EthernetClient client;
    const uint8_t* data = nullptr;
    size_t left    = 0;
    bool   sending = false;      // W5500 đang gửi, chưa có SEND_OK
    unsigned long lastProgress = 0;
};

static FixedEthernetServer server(HTTP_PORT);
static PageJob pageJobs[2]; // Tối đa 2 trình duyệt tải trang cùng lúc, chừa socket cho TCP Push và API

void WebServer_Init() {
    for (PageJob& j : pageJobs) j = PageJob();
    server.begin();
    Diag_Log("[WEB] HTTP Server Port %d san sang.", HTTP_PORT);
}

static void sendResponse(EthernetClient& client, const char* status, const char* type, const char* body, size_t len) {
    String head = String("HTTP/1.1 ") + status
                + "\r\nContent-Type: " + type
                + "\r\nAccess-Control-Allow-Origin: *\r\nConnection: close\r\nContent-Length: " + String(len)
                + "\r\n\r\n";
    if (!Eth_Write(client, head.c_str(), head.length()) || !Eth_Write(client, body, len)) {
        Diag_Log("[WEB] Client ngat giua chung khi dang gui phan hoi");
    }
}

// Helper: gửi JSON response
static void sendJSON(EthernetClient& client, const String& json, int code = 200) {
    const char* status = (code == 200) ? "200 OK"
                       : (code == 400) ? "400 Bad Request"
                       : (code == 404) ? "404 Not Found"
                       : (code == 503) ? "503 Service Unavailable"
                       :                 "500 Internal Server Error";
    sendResponse(client, status, "application/json", json.c_str(), json.length());
}

static const char RELAY_ERROR[] = "Khong dieu khien duoc relay (loi I2C)";

// Đóng kết nối, chờ 700ms (đủ cho xung mặc định 400ms) rồi tắt relay và khởi động lại
static void restartDevice(EthernetClient& client, const char* reason) {
    Diag_Log("[SYSTEM] Khoi dong lai: %s", reason);
    client.stop();
    unsigned long start = millis();
    while (millis() - start < 700) { Relay_Loop(); delay(1); }
    Relay_WriteRaw(0x00); // TCA9554 không reset cùng ESP32
    ESP.restart();
}

// Chặn nạp nhầm file: phải là app ESP32-S3 (không phải bootloader.bin hay file gộp nạp từ 0x0)
static bool isValidAppImage(const uint8_t* data, size_t len) {
    const size_t descOffset = sizeof(esp_image_header_t) + sizeof(esp_image_segment_header_t);
    if (len < descOffset + sizeof(uint32_t)) return false;
    esp_image_header_t header;
    uint32_t descMagic;
    memcpy(&header, data, sizeof(header));
    memcpy(&descMagic, data + descOffset, sizeof(descMagic));
    return header.magic == ESP_IMAGE_HEADER_MAGIC
        && header.chip_id == ESP_CHIP_ID_ESP32S3
        && descMagic == ESP_APP_DESC_MAGIC_WORD;
}

// Nhận raw binary và ghi vào phân vùng OTA còn trống. Phân vùng đang chạy và NVS không bị đụng tới.
static void handleOta(EthernetClient& client, long contentLength) {
    static uint8_t buf[1024];

    if (contentLength <= 0) {
        sendJSON(client, "{\"status\":\"error\",\"error\":\"Thieu Content-Length\"}", 400);
        return;
    }
    if (!Update.begin(contentLength)) {
        Diag_Log("[OTA] Tu choi file %ld bytes: %s", contentLength, Update.errorString());
        sendJSON(client, String("{\"status\":\"error\",\"error\":\"") + Update.errorString() + "\"}", 400);
        return;
    }
    Diag_Log("[OTA] Bat dau nhan %ld bytes", contentLength);

    const char* error = nullptr;
    int  code = 500;
    long received = 0;
    size_t filled = 0;
    unsigned long lastData = millis();

    while (received < contentLength && !error) {
        Relay_Loop();
        esp_task_wdt_reset();

        size_t chunk = min((size_t)(contentLength - received), sizeof(buf)); // Kích thước khối đang gom
        int n = client.available() ? client.read(buf + filled, chunk - filled) : 0;
        if (n <= 0) {
            if (!client.connected())                                error = "Mat ket noi khi dang tai len";
            else if (millis() - lastData >= OTA_IDLE_TIMEOUT_MS)    error = "Qua thoi gian cho du lieu";
            continue;
        }
        lastData = millis();
        filled += n;
        if (filled < chunk) continue;

        if (received == 0 && !isValidAppImage(buf, filled)) {
            error = "Khong phai firmware.bin cua ESP32-S3";
            code  = 400;
        } else if (Update.write(buf, filled) != filled) {
            error = Update.errorString();
        }
        received += filled;
        filled = 0;
    }

    // Update.end() kiểm tra checksum/SHA256 của image trước khi đổi phân vùng khởi động
    if (!error && !Update.end()) error = Update.errorString();

    if (error) {
        Update.abort();
        Diag_Log("[OTA] THAT BAI sau %ld bytes: %s", received, error);
        sendJSON(client, String("{\"status\":\"error\",\"error\":\"") + error + "\"}", code);
        return;
    }
    sendJSON(client, "{\"status\":\"ok\",\"message\":\"Cap nhat thanh cong, dang khoi dong lai...\"}");
    restartDevice(client, "OTA thanh cong");
}

// Helper: đọc tham số URL, VD: getParam("ip=192.168.1.1", "ip") → "192.168.1.1"
static String getParam(const String& req, const String& key) {
    String search = key + "=";
    int idx = req.indexOf(search);
    if (idx == -1) return "";
    idx += search.length();
    int end = req.indexOf("&", idx);
    if (end == -1) end = req.indexOf(" ", idx);
    if (end == -1) end = req.length();
    String val = req.substring(idx, end);
    // URL decode: + → space, %XX → char
    val.replace("+", " ");
    // Xử lý %XX cơ bản
    String decoded = "";
    for (int i = 0; i < (int)val.length(); i++) {
        if (val[i] == '%' && i + 2 < (int)val.length()) {
            char hex[3] = {val[i+1], val[i+2], 0};
            decoded += (char)strtol(hex, nullptr, 16);
            i += 2;
        } else {
            decoded += val[i];
        }
    }
    return decoded;
}

static void pumpPages() {
    for (PageJob& j : pageJobs) {
        if (!j.client) continue;
        if (j.sending && Eth_SendDone(j.client)) {
            j.sending = false;
            j.lastProgress = millis();
        }
        if (!j.sending && j.left > 0) {
            size_t n = Eth_SendStart(j.client, j.data, j.left);
            j.data += n;
            j.left -= n;
            j.sending = n > 0;
        }

        uint8_t st = j.client.status();
        bool done = !j.sending && j.left == 0;
        bool lost = (st != SnSR::ESTABLISHED && st != SnSR::CLOSE_WAIT) || millis() - j.lastProgress >= PAGE_STALL_MS;
        if (!done && !lost) continue;
        if (!done) Diag_Log("[WEB] Trang web gui do dang, con %u bytes", (unsigned)j.left);
        j.client.stop();
        j = PageJob();
    }
}

// Trả true nếu đã nhận giữ client để gửi tiếp trong pumpPages()
static bool sendPage(EthernetClient& client, const String& ifNoneMatch) {
    const size_t len = INDEX_GZ_END - INDEX_GZ_START;
    uint32_t crc;
    memcpy(&crc, INDEX_GZ_START + len - 8, sizeof(crc)); // CRC32 ở cuối file gzip → đổi UI là đổi ETag
    String etag = "\"" + String(crc, HEX) + "\"";
    String cache = "\r\nETag: " + etag + "\r\nCache-Control: no-cache\r\nConnection: close\r\n";

    if (ifNoneMatch.indexOf(etag) != -1) {
        String head = "HTTP/1.1 304 Not Modified" + cache + "\r\n";
        Eth_Write(client, head.c_str(), head.length());
        return false;
    }
    for (PageJob& j : pageJobs) {
        if (j.client) continue;
        String head = "HTTP/1.1 200 OK" + cache
                    + "Content-Type: text/html; charset=utf-8\r\nContent-Encoding: gzip\r\nContent-Length: " + String(len) + "\r\n\r\n";
        if (!Eth_Write(client, head.c_str(), head.length())) return false;
        j.client = client;
        j.data   = INDEX_GZ_START;
        j.left   = len;
        j.lastProgress = millis();
        return true;
    }
    static const char BUSY[] = "Thiết bị đang bận, hãy tải lại trang sau vài giây.";
    sendResponse(client, "503 Service Unavailable", "text/plain; charset=utf-8", BUSY, sizeof(BUSY) - 1);
    return false;
}

static void handleRequest(EthernetClient& client, const String& reqLine, long contentLength) {
    // ==================================================
    // ROUTE: GET /api/barrier?id=1..4&action=open|close
    // ==================================================
    if (reqLine.indexOf("/api/barrier") != -1) {
        if (Ethernet.linkStatus() != LinkON) {
            sendJSON(client, "{\"result\":\"error\",\"error\":\"eth_link_off\",\"message\":\"Day mang bi ngat\"}", 503);
        } else {
            String action = getParam(reqLine, "action");
            int duration = 400;
            String durStr = getParam(reqLine, "duration");
            if (durStr.length() > 0) duration = durStr.toInt();
            if (duration < 100 || duration > 5000) duration = 400;

            String idStr = getParam(reqLine, "id");
            int barrier_id = (idStr.length() > 0) ? idStr.toInt() : 1;

            BarrierAction act = (BarrierAction)0;
            if      (action == "open")  act = ACTION_OPEN;
            else if (action == "close") act = ACTION_CLOSE;

            if (act == 0) {
                sendJSON(client, "{\"result\":\"error\",\"error\":\"action phai la open hoac close\"}", 400);
            } else if (barrier_id < 1 || barrier_id > 4) {
                sendJSON(client, "{\"result\":\"error\",\"error\":\"id phai tu 1 den 4\"}", 400);
            } else {
                BarrierResult res = Relay_BarrierCmd(barrier_id, act, (uint16_t)duration);
                bool relayFailed = (res == BARRIER_CMD_ERR_RELAY);
                String resStr = relayFailed                     ? "error"
                              : (res == BARRIER_CMD_OK)        ? "ok"
                              : (res == BARRIER_CMD_PREEMPTED) ? "preempted"
                              : (res == BARRIER_CMD_IGNORED)   ? "ignored"
                              :                                  "busy";
                String jsonResp = "{\"result\":\"" + resStr
                                + "\",\"barrier\":" + String(barrier_id)
                                + ",\"action\":\"" + action
                                + "\",\"duration_ms\":" + String(duration)
                                + ",\"current_state\":\"" + String(Relay_BarrierStateName(Relay_GetBarrierState(barrier_id))) + "\""
                                + (relayFailed ? String(",\"error\":\"") + RELAY_ERROR + "\"}" : String("}"));
                sendJSON(client, jsonResp, relayFailed ? 503 : 200);
            }
        }

    // ==================================================
    // ROUTE: GET /api/status
    // ==================================================
    } else if (reqLine.indexOf("/api/status") != -1) {
        uint8_t st = Relay_GetState();
        bool ethLink = (Ethernet.linkStatus() == LinkON);
        unsigned long uptimeSec = millis() / 1000;
        String chJson = "{";
        for (int i = 1; i <= 8; i++) {
            if (i > 1) chJson += ",";
            chJson += "\"CH" + String(i) + "\":" + (((st >> (i-1)) & 1) ? "true" : "false");
        }
        chJson += "}";
        String jsonResp = "{\"status\":\"online\""
            + String(",\"ip\":\"") + Ethernet.localIP().toString() + "\""
            + ",\"gateway\":\"" + Config_GetGateway().toString() + "\""
            + ",\"subnet\":\""  + Config_GetSubnet().toString() + "\""
            + ",\"uptime_s\":"  + String(uptimeSec)
            + ",\"eth_link\":"  + (ethLink ? "true" : "false")
            + ",\"tcp_clients\":" + String(TcpPush_ClientCount())
            + ",\"relays_byte\":"+ String(st)
            + ",\"relays\":"    + chJson
            + ",\"di1\":"       + String(Relay_GetDI(1) ? 1 : 0)
            + ",\"di2\":"       + String(Relay_GetDI(2) ? 1 : 0)
            + ",\"di3\":"       + String(Relay_GetDI(3) ? 1 : 0)
            + ",\"di4\":"       + String(Relay_GetDI(4) ? 1 : 0)
            + ",\"di5\":"       + String(Relay_GetDI(5) ? 1 : 0)
            + ",\"di6\":"       + String(Relay_GetDI(6) ? 1 : 0)
            + ",\"di7\":"       + String(Relay_GetDI(7) ? 1 : 0)
            + ",\"di8\":"       + String(Relay_GetDI(8) ? 1 : 0)
            + ",\"barrier_1_state\":\"" + String(Relay_BarrierStateName(Relay_GetBarrierState(1))) + "\""
            + ",\"barrier_2_state\":\"" + String(Relay_BarrierStateName(Relay_GetBarrierState(2))) + "\""
            + ",\"barrier_3_state\":\"" + String(Relay_BarrierStateName(Relay_GetBarrierState(3))) + "\""
            + ",\"barrier_4_state\":\"" + String(Relay_BarrierStateName(Relay_GetBarrierState(4))) + "\""
            + ",\"barrier_1_name\":\"" + Config_GetBarrierName(1) + "\""
            + ",\"barrier_2_name\":\"" + Config_GetBarrierName(2) + "\""
            + ",\"barrier_3_name\":\"" + Config_GetBarrierName(3) + "\""
            + ",\"barrier_4_name\":\"" + Config_GetBarrierName(4) + "\""
            + ",\"reset_reason\":\"" + Diag_ResetReason() + "\""
            + "}";
        sendJSON(client, jsonResp);

    // ==================================================
    // ROUTE: GET /api/config/get
    // ==================================================
    } else if (reqLine.indexOf("/api/config/get") != -1) {
        sendJSON(client, Config_GetJson());

    // ==================================================
    // ROUTE: GET /api/config/setip?ip=...&gw=...&sn=...
    // ==================================================
    } else if (reqLine.indexOf("/api/config/setip") != -1) {
        String ip = getParam(reqLine, "ip");
        String gw = getParam(reqLine, "gw");
        String sn = getParam(reqLine, "sn");
        if (sn.length() == 0) sn = "255.255.255.0"; // mặc định

        if (ip.length() == 0 || gw.length() == 0) {
            sendJSON(client, "{\"status\":\"error\",\"error\":\"Thieu tham so ip hoac gw\"}", 400);
        } else if (!Config_SaveNetwork(ip, gw, sn)) {
            sendJSON(client, "{\"status\":\"error\",\"error\":\"IP, gateway hoac subnet khong hop le, hoac gateway khac dai mang\"}", 400);
        } else {
            sendJSON(client, "{\"status\":\"ok\",\"new_ip\":\"" + ip + "\",\"message\":\"Dang khoi dong lai...\"}");
            restartDevice(client, "ap dung IP moi");
        }

    // ==================================================
    // ROUTE: GET /api/config/setname?id=1..4&name=...  (name rỗng = về tên mặc định)
    // ==================================================
    } else if (reqLine.indexOf("/api/config/setname") != -1) {
        // So sánh kiểu int trước khi ép về uint8_t: id=257 không được thành id=1
        int id = getParam(reqLine, "id").toInt();
        if (id >= 1 && id <= 4 && Config_SetBarrierName(id, getParam(reqLine, "name"))) {
            sendJSON(client, "{\"status\":\"ok\"}");
        } else {
            sendJSON(client, "{\"status\":\"error\",\"error\":\"Ten hoac id khong hop le\"}", 400);
        }

    // ==================================================
    // ROUTE: GET /api/relay  (raw channel access, tương thích ngược)
    // ==================================================
    } else if (reqLine.indexOf("/api/relay") != -1) {
        int duration = 400;
        String durStr = getParam(reqLine, "duration");
        if (durStr.length() > 0) duration = durStr.toInt();
        if (duration < 1 || duration > 65535) duration = 400;

        bool isOn  = (reqLine.indexOf("action=on")  != -1);
        bool isOff = (reqLine.indexOf("action=off") != -1);
        bool isAll = (reqLine.indexOf("ch=all")     != -1);

        String jsonResp;
        bool ok = true;
        if (isAll) {
            if (isOn) {
                sendJSON(client, "{\"status\":\"error\",\"error\":\"Khong duoc bat relay MO va DONG cung luc\"}", 400);
                return;
            }
            for (int i = 1; i <= 8; i++) ok = Relay_Off(i); // Mỗi lần ghi đủ cả 8 kênh nên chỉ cần lần cuối thành công
            jsonResp = "{\"status\":\"ok\",\"all_action\":\"off\"}";
        } else {
            String chStr = getParam(reqLine, "ch");
            int ch = chStr.toInt();
            if (ch < 1 || ch > 8) {
                sendJSON(client, "{\"status\":\"error\",\"error\":\"ch phai tu 1 den 8 hoac all\"}", 400);
                return;
            }
            if (isOn)       ok = Relay_On(ch);
            else if (isOff) ok = Relay_Off(ch);
            else            ok = Relay_Pulse(ch, (uint16_t)duration);
            const char* cmd = isOn ? "on" : (isOff ? "off" : "pulse");
            jsonResp = "{\"status\":\"success\",\"channel\":" + String(ch)
                     + ",\"duration_ms\":" + String(duration)
                     + ",\"command\":\"" + cmd + "\"}";
        }
        if (ok) sendJSON(client, jsonResp);
        else    sendJSON(client, String("{\"status\":\"error\",\"error\":\"") + RELAY_ERROR + "\"}", 503);

    // ==================================================
    // ROUTE: GET /api/i2cscan
    // ==================================================
    } else if (reqLine.indexOf("/api/i2cscan") != -1) {
        sendJSON(client, Relay_I2CScan());

    // ==================================================
    // ROUTE: GET /api/rawwrite?val=N
    // ==================================================
    } else if (reqLine.indexOf("/api/rawwrite") != -1) {
        String valStr = getParam(reqLine, "val");
        int rawVal = valStr.toInt(); // Chữ cũng ra 0 (tắt hết) nên không cần kiểm tra riêng
        if (valStr.length() == 0 || rawVal < 0 || rawVal > 255) {
            sendJSON(client, "{\"status\":\"error\",\"error\":\"val phai tu 0 den 255\"}", 400);
        } else if (rawVal & (rawVal >> 1) & 0x55) { // Bit 0/1, 2/3, 4/5, 6/7 là cặp MỞ/ĐÓNG
            sendJSON(client, "{\"status\":\"error\",\"error\":\"Khong duoc bat relay MO va DONG cung luc\"}", 400);
        } else if (!Relay_WriteRaw(rawVal)) {
            sendJSON(client, String("{\"status\":\"error\",\"error\":\"") + RELAY_ERROR + "\"}", 503);
        } else {
            sendJSON(client, "{\"status\":\"ok\",\"raw_byte\":" + String(rawVal) + "}");
        }

    // ==================================================
    // ROUTE: POST /api/ota  (body = raw firmware.bin)
    // ==================================================
    } else if (reqLine.indexOf("/api/ota") != -1) {
        if (reqLine.startsWith("POST ")) handleOta(client, contentLength);
        else sendJSON(client, "{\"status\":\"error\",\"error\":\"Phai dung POST\"}", 400);

    // ==================================================
    // ROUTE: GET|POST /api/reboot
    // ==================================================
    } else if (reqLine.indexOf("/api/reboot") != -1) {
        sendJSON(client, "{\"status\":\"ok\",\"message\":\"Dang khoi dong lai...\"}");
        restartDevice(client, "lenh /api/reboot");

    // ==================================================
    // ROUTE: GET /api/logs
    // ==================================================
    } else if (reqLine.indexOf("/api/logs") != -1) {
        String logs = Diag_GetLogs();
        sendResponse(client, "200 OK", "text/plain; charset=utf-8", logs.c_str(), logs.length());

    } else if (reqLine.indexOf("/favicon.ico") != -1) {
        static const char NO_CONTENT[] = "HTTP/1.1 204 No Content\r\nConnection: close\r\n\r\n";
        Eth_Write(client, NO_CONTENT, sizeof(NO_CONTENT) - 1);

    } else {
        sendJSON(client, "{\"status\":\"error\",\"error\":\"API khong ton tai\"}", 404);
    }
}

void WebServer_Loop() {
    pumpPages();
    EthernetClient client = server.accept();
    if (!client) return;
    client.setConnectionTimeout(200); // Giới hạn thời gian stop() chờ đóng kết nối

    String reqLine, line, ifNoneMatch;
    line.reserve(HTTP_MAX_LINE);
    long contentLength = 0;
    bool tooLong = false;
    unsigned long start = millis();

    while (client.connected() && millis() - start < HTTP_HEADER_TIMEOUT_MS) {
        Relay_Loop(); // Nhả xung đúng hẹn ngay cả khi đang đợi HTTP headers
        pumpPages();
        if (!client.available()) continue;
        char c = client.read();
        if (c == '\r') continue;
        if (c != '\n') {
            if (line.length() < HTTP_MAX_LINE) line += c;
            else if (reqLine.length() == 0) tooLong = true; // Header khác dài quá thì chỉ cắt bớt
            continue;
        }

        if (line.length() > 0) {
            if (reqLine.length() == 0) reqLine = line;
            else if (line.substring(0, 15).equalsIgnoreCase("content-length:")) contentLength = line.substring(15).toInt();
            else if (line.substring(0, 14).equalsIgnoreCase("if-none-match:")) ifNoneMatch = line;
            line = "";
        } else if (reqLine.length() > 0) { // Dòng trống = hết header
            // Không ghi log các request polling liên tục
            if (reqLine.indexOf("/api/status") == -1 && reqLine.indexOf("/api/logs") == -1
                && reqLine.indexOf("/favicon.ico") == -1) {
                Diag_Log("[HTTP] %s", reqLine.c_str());
            }
            if (tooLong) sendJSON(client, "{\"status\":\"error\",\"error\":\"Request qua dai\"}", 400);
            else if (reqLine.indexOf("/api/") != -1 || reqLine.indexOf("/favicon.ico") != -1) handleRequest(client, reqLine, contentLength);
            // Mọi đường dẫn khác là trang của Web UI (/hardware, /update...)
            else if (sendPage(client, ifNoneMatch)) return;
            break;
        }
    }
    client.stop();
}
