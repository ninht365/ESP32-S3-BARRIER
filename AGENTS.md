# AGENTS.md — ESP32-S3-BARRIER

Hướng dẫn kỹ thuật cho coding agent (Claude Code, v.v.) khi tiếp quản và bảo trì firmware điều khiển barrier trung tâm **ESP32-S3-BARRIER**.

---

## 1. Tổng quan dự án & Phần cứng

- **Nền tảng:** PlatformIO + Arduino Framework (`espressif32`), board `esp32-s3-devkitc-1`, bộ nhớ `qio_opi` (8MB OPI PSRAM), cấu hình trong [platformio.ini](platformio.ini).
- **Bo mạch thực tế:** Waveshare **ESP32-S3-POE-ETH-8DI-8RO** (Ethernet W5500 + mở rộng I2C TCA9554 8-Relay + 8 ngõ vào quang cách ly DI1–DI8).
- **Thiết bị điều khiển:** Tối đa **4 Barrier** (mạch barrier CAME ZL38), hoạt động trong **mạng LAN nội bộ (không có Internet)**.
- **Sơ đồ chân cố định ([include/config.h](include/config.h)):**
  - **W5500 SPI:** `SCK=15`, `MISO=14`, `MOSI=13`, `CS=16`, `RST=39`
  - **TCA9554PWR I2C:** địa chỉ `0x20`, `SDA=42`, `SCL=41`
  - **DI1–DI8 (Optocoupler 2 chiều, `INPUT_PULLUP`, Active-LOW):** `GPIO 4, 5, 6, 7, 8, 9, 10, 11`
  - **Ánh xạ 4 Barrier:**
    | Barrier | Relay MỞ | Relay ĐÓNG | DI Chạy/Đóng (ZL38 chân `E`) | DI Mở hoàn toàn (ZL38 chân `5`) |
    |---|---|---|---|---|
    | B1 (Ô tô 1) | CH1 | CH2 | DI1 (GPIO 4) | DI2 (GPIO 5) |
    | B2 (Xe máy 1) | CH3 | CH4 | DI3 (GPIO 6) | DI4 (GPIO 7) |
    | B3 (Xe máy 2) | CH5 | CH6 | DI5 (GPIO 8) | DI6 (GPIO 9) |
    | B4 (Dự phòng) | CH7 | CH8 | DI7 (GPIO 10) | DI8 (GPIO 11) |

---

## 2. Cấu trúc source code

- `src/main.cpp` — `setup()` (NVS → Relay → Ethernet → TCP Push → Web Server) và `loop()` non-blocking + heartbeat Serial.
- `include/config.h` — định nghĩa chân phần cứng và kênh relay mặc định.
- `src/config_manager.cpp` / `include/config_manager.h` — đọc/ghi cấu hình mạng tĩnh vào NVS namespace `"netcfg"` (`ip`, `gw`, `sn`) và tên barrier vào namespace `"barrier"` (`name1`–`name4`).
- `src/ethernet_driver.cpp` / `include/ethernet_driver.h` — reset và khởi tạo W5500 (thư viện `jandrassy/Ethernet`).
- `src/relay_control.cpp` / `include/relay_control.h` — điều khiển TCA9554, tạo xung non-blocking, đọc DI và State Machine 4 barrier.
- `src/tcp_push.cpp` / `include/tcp_push.h` — TCP Push Server cổng `8080` (tối đa 4 client, JSON mỗi dòng kết thúc `\r\n`).
- `src/web_server.cpp` / `include/web_server.h` — HTTP Server cổng `80` (Web UI + REST API).
- `web/` — mã nguồn Web UI 4 tab (React + TypeScript + Tailwind), tuân thủ [DESIGN.md](DESIGN.md), **trừ Liquid Glass: đã bỏ theo yêu cầu**, header/dock/sidebar/modal dùng nền đặc và viền mảnh. Cũng theo yêu cầu: sidebar **không** tự mở khi rê chuột (chỉ mở/thu bằng nút ☰), barrier `CLOSED` màu **đỏ**, màu ngữ nghĩa ở Dark Mode dịu hơn DESIGN.md.
- `include/web_index.html.gz` — bản build của `web/`, nhúng vào firmware bằng `board_build.embed_files`. **Không sửa tay**; phải commit cùng mã nguồn để `pio run` không cần Node.
- `docs/` — tài liệu hướng dẫn tích hợp và sơ đồ đấu nối CAME ZL38.

