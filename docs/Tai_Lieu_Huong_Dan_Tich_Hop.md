# TÀI LIỆU BÀN GIAO VÀ HƯỚNG DẪN SỬ DỤNG HỆ THỐNG ĐIỀU KHIỂN BARRIER (ESP32-S3)
 
> **Nền tảng:**  Board ESP32-S3-ETH-8DI-8RO (Vi điều khiển ESP32-S3 + Ethernet W5500 + TCA9554 8-Relay Outputs + 8-Digital Inputs)
> **Đối tượng sử dụng:** Kỹ thuật viên vận hành, Quản trị viên bãi xe và Nhà phát triển phần mềm tích hợp (Camera AI, Phần mềm bãi xe).

---

## 1. TỔNG QUAN HỆ THỐNG

Hệ thống điều khiển Barrier trung tâm sử dụng board ESP32-S3-ETH-8DI-8RO.

```mermaid
flowchart LR
    PC[" PC / Laptop<br><code>192.168.1.100</code>"] <== Cáp LAN Ethernet ==> ESP[" ESP32-S3 Board<br>Web Server (Port 80) | TCP Push Server (Port 8080)"]
    style PC fill:#1e293b,stroke:#3b82f6,color:#fff
    style ESP fill:#1e293b,stroke:#10b981,color:#fff
```