### Lệnh build / kiểm tra
```bash
pio run
```

### Test logic trên máy tính (không cần mạch, cần g++)
Lệnh nằm ở đầu mỗi file: `test/host/test_relay.cpp` (trạng thái barrier, relay, I2C lỗi) và `test/host/test_config.cpp` (cấu hình mạng, tên barrier).

### Web UI (chạy trong thư mục `web/`, cần Node 22 trở lên)
```bash
npm install
npm run dev                                  # API giả lập (web/mock.ts), không cần mạch
DEVICE=http://192.168.1.200 npm run dev      # Dùng API của mạch thật
npm test
npm run build                                # Kiểm tra kiểu và ghi include/web_index.html.gz
```

- Trang phải là **1 file duy nhất**, không tải tài nguyên ngoài: W5500 chỉ giữ 1 kết nối HTTP chờ và mạng không có Internet.
- `web_server.cpp` gửi trang từng khối trong `pumpPages()` để không chặn `/api/barrier`. Không đổi lại thành gửi một lần.

---

## 3. Các quyết định thiết kế BẮT BUỘC GIỮ NGUYÊN (Không được phá vỡ)

1. **Khóa 2 nút trên Web UI là CÓ CHỦ ĐÍCH:**
   - Trong lúc barrier đang ở trạng thái `OPENING` hoặc `CLOSING`, Web UI **cố tình khóa (`disabled`) cả 2 nút MỞ và ĐÓNG** để chống người vận hành dội phím / spam nút. Thanh gạt (tuỳ chọn trong tab Cài đặt) cũng phải khóa như vậy. Không thay đổi hành vi này trừ khi có yêu cầu rõ.
2. **API cho phép ghi đè đảo chiều:**
   - `GET /api/barrier?id=1..4&action=open|close` **vẫn phải cho phép đảo chiều ngay lập tức** (ví dụ đang `OPENING` vẫn gọi được `close`, đang `CLOSING` vẫn gọi được `open`), chỉ bỏ qua (`ignored`) khi trùng chiều đang chạy hoặc đã hoàn thành (`OPEN` gọi `open`, `CLOSED` gọi `close`). **Ngoại lệ (theo yêu cầu):** `OPEN` chỉ là suy đoán (`diActive == false`) thì `open` vẫn phải kích relay lại, vì vòng từ có thể đã hạ cần lúc xe sau bám sát.
   - Relay không bật được (lỗi I2C) thì trả `503` + `"result":"error"` và **giữ nguyên trạng thái barrier**, không được báo `OPENING`/`OPEN`.
3. **Tương thích ngược API, TCP Push & NVS:**
   - Giữ nguyên namespace NVS `"netcfg"` và các key `"ip"`, `"gw"`, `"sn"` để khi cập nhật firmware không bao giờ làm mất IP tĩnh của mạch. Quy tắc IP/gateway/subnet chỉ kiểm chặt khi **lưu mới** (`Config_SaveNetwork()`, giống `web/src/lib/ip.ts`); lúc khởi động chỉ loại IP không thể dùng.
   - Giữ nguyên tất cả endpoint hiện có: `/api/barrier`, `/api/status`, `/api/relay`, `/api/config/get`, `/api/config/setip`, `/api/i2cscan`, `/api/rawwrite` và format các trường JSON hiện tại (chỉ thêm trường mới, không đổi tên/xóa trường cũ).
   - Giữ nguyên định dạng sự kiện NDJSON trên TCP Push port `8080`: `connected`, `barrier_cmd`, `barrier_state`, `relay_off`.
4. **Quy ước 4 trạng thái DI khi có tải thật (CAME ZL38):**
   - Không có trạng thái `STOPPED` (đã bỏ từ commit `4ad9c89`). Các trạng thái hợp lệ: `IDLE`, `OPENING`, `OPEN`, `CLOSING`, `CLOSED`.
   - `DI_Open = 1` → `OPEN`.
   - `DI_Open = 0` và `DI_MovingClosed` đảo mức `0/1` trong vòng `< 2s` → `OPENING` hoặc `CLOSING` (phân biệt hướng bằng `direction`: theo lệnh vừa gửi, hoặc ngược với vị trí đầu vừa được DI xác nhận, vì vòng từ/remote chạy cần mà không qua mạch). Rời `OPEN` (`DI_Open` 1 → 0) là `CLOSING` ngay.
   - Cả 2 DI = `0` liên tục `>= 5s` (`LOST_DI_TIMEOUT_MS`) khi đang `OPENING`/`CLOSING`/`OPEN` → `IDLE` (tuột dây DI hoặc cần dừng giữa chừng). `CLOSED` giữ nguyên.
   - `DI_Open = 0` và `DI_MovingClosed = 1` giữ ổn định `>= 2s` → `CLOSED`.

---

## 4. Các lỗi đã xác định trên `main` (phạm vi cần xử lý trong `hotfix/v2`)

### A. Nhóm lỗi trạng thái Barrier & DI (`src/relay_control.cpp`, `web/`)
1. **Kẹt vĩnh viễn ở `OPENING` / `CLOSING` khi test không tải hoặc mất tín hiệu DI:**
   - Thực tế test không tải (chưa đấu DI): `DI1..DI8` luôn `= 0`, nhánh `else if (!movingClosed && timeSinceToggle >= 2000)` giữ nguyên `OPENING`/`CLOSING` mãi mãi → Web UI khóa cứng cả 2 nút cho tới khi reboot.
   - `BarrierContext` đã có sẵn cờ `diActive` (reset `false` khi nhận lệnh, set `true` khi thấy DI kích) nhưng chưa dùng.
   - **Cách sửa:** Nếu sau `NO_DI_TIMEOUT_MS` (mặc định **2000 ms**, theo yêu cầu; barrier đã từng có tín hiệu DI ở lượt trước thì chờ `LOST_DI_TIMEOUT_MS` = 5000 ms) kể từ lúc ra lệnh mà `diActive == false` (không hề có tín hiệu DI nào kích), tự hoàn tất `OPENING → OPEN` hoặc `CLOSING → CLOSED` và broadcast `barrier_state`. `OPEN` suy đoán kiểu này chỉ giữ thêm `NO_DI_OPEN_HOLD_MS` = 3000 ms rồi nhả về `IDLE`: hiện trường **không đấu dây DI**, vòng từ tự hạ cần mà mạch không biết, giữ `OPEN` thì lệnh `open` cho xe sau bị `ignored` (lỗi "mở đúng 1 lần rồi tịt" ngày 21/12/2026). Khi có tải thật (`diActive == true`), bám logic DI ở mục 3.4.
2. **Chưa lọc xung 24V AC 50Hz / nhiễu EMI trên DI:**
   - Chân `10-E` và `10-5` của CAME ZL38 xuất **24V AC 50Hz** khi chạy điện lưới. Optocoupler 2 chiều trên Waveshare sẽ ngắt 1–2 ms tại mỗi điểm qua `0V` (mỗi 10 ms). Đọc `digitalRead()` thô làm `lastDIToggleTime` bị reset liên tục mỗi 10 ms (không bao giờ đạt `>= 2000 ms` để về `CLOSED`) và làm `DI_Open` nháy `OPEN ↔ OPENING` spam TCP Push.
   - **Cách sửa:** Thêm bộ lọc giữ mức / debounce phần mềm (~40–50 ms: chỉ coi là mất tín hiệu `0` khi đọc `HIGH` liên tục quá ~40–50 ms, và yêu cầu ổn định tối thiểu để tránh xung nhiễu EMI đơn lẻ).