### Phương thức tương tác chính:
1. **Giao diện Web UI 4 Tab (Port 80):** Giúp kỹ thuật viên/người vận hành điều khiển, kiểm tra phần cứng và cấu hình thiết bị trực tiếp trên trình duyệt Web (Chrome, Edge, Firefox) từ PC hoặc điện thoại.
2. **HTTP RESTful API (Port 80):** Cung cấp các Endpoint chuẩn JSON cho phần mềm bãi xe (C#, Python, Java) chủ động phát lệnh điều khiển và truy vấn trạng thái.
3. **TCP Socket Push Server (Port 8080):** Duy trì kết nối realtime 24/7, tự động đẩy (Push) các sự kiện thay đổi trạng thái barrier/relay về phần mềm trung tâm lập tức mà không cần tốn tài nguyên gọi API liên tục.

---

## 2. HƯỚNG DẪN NẠP FIRMWARE & CẬP NHẬT PHẦN MỀM (DÀNH CHO KỸ THUẬT VIÊN)

Trong quá trình bảo trì hoặc lắp đặt bo mạch thay thế, kỹ thuật viên có thể tự cập nhật phần mềm cho ESP32-S3 cực kỳ nhanh chóng thông qua bộ công cụ tự động mà không cần cài đặt môi trường lập trình.

### 2.1. Chuẩn bị công cụ
- Cáp kết nối USB Type-C có tính năng truyền dữ liệu.
- Máy tính chạy hệ điều hành Windows đã cài sẵn Driver CH340 hoặc CP210x (để nhận diện cổng COM).
- Gói công cụ nạp: file `.zip` gửi kèm tài liệu này. **Không dùng lại** các gói `Tool_Nap_FW_Barrier` đã tải trước đây, chúng chứa firmware cũ.

### 2.2. Quy trình nạp Firmware
- **Bước 1:** Chép gói công cụ nạp về máy tính và click chuột phải chọn **Extract Here** (Giải nén).
- **Bước 2:** Cắm cáp USB Type-C kết nối mạch với máy tính.
- **Bước 3:** Mở thư mục vừa giải nén, bạn sẽ thấy 2 file chạy tự động (`.bat`). Hãy click đúp chuột chạy file tương ứng với tình trạng thực tế của bo mạch:

  <p align="center">
    <img src="thu-muc-giai-nen-firmware-tool.png" alt="Thư mục giải nén công cụ nạp Firmware">
  </p>

  - **Lựa chọn A - Chạy file `1_Cap_Nhat_Code.bat` (Dành cho mạch CŨ đang sử dụng):**
    - *Tác dụng:* Chỉ nạp đè phần logic chương trình mới.
    - *Đặc điểm:* An toàn tuyệt đối. Giữ nguyên 100% cấu hình IP tĩnh và thông số mạng mà mạch đang sử dụng. Không cần phải setup lại mạng.
  - **Lựa chọn B - Chạy file `2_Nap_Mach_Moi.bat` (Dành cho mạch MỚI TINH chưa từng nạp code):**
    - *Tác dụng:* Xóa trắng bộ nhớ và nạp lại từ móng toàn bộ hệ điều hành (Bootloader, Partitions, Firmware).
    - *Đặc điểm:* Sau khi nạp xong, mạch sẽ quay về trạng thái xuất xưởng với IP mặc định là `192.168.1.200`. Kỹ thuật viên cần làm lại các bước ở **Mục 3.3** để cấu hình lại mạng.
- **Bước 4:** Một cửa sổ màu đen (Command Prompt) sẽ hiện ra. Tool sẽ tự động dò tìm cổng COM và bắt đầu nạp. Bạn chỉ cần đợi thanh tiến trình chạy đến 100%.
- **Bước 5:** Khi màn hình hiện thông báo `[THANH CONG]`, bạn có thể rút cáp USB. Quá trình nạp hoàn tất. Bo mạch đã sẵn sàng hoạt động với phiên bản phần mềm mới nhất.
- **Bước 6:** Mở Web UI để kiểm tra: bản mới có **4 tab**, trong đó có tab **Cập nhật**. Nếu trang vẫn chỉ có 3 tab thì mạch còn chạy firmware cũ, cần nạp lại.

### 2.3. Cập nhật Firmware qua mạng LAN (OTA)
Áp dụng cho mạch đã chạy phiên bản có hỗ trợ OTA. Mạch đang chạy bản cũ hơn phải nạp qua USB một lần theo mục 2.2 (Lựa chọn A).

1. Mở Web UI ➔ Tab **Cập nhật** ➔ mục **Firmware qua mạng LAN**.
2. Chọn file `firmware.bin` (không dùng `bootloader.bin`, `partitions.bin` hay file gộp) ➔ bấm **Cập nhật firmware** và xác nhận.
3. Chờ thanh tiến trình đạt 100%. Mạch tự khởi động lại và trang Web tự tải lại.

Cấu hình IP tĩnh được giữ nguyên. Nếu mất kết nối giữa chừng hoặc file không hợp lệ, mạch tiếp tục chạy phiên bản hiện tại. Trong lúc cập nhật không điều khiển được barrier, chỉ thực hiện khi không có xe qua lại.

---

## 3. HƯỚNG DẪN KẾT NỐI PHẦN CỨNG & ĐƯA MÁY TÍNH VỀ CÙNG DẢI IP

### 3.1. Cấu hình IP Mặc định của Thiết bị
- **Địa chỉ IP mặc định:** `192.168.1.200`
- **Default Gateway:** `192.168.1.1`
- **Subnet Mask:** `255.255.255.0`
- **Cổng Web UI:** `80` (Truy cập: `http://192.168.1.200`)
- **Cổng TCP Push:** `8080`

### 3.2. Giải thích cơ chế Địa chỉ IP trong Mạng LAN
Để Máy tính và ESP32 có thể giao tiếp được với nhau qua cáp LAN:
- **Địa chỉ IP Máy tính (VD: `192.168.1.100`):** Địa chỉ duy nhất của card mạng máy tính.
- **Địa chỉ IP ESP32 (`192.168.1.200`):** Địa chỉ duy nhất của bo mạch điều khiển.
- **Quy tắc kết nối:** Hai thiết bị phải có địa chỉ **CÙNG DẢI MẠNG** (cùng 3 số đầu `192.168.1.x`) nhưng **KHÁC SỐ CUỐI** để tránh trùng lặp IP.

### 3.3. Hướng dẫn Đặt IP Tĩnh cho Máy tính trên Windows (10 / 11)

Khi cắm cáp LAN trực tiếp từ máy tính vào ESP32 (không qua Router có DHCP), bạn cần cài IP tĩnh cho máy tính theo các bước chi tiết sau:

**Bước 1:** Nhấn tổ hợp phím **`Win + R`** ➔ Nhập **`ncpa.cpl`** ➔ Nhấn **Enter** để mở cửa sổ *Network Connections*.
<p align="center">
  <img src="mo-lenh-ncpa.png" alt="Mở lệnh ncpa.cpl">
</p>

**Bước 2:** Chuột phải vào biểu tượng card mạng **Ethernet** ➔ Chọn **Properties**.
<p align="center">
  <img src="chon-ethernet-properties.png" alt="Chọn Ethernet Properties">
</p>

**Bước 3:** Cửa sổ mở ra, chọn **Internet Protocol Version 4 (TCP/IPv4)** ➔ Nhấn nút **Properties**.
<p align="center">
  <img src="chon-tcp-ipv4-properties.png" alt="Chọn TCP/IPv4 Properties">
</p>

**Bước 4:** Tích chọn **Use the following IP address** và nhập các thông số:
- **IP address:** `192.168.1.100` *(hoặc số bất kỳ từ 2 đến 254, ngoại trừ 200)*
- **Subnet mask:** `255.255.255.0`
- **Default gateway:** `192.168.1.1` *(hoặc để trống)*
<p align="center">
  <img src="cau-hinh-ip-tinh.png" alt="Cấu hình IP tĩnh">
</p>

**Bước 5:** Nhấn **OK** ➔ Nhấn **Close** để lưu cấu hình.

**Bước 6:** Kiểm tra kết nối mạng bằng **Command Prompt (CMD)**:
- Mở CMD ➔ Gõ lệnh: `ping 192.168.1.200`
- Nếu màn hình trả về `Reply from 192.168.1.200: bytes=32 time<1ms` ➔ **Đã kết nối thành công!**
<p align="center">
  <img src="kiem-tra-ping-thanh-cong.png" alt="Kiểm tra ping thành công">
</p>

**Bước 7:** Mở trình duyệt Web (Chrome/Edge/Firefox) ➔ Gõ địa chỉ: **`http://192.168.1.200`** để truy cập giao diện điều khiển.

---

## 4. BẢNG LOGIC VẬN HÀNH & NHẬN DIỆN TRẠNG THÁI BARRIER

Hệ thống ESP32 đọc tín hiệu phản hồi từ các chân ngõ vào số (DI) kết nối với mạch CAME ZL38 (chân 5 và chân E) để xác định trạng thái vận hành của Barrier theo bảng logic quy chuẩn sau:

<p align="center">
  <em>Bảng 1: Bảng logic nhận diện trạng thái.</em>
</p>

| Trạng thái hệ thống (`barrier_state`) | DI2 (Phản hồi Mở) | DI1 (Phản hồi Chạy/Đóng) | Thời gian & Trạng thái tín hiệu DI1 | Mô tả hành vi vận hành thực tế |
|:---|:---:|:---:|:---:|:---|
| **`OPEN`** *(Mở hoàn toàn)* | **`1`** | *N/A* | *N/A* | Cần Barrier đã nâng hết cỡ lên đỉnh. Cảm biến ngắt hành trình báo mở. |
| **`OPENING` / `CLOSING`** *(Đang nâng / Đang hạ)* | **`0`** | `0/1` | Đảo trạng thái nhấp nháy liên tục `< 2s` | Motor đang quay di chuyển cần barrier (hướng nâng/hạ xác định theo lệnh vừa phát, hoặc theo vị trí ngay trước đó nếu cần tự chạy). |
| **`CLOSED`** *(Đóng hoàn toàn)* | **`0`** | **`1`** | Giữ nguyên mức `1` liên tục `≥ 2s` (không đảo) | Cần Barrier đã hạ xuống hết cỡ chạm đất. Tín hiệu giữ nguyên liên tục `1`. |
| **`OPENING` / `CLOSING`** *(Giữ trạng thái đang chạy)* | **`0`** | **`0`** | Giữ nguyên mức `0`, dưới `5s` | Đang di chuyển chưa tới bệ. Giữ nguyên trạng thái `OPENING` hoặc `CLOSING` trước đó (không có trạng thái Dừng lửng). Quá `5s` thì về `IDLE`. |

**Các quy tắc thời gian bổ sung:**
- **Không có tín hiệu DI (test không tải hoặc đứt dây DI):** nếu sau **2 giây** kể từ lệnh mà không DI nào có tín hiệu, hệ thống tự chuyển `OPENING` ➔ `OPEN` hoặc `CLOSING` ➔ `CLOSED`. Barrier đã có tín hiệu DI ở lượt chạy trước thì chờ **5 giây**, để đèn báo chạy nháy muộn không bị hiểu thành đã chạy xong.
- **Tự nhả trạng thái khi không có DI:** `OPEN` suy đoán chỉ giữ thêm **3 giây** rồi về `IDLE` (nhãn **Chờ lệnh**). Lý do: vòng từ có thể đã hạ cần mà mạch không biết. Vì vậy lệnh `open` gửi lúc đang `OPEN` suy đoán **vẫn được thực hiện**, chỉ bị bỏ qua trong **2 giây** đầu khi còn `OPENING`. Phần mềm bãi xe **không cần** gửi `close` để mở được cho xe kế tiếp. Khi có DI xác nhận, `OPEN` được giữ cho tới khi cần rời vị trí mở.
- **Cần tự chạy khi có DI (vòng từ, tự đóng, remote):** rời vị trí mở thì báo `CLOSING`, rời vị trí đóng thì báo `OPENING`, dù mạch không gửi lệnh. Lệnh `open` gửi lúc cần đang tự hạ vẫn được thực hiện. Nếu cần đổi chiều giữa hành trình bằng remote, mạch chỉ biết khi cần tới vị trí cuối.
- **Mất cả 2 tín hiệu DI giữa chừng (tuột dây hoặc cần dừng):** sau **5 giây** hệ thống về `IDLE` để nhận lệnh tiếp. Riêng `CLOSED` được giữ nguyên.
- **Lệnh đóng khi đang `OPEN`:** tín hiệu mở hoàn toàn được bỏ qua tối đa **1,2 giây** để cần kịp rời công tắc hành trình. Quá thời gian này mà cần chưa rời, trạng thái trở lại `OPEN`.
- **Lọc nhiễu:** tín hiệu DI được lọc khoảng **45 ms** để chống nhiễu và khe hở của nguồn 24V AC 50Hz.

> ⚠️ **Lưu ý an toàn:** Khi không có tín hiệu DI, `OPEN` / `CLOSED` chỉ là trạng thái suy đoán theo thời gian. Không dùng làm căn cứ duy nhất để kết luận cần đã hạ hoặc đã nâng.

> 📌 **Ghi chú kỹ thuật về mức logic tín hiệu:**  
> - **Mức `1` (Active):** Có điện áp `+24V` xuất từ ZL38 vào chân DI của ESP32 (Optocoupler cách ly dẫn ➔ GPIO reading = `LOW`).  
> - **Mức `0` (Inactive):** Không có điện áp `0V` / thả nổi (Optocoupler ngắt ➔ GPIO reading = `HIGH`).

---

## 5. HƯỚNG DẪN SỬ DỤNG GIAO DIỆN WEB UI (4 TAB)

Trên máy tính, các tab nằm ở thanh bên trái (bấm **☰** để mở rộng, bấm lần nữa để thu gọn). Trên điện thoại, các tab nằm ở thanh dưới đáy màn hình. Bấm vào **Trực tuyến / Mất kết nối** để xem IP, thời gian hoạt động, số TCP client và lý do reset gần nhất.

### 5.1. Tab 1: Điều khiển

Tab chuyên dụng cho thao tác vận hành hàng ngày:

<p align="center">
  <img src="web-ui-tab-1-barrier-control.png" alt="Tab điều khiển"><br>
  <em>Hình 1: Tab Điều khiển.</em>
</p>

- **Tên barrier:** mặc định là Barrier 1: Ô tô 1, Barrier 2: Xe máy 1, Barrier 3: Xe máy 2, Barrier 4: Dự phòng. Đổi được trong tab Cài đặt, hình xe trên thẻ đổi theo tên. Đổi tên không làm đổi `id` và kênh relay.
- **Nhãn trạng thái của 4 Barrier:**

| Nhãn trên Web UI | Màu | Giá trị trong API |
|---|---|---|
| Chờ lệnh | Xám | `IDLE` |
| Đang mở | Vàng | `OPENING` |
| Đã mở | Xanh lá | `OPEN` |
| Đang đóng | Vàng | `CLOSING` |
| Đã đóng | Đỏ | `CLOSED` |
| Không rõ | Xám | Mất kết nối tới thiết bị |

- **Hình cần barrier:** Nâng/hạ theo trạng thái ở trên, chỉ là minh hoạ, không phải góc cần thực tế. Cần trên hình luôn đi hết hành trình trong khoảng 4 giây, có thể lệch với nhãn trạng thái; hãy căn cứ vào nhãn. Cần mờ nghĩa là chưa biết vị trí hoặc mất kết nối.
- **2 nút lệnh cho từng Barrier:**
  - **Mở:** Kích rơ-le Mở (CH1 cho Ô tô 1, CH3 cho Xe máy 1, CH5 cho Xe máy 2, CH7 cho Dự phòng).
  - **Đóng:** Kích rơ-le Đóng (CH2 cho Ô tô 1, CH4 cho Xe máy 1, CH6 cho Xe máy 2, CH8 cho Dự phòng).
- **Thanh gạt:** Có thể đổi 2 nút thành thanh gạt trong tab Cài đặt. Gạt sang phải (nền xanh lá) là mở, sang trái là đóng. Khi chưa biết vị trí, núm nằm giữa: bấm bên trái để đóng, bên phải để mở.
- **Khóa nút chống bấm nhầm** (áp dụng cho cả thanh gạt):
  - Barrier đang chạy thì cả 2 nút bị khóa. Barrier đã mở thì khóa nút Mở, đã đóng thì khóa nút Đóng.
  - **Mất kết nối:** Hiện cảnh báo đỏ và khóa toàn bộ thao tác cho tới khi có kết nối lại.
- **Nhật ký thao tác:** 40 sự kiện gần nhất của phiên làm việc trên trình duyệt.

### 5.2. Tab 2: Phần cứng

Tab dành cho kỹ thuật viên kiểm tra độc lập các rơ-le, ngõ vào và đường truyền I2C:

<p align="center">
  <img src="web-ui-tab-2-hardware-test.png" alt="Tab phần cứng"><br>
  <em>Hình 2: Tab Phần cứng.</em>
</p>

Mỗi hàng gồm 2 relay và 2 ngõ vào DI của cùng một barrier, bấm relay là thấy ngay tín hiệu phản hồi. Các kênh hiển thị là của mạch có IP ghi ở đầu trang.

1. **8 kênh relay (CH1 ➔ CH8):**
   - **Xung:** Bật relay trong thời gian cài đặt (từ 100ms ➔ 2000ms) rồi tự động tắt.
   - **Công tắc:** Giữ rơ-le bật hoặc tắt cố định. Công tắc xanh nghĩa là rơ-le đang bật thực tế.
2. **8 ngõ vào DI (DI1 ➔ DI8):** Hiển thị mức `0` / `1` sau bộ lọc (ô xanh là có tín hiệu), cập nhật mỗi 0,5 giây khi đang mở tab này.
3. **Quét I2C:** Phát hiện chip mở rộng I/O **TCA9554** tại địa chỉ `0x20`.

### 5.3. Tab 3: Cập nhật

<p align="center">
  <img src="web-ui-tab-3-update.png" alt="Tab cập nhật"><br>
  <em>Hình 3: Tab Cập nhật.</em>
</p>

1. **Firmware qua mạng LAN:** Xem mục 2.3.
2. **Bảo trì:** Xem lý do reset gần nhất, xem log thiết bị và khởi động lại mạch từ xa.

### 5.4. Tab 4: Cài đặt

<p align="center">
  <img src="web-ui-tab-4-settings.png" alt="Tab cài đặt"><br>
  <em>Hình 4: Tab Cài đặt.</em>
</p>

1. **Địa chỉ mạng:** Lưu cố định vào bộ nhớ NVS (không bị mất khi tắt điện).
   - **Địa chỉ IP:** Nhập IP mới (Ví dụ: `192.168.1.150` hoặc `10.0.0.200`).
   - **Default gateway:** Nhập Gateway tương ứng (Ví dụ: `192.168.1.1` hoặc `10.0.0.1`).
   - **Subnet mask:** Mặc định `255.255.255.0`.
   - IP và gateway phải **cùng dải mạng**, nếu không trang Web báo lỗi và không cho lưu.
   - Bấm **Lưu và khởi động lại**. Trang Web đếm ngược **5 giây** rồi chuyển sang địa chỉ IP mới.
2. **Tên barrier:** Tối đa 20 ký tự, không dùng dấu `"` và `\`. Tên lưu trong bộ nhớ của mạch nên máy nào mở trang cũng thấy, không cần khởi động lại. Để trống là về tên mặc định.
3. **Giao diện:** Chọn màu Sáng / Tối / Theo máy và kiểu điều khiển barrier (Nút Mở / Đóng hoặc Thanh gạt). Cài đặt này lưu riêng trên từng trình duyệt, đổi IP thiết bị thì phải chọn lại.
4. **TCP Push:** Địa chỉ TCP Socket (`<IP_ESP32>:8080`) để phần mềm bãi xe kết nối.

---

## 6. TÀI LIỆU TÍCH HỢP REST API (DÀNH CHO LẬP TRÌNH VIÊN)

Dành cho nhà phát triển phần mềm bãi xe / Camera AI gửi lệnh điều khiển bằng HTTP GET.
*(Ví dụ IP thiết bị: `192.168.1.200`)*

### 6.1. Điều khiển Barrier (State Machine & Interlock)
*   **Endpoint:** `GET /api/barrier`
*   **Tham số (Query Parameters):**
    *   `id` *(Tùy chọn)*: ID Barrier (`1` đến `4`, mặc định `1`).
        *   `1`: Barrier Ô tô 1 (Relay CH1/CH2, DI1/DI2)
        *   `2`: Barrier Xe máy 1 (Relay CH3/CH4, DI3/DI4)
        *   `3`: Barrier Xe máy 2 (Relay CH5/CH6, DI5/DI6)
        *   `4`: Barrier Dự phòng (Relay CH7/CH8, DI7/DI8)
    *   `action` *(Bắt buộc)*: `open` | `close`
    *   `duration` *(Tùy chọn)*: Thời gian xung (ms), từ `100` đến `5000`, mặc định `400`. Giá trị ngoài khoảng được đưa về `400`.
*   Cho phép đảo chiều ngay khi đang chạy. Rơ-le chiều cũ được tắt trước khi kích chiều mới.
*   Lệnh bị bỏ qua (`ignored`) khi barrier đang chạy đúng chiều đó hoặc đã ở đúng vị trí đó. Ngoại lệ: `OPEN` chỉ là suy đoán vì không có DI thì `open` vẫn được thực hiện.
*   **Mã lỗi:** `400` khi sai `id` hoặc `action`. `503` khi mất kết nối dây mạng, hoặc khi mạch không điều khiển được rơ-le (`"result": "error"`): barrier **không chạy**, trạng thái giữ nguyên, phần mềm cần báo người trực.

**Ví dụ 1: Mở Barrier 1 (Ô tô 1)**  
`GET http://192.168.1.200/api/barrier?id=1&action=open`

**Phản hồi thành công (JSON):**
```json
{
  "result": "ok",
  "barrier": 1,
  "action": "open",
  "duration_ms": 400,
  "current_state": "OPENING"
}
```

**Phản hồi khi Đảo hướng di chuyển (Preemptive Reversal):**
```json
{
  "result": "ok",
  "barrier": 1,
  "action": "close",
  "duration_ms": 400,
  "current_state": "CLOSING"
}
```

**Phản hồi khi trùng lệnh (Bị bỏ qua):**
```json
{
  "result": "ignored",
  "barrier": 1,
  "action": "open",
  "duration_ms": 400,
  "current_state": "OPEN"
}
```

### 6.2. Kiểm tra Trạng thái Toàn hệ thống
*   **Endpoint:** `GET /api/status`

**Phản hồi mẫu (JSON):**
```json
{
  "status": "online",
  "ip": "10.2.22.12",
  "gateway": "10.2.22.1",
  "subnet": "255.255.255.0",
  "uptime_s": 3600,
  "eth_link": true,
  "tcp_clients": 1,
  "relays_byte": 0,
  "relays": {
    "CH1": false, "CH2": false, "CH3": false, "CH4": false,
    "CH5": false, "CH6": false, "CH7": false, "CH8": false
  },
  "di1": 0,
  "di2": 1,
  "di3": 0,
  "di4": 0,
  "di5": 0,
  "di6": 0,
  "di7": 0,
  "di8": 0,
  "barrier_1_state": "OPEN",
  "barrier_2_state": "CLOSED",
  "barrier_3_state": "OPENING",
  "barrier_4_state": "OPENING",
  "barrier_1_name": "",
  "barrier_2_name": "",
  "barrier_3_name": "",
  "barrier_4_name": "Ô tô 2",
  "reset_reason": "POWERON"
}
```

*   `di1`–`di8`: mức tín hiệu sau bộ lọc (`1` = có điện áp kích).
*   `barrier_1_name`–`barrier_4_name`: tên đã đặt trong tab Cài đặt, chuỗi rỗng nếu đang dùng tên mặc định.
*   `reset_reason`: lý do khởi động lại gần nhất: `POWERON` (cấp nguồn), `SOFTWARE` (đổi IP, OTA, reboot từ xa), `TASK_WDT` / `INT_WDT` / `WDT` (watchdog), `PANIC` (lỗi phần mềm), `BROWNOUT` (sụt nguồn), `EXTERNAL`, `USB`, `UNKNOWN`.

### 6.3. Điều khiển Kênh Relay Thô (Raw Relay Control)
*   **Endpoint:** `GET /api/relay`
*   **Tham số:** `ch` (`1`–`8` hoặc `all`), `action` (`pulse` | `on` | `off`), `duration` (ms, mặc định `400`).
*   Trả về mã `400` nếu thiếu `ch` hoặc `ch` ngoài khoảng `1`–`8`. Phiên bản trước tự kích CH1 trong trường hợp này.
*   Bật một kênh thì kênh ngược chiều của cùng barrier (CH1/CH2, CH3/CH4, CH5/CH6, CH7/CH8) tự tắt. `ch=all` chỉ dùng được với `action=off`, bật tất cả sẽ trả mã `400`.
*   Trả về mã `503` nếu mạch không điều khiển được rơ-le.
*   Đây là lệnh thô để kiểm tra phần cứng, không cập nhật trạng thái barrier. Vận hành barrier phải dùng `/api/barrier`.

**Ví dụ Bật Relay 3:**  
`GET http://192.168.1.200/api/relay?ch=3&action=on`


### 6.4. Đổi IP và tên barrier qua API
*   **Đổi IP:** `GET /api/config/setip?ip=192.168.1.150&gw=192.168.1.1&sn=255.255.255.0`. IP và gateway phải cùng dải mạng, không nhận địa chỉ mạng, broadcast, `0.0.0.0`, `127.x.x.x` hay IPv6. Sai thì trả mã `400` và giữ nguyên cấu hình cũ.
*   **Đổi tên:** `GET /api/config/setname?id=4&name=%C3%94%20t%C3%B4%202`. `name` mã hoá URL, tối đa 60 byte UTF-8, không chứa `"` và `\`; để trống là về tên mặc định. Sai thì trả mã `400`. Có hiệu lực ngay, không khởi động lại.

### 6.5. Cập nhật Firmware (OTA)
*   **Endpoint:** `POST /api/ota`
*   **Body:** nội dung thô (raw binary) của `firmware.bin`, bắt buộc có header `Content-Length`. Không dùng `multipart/form-data`.

```bash
curl --data-binary @firmware.bin http://192.168.1.200/api/ota
```

**Phản hồi thành công** (mạch tự khởi động lại ngay sau đó):
```json
{"status":"ok","message":"Cap nhat thanh cong, dang khoi dong lai..."}
```

**Phản hồi lỗi:** mã `400` (sai file, thiếu `Content-Length`, file quá lớn) hoặc `500` (mất kết nối, quá 5 giây không có dữ liệu, lỗi ghi flash):
```json
{"status":"error","error":"Khong phai firmware.bin cua ESP32-S3"}
```

### 6.6. Khởi động lại từ xa
*   **Endpoint:** `GET` hoặc `POST /api/reboot`
*   **Phản hồi:** `{"status":"ok","message":"Dang khoi dong lai..."}`. Tất cả rơ-le được tắt trước khi khởi động lại.

### 6.7. Xem Log thiết bị
*   **Endpoint:** `GET /api/logs`
*   **Phản hồi:** văn bản thuần (`text/plain`), tối đa 48 dòng gần nhất, cũ trước mới sau. Đầu mỗi dòng là số giây từ lúc khởi động. Log nằm trong RAM nên mất khi khởi động lại.

> ⚠️ **Bảo mật:** Các API không có xác thực, kể cả OTA và reboot. Chỉ kết nối thiết bị vào mạng LAN nội bộ tin cậy.

---

## 7. TÀI LIỆU TÍCH HỢP TCP PUSH SERVER (PORT 8080 - REALTIME)

Giúp phần mềm bãi xe không cần tốn tài nguyên gọi API (polling) liên tục.

- **Địa chỉ kết nối:** Socket TCP `192.168.1.200:8080`
- **Tối đa client:** 4 kết nối đồng thời. Client thứ 5 nhận `{"event":"rejected","reason":"max_clients"}` rồi bị đóng kết nối.
- **Tự dọn kết nối chết:** ESP32 đóng kết nối khi client ngắt hoặc không nhận dữ liệu quá 5 giây. Phần mềm tích hợp cần tự kết nối lại khi mất kết nối, sau đó gọi `/api/status` để lấy trạng thái hiện tại.
- **Định dạng dữ liệu:** JSON (mỗi sự kiện nằm trên 1 dòng kết thúc bằng `\r\n`).

### 7.1. Hướng dẫn Cấu hình Phần mềm PuTTY để Test Nhận Bản tin Realtime

Dành cho kỹ thuật viên muốn kiểm tra nhanh việc nhận bản tin sự kiện TCP Push (Port 8080) từ ESP32 mà không cần viết code phần mềm:

**Bước 1:** Khởi động phần mềm **PuTTY** trên máy tính.

**Bước 2:** Cài đặt các thông số kết nối TCP Socket:
- **Host Name (or IP address):** Nhập địa chỉ IP của ESP32 (Mặc định: `192.168.1.200`).
- **Port:** Nhập `8080`.
- **Connection type:** Tích chọn vào mục **`Raw`** (hoặc `Telnet`).

<p align="center">
  <img src="putty-cau-hinh-tcp-socket.png" alt="Cấu hình kết nối TCP Socket trên PuTTY"><br>
  <em>Hình 5: Cấu hình kết nối TCP Socket (Port 8080) trên PuTTY.</em>
</p>

**Bước 3:** Nhấn nút **Open** ở góc dưới để bắt đầu kết nối.

**Bước 4:** Cửa sổ dòng lệnh màn hình đen hiện ra:
- ESP32 ngay lập tức trả về bản tin chào mừng JSON: `{"event":"connected",...}`
- Khi bạn bấm các nút điều khiển **MỞ / ĐÓNG** trên Web UI hoặc có tín hiệu cảm biến DI từ ZL38, PuTTY sẽ tự động hiển thị các dòng JSON phản hồi thời gian thực.

<p align="center">
  <img src="putty-nhan-ban-tin-json.png" alt="Nhận bản tin sự kiện JSON thời gian thực trên PuTTY"><br>
  <em>Hình 6: Nhận bản tin sự kiện JSON thời gian thực trên PuTTY.</em>
</p>

### 7.2. Bản tin khi vừa kết nối thành công (Welcome message):
```json
{"event":"connected","ip":"192.168.1.200","port":8080,"version":"1.0"}
```

### 7.3. Bản tin Sự kiện đẩy về Thời gian thực (Event Push):
```json
{"event":"barrier_cmd","barrier":1,"channel":1,"action":"open","duration_ms":400,"timestamp_ms":12345}
{"event":"barrier_state","barrier":1,"state":"OPENING","timestamp_ms":12345}
{"event":"relay_off","channel":1,"timestamp_ms":12745}
{"event":"barrier_state","barrier":1,"state":"OPEN","timestamp_ms":14200}
{"event":"barrier_cmd","barrier":1,"channel":2,"action":"close","duration_ms":400,"timestamp_ms":18000}
{"event":"barrier_state","barrier":1,"state":"CLOSING","timestamp_ms":18000}
{"event":"barrier_state","barrier":1,"state":"CLOSED","timestamp_ms":20500}
```

---

## 8. HƯỚNG DẪN KHẮC PHỤC SỰ CỐ (TROUBLESHOOTING)

| Triệu chứng | Nguyên nhân có thể | Cách khắc phục |
|---|---|---|
| Không gõ được `http://192.168.1.200` trên máy tính | • Cáp mạng bị lỏng.<br>• Máy tính chưa đặt IP dải `192.168.1.x`. | • Kiểm tra đèn LED cổng RJ45 sáng/chớp.<br>• Làm theo mục 3.3 để đặt IP máy tính thành `192.168.1.100`. |
| Báo lỗi `Request Timed Out` khi ping | • Khác dải IP Subnet.<br>• ESP32 chưa cấp nguồn. | • Đặt lại Subnet Mask `255.255.255.0`.<br>• Kiểm tra nguồn DC cấp cho ESP32. |
| Web UI báo **Mất kết nối** | • Dứt dây mạng LAN.<br>• ESP32 đang khởi động lại. | • Kiểm tra lại dây cáp LAN.<br>• Chờ 5 giây rồi tải lại trang (`Ctrl + F5`). |
| Đổi IP xong bị mất kết nối Web | Máy tính chưa đổi dải IP theo IP mới của ESP32. | Đổi IP tĩnh máy tính sang cùng dải với IP mới (Ví dụ đổi ESP32 thành `10.0.0.200` thì đổi máy tính thành `10.0.0.100`). |
| Không vào được Web ngay sau khi cập nhật Firmware | Địa chỉ MAC của mạch thay đổi khi lên phiên bản mới, máy tính còn nhớ MAC cũ. | Mở CMD bằng quyền Administrator, chạy `arp -d *` rồi thử lại. |
| Mạch tự khởi động lại | Watchdog, sụt nguồn hoặc nhiễu. | Xem **Lý do reset gần nhất** ở Tab Cập nhật (`reset_reason` trong `/api/status`). `BROWNOUT`: kiểm tra nguồn cấp. |
| Bấm Mở / Đóng báo **Khong dieu khien duoc relay (loi I2C)** | Mạch mất liên lạc với chip điều khiển rơ-le do nhiễu hoặc sụt nguồn. Lệnh đó chưa được thực hiện. | • Thử lại sau vài giây, mạch tự phục hồi mỗi giây.<br>• Vẫn lỗi thì ngắt nguồn mạch rồi cấp lại và kiểm tra nguồn. |
| Quên địa chỉ IP đã lưu trong NVS | Không nhớ IP tĩnh đã cài. | Chạy `2_Nap_Mach_Moi.bat` (mục 2.2, Lựa chọn B) để xóa cấu hình và đưa mạch về `192.168.1.200`. Tên barrier đã đặt cũng bị xóa. |

---
*Tài liệu hướng dẫn bàn giao hệ thống điều khiển Barrier ESP32-S3.*