3. **Ghi đè trạng thái ngay lập tức khi `OPEN → CLOSE`:**
   - Khi đang `OPEN` (`DI_Open = 1`), gọi `ACTION_CLOSE` đặt `state = CLOSING`, nhưng ~1 ms sau `Relay_Loop()` thấy `DI_Open` vẫn `= 1` (cần chưa kịp rời công tắc hành trình) liền ghi đè lại `OPEN`.
   - **Cách sửa:** Thêm grace-period (~1200 ms) sau `ACTION_CLOSE` bỏ qua `fullyOpen == true` cho tới khi `DI_Open` hạ về `0` hoặc hết thời gian chờ.
4. **Thiếu Interlock relay khi API gọi đảo chiều trong lúc đang xung & lỗi `Relay_On`/`Relay_Off`:**
   - Trong `Relay_BarrierCmd()`, nếu relay chiều ngược lại đang bật/xung phải gọi `Relay_Off()` và xóa `relayPulsing[]` trước khi kích xung chiều mới.
   - Interlock nằm trong `Relay_On()` để `/api/relay` cũng được bảo vệ; `/api/relay?ch=all&action=on` và `/api/rawwrite` bật cả cặp MỞ/ĐÓNG hoặc thiếu `val` phải trả `400`.
   - `Relay_On()` và `Relay_Off()` phải reset `relayPulsing[ch - 1] = false`.
   - Sửa so sánh thời gian xung sang phép trừ chống tràn `millis()` sau 49.7 ngày (`now - start >= duration`).
5. **`Relay_I2CScan()` làm liệt `DI3–DI8`:**
   - `PIN_CANDIDATES` gọi `Wire.begin()` lên `{6,7}`, `{8,9}`, `{10,11}` trùng đúng `DI3–DI8` mà không khôi phục `pinMode(..., INPUT_PULLUP)`. Phải cấu hình lại toàn bộ `DI1–DI8` (hoặc loại các chân DI khỏi danh sách quét).
6. **CSS nút Web UI:** `.barrier-btns` đang để `grid-template-columns: 1fr 1fr 1fr` dù chỉ còn 2 nút → sửa về `1fr 1fr`, cập nhật phụ đề header sang `4 Barriers`.

### B. Nhóm lỗi treo mạng & chạy 24/7 (`src/tcp_push.cpp`, `src/web_server.cpp`, `src/ethernet_driver.cpp`, `src/main.cpp`)
1. **Rò 8 hardware socket của W5500 & deadlock `socketSend()`:**
   - Trong `jandrassy/Ethernet`, `EthernetClient::connected()` vẫn trả `true` ở trạng thái `CLOSE_WAIT` nếu còn byte chưa đọc trong RX buffer. `TcpPush_Loop()` phải luôn đọc xả dữ liệu RX (`while (client.available()) client.read();`) và dọn socket không ở `ESTABLISHED`.
   - Bật W5500 hardware TCP Keepalive (`SnKPALVTR`) cho các socket TCP Push (hoặc gửi heartbeat/timeout dọn client chết) để tránh 4 slot bị chiếm kín bởi kết nối zombie.
   - Trước khi gửi ở `TcpPush_Broadcast()`, kiểm tra `availableForWrite()` và gửi **1 lần duy nhất** (chuỗi đã có `\r\n`, không dùng `println()` gây 2 lần `socketSend()` blocking); nếu client không còn chỗ ghi thì đóng/bỏ qua để không bao giờ block `loop()`.
   - Sửa `WebServer_Loop()`: bỏ trộn `server.accept()` với `server.available()`, giảm timeout đọc header (VD ~500–800 ms, dùng phép trừ `millis()`), giới hạn độ dài `reqLine`, trả `204 No Content` cho `/favicon.ico`, sửa `sendJSON()` hỗ trợ mã `503`, sửa `/api/relay` trả `400` nếu `ch` ngoài `1..8` (không tự chạy `ch=1`), kiểm tra `client.connected()` và return value của `client.write()` trong `sendChunked()`.
   - Khử trùng định nghĩa class `FixedEthernetServer` (đang định nghĩa trùng ở cả `tcp_push.cpp` và `web_server.cpp`) và các `#define` trùng lặp giữa `config.h` với `ethernet_driver.h` / `relay_control.h`.
2. **MAC tĩnh trùng nhau:**
   - `src/ethernet_driver.cpp` hardcode `DE:AD:BE:EF:FE:ED`. Phải sinh MAC duy nhất (locally administered, unicast: `mac[0] = (mac[0] & 0xFE) | 0x02`) từ `ESP.getEfuseMac()` (hoặc `esp_read_mac`).
3. **Chống treo phần cứng do nhiễu EMI (Watchdog + Auto-recovery):**
   - Bật ESP32 Task Watchdog (`esp_task_wdt_init` / `esp_task_wdt_add`, timeout ~10–15s, reset trong `loop()` và trong các vòng đọc/ghi dài như OTA).
   - Định kỳ kiểm tra thanh ghi cấu hình `0x03` của TCA9554 (nếu reset về `0xFF` do brownout/EMI thì cấu hình lại `0x00` và ghi lại `currentRelayState`) **và thanh ghi output `0x01`** (khác `currentRelayState` thì ghi lại: lệnh nhả xung bị mất do nhiễu sẽ để relay kẹt BẬT); kiểm tra mã lỗi `Wire.endTransmission()` và có cơ chế phục hồi I2C nếu treo.
   - Định kỳ kiểm tra sức khỏe W5500 (`Ethernet.hardwareStatus()` / `Ethernet.localIP() == IPAddress(0,0,0,0)`); nếu mất cấu hình thì gọi lại `Ethernet_Init()` + `TcpPush_Init()` + `WebServer_Init()`.
   - Cập nhật log Heartbeat trong `main.cpp` in đủ cả 4 barrier (B1–B4) và xóa biến thừa `lastHeartbeat_export`.

### C. Tiện ích bảo trì từ xa qua LAN nội bộ (không cần Internet)
1. **HTTP Web OTA Update (`POST /api/ota`):**
   - Dùng `<Update.h>` có sẵn trong ESP32 Arduino Core, không cài thêm thư viện ngoài.
   - Tab 3 (`Cập nhật`) có mục chọn file `.bin` + nút **Cập nhật Firmware** + thanh tiến trình.
   - Trình duyệt gửi raw binary `POST /api/ota` kèm `Content-Length`. ESP32 đọc chunk (1 KB), vừa ghi `Update.write()` vừa gọi `Relay_Loop()` và `esp_task_wdt_reset()`. Nếu lỗi/timeout/size sai thì `Update.abort()` và trả HTTP 400/500; nếu thành công thì trả JSON `{"status":"ok"}`, flush, rồi `ESP.restart()`.
   - Kiểm tra bảng partition của `esp32-s3-devkitc-1` bảo đảm có 2 phân vùng OTA (`app0`/`app1`).
2. **Chẩn đoán từ xa trên Web UI:**
   - Tab 2 (`Phần cứng`): hiển thị trạng thái **8 chân `DI1–DI8` realtime** (đã có sẵn trong `/api/status`).
   - Tab 3 (`Cập nhật`): nút **Khởi động lại (Reboot)** (`POST/GET /api/reboot`) và hiển thị lý do reset gần nhất (`esp_reset_reason()`).
   - Thêm ring-buffer log gọn trong RAM (VD ~40–50 dòng gần nhất) + endpoint `GET /api/logs` để xem log qua trình duyệt không cần cắm cáp USB.

---

## 5. Quy tắc làm việc & Git

- Nhánh làm việc hiện tại: **`hotfix/v2`** (tách từ `main`). Không commit trực tiếp lên `main`.
- Ưu tiên code tối giản, dễ đọc, ít cấp phát `String` động dư thừa trong `loop()`, tránh cài thêm thư viện ngoài (có thể bỏ `ArduinoJson` nếu không dùng hoặc giữ nguyên nếu muốn tránh thay đổi `platformio.ini`).
- Sau khi sửa xong bắt buộc chạy `pio run` để kiểm tra compile sạch (không warning nghiêm trọng), kiểm tra dung lượng Flash/RAM phù hợp phân vùng OTA.
