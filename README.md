# Hộp Khóa Tập Trung Pomodoro IoT

![ESP32](https://img.shields.io/badge/MCU-ESP32-E7352C?style=for-the-badge&logo=espressif&logoColor=white)
![C++](https://img.shields.io/badge/Firmware-C%2B%2B%20%2F%20Arduino-00599C?style=for-the-badge&logo=cplusplus&logoColor=white)
![MQTT](https://img.shields.io/badge/Protocol-MQTT%20EMQX-660066?style=for-the-badge&logo=eclipse-mosquitto&logoColor=white)
![Node-RED](https://img.shields.io/badge/Dashboard-Node--RED-8F0000?style=for-the-badge&logo=nodered&logoColor=white)
![Display](https://img.shields.io/badge/Display-ST7789%20240x240-1E88E5?style=for-the-badge)

---

## 1. Thông Tin Đề Tài

- **Tên đề tài:** Hộp Khóa Tập Trung Pomodoro IoT
- **Học phần:** Phát triển ứng dụng IoT (`PHY3640`)
- **Sinh viên thực hiện:** Nguyễn Quốc Huy — MSV: `23001614` ([@TuiHuyy](https://github.com/TuiHuyy))
- **Lớp / Đơn vị:** K68 Máy tính và Khoa học thông tin — Khoa Toán - Cơ - Tin học, Trường Đại học Khoa học Tự nhiên, ĐHQGHN
- **Giảng viên hướng dẫn:** Nguyễn Anh Tuấn
- **Kho lưu trữ:** https://github.com/TuiHuyy/IOT-POMODORO-LOCK-BOX
- **Video minh họa hoạt động:** *(Cập nhật link YouTube tại đây)*

---

## 2. Tổng Quan Dự Án

Hộp Khóa Tập Trung Pomodoro IoT là thiết bị hỗ trợ rèn luyện kỷ luật học tập và làm việc theo phương pháp Pomodoro trên nền tảng vi điều khiển **ESP32**. Thay vì chỉ đếm ngược mềm trên ứng dụng điện thoại rất dễ bị bỏ qua, hệ thống kết hợp cơ cấu chốt khóa vật lý cùng cảm biến kép để buộc người dùng cách ly hoàn toàn khỏi điện thoại trong suốt phiên tập trung.

Hệ thống vận hành đồng bộ giữa phần cứng và nền tảng web:

1. **Tương tác trực tiếp trên hộp:** Màn hình màu IPS ST7789 hiển thị đầy đủ tiếng Việt có dấu gồm trạng thái Wi-Fi, MQTT, đồng hồ đếm ngược, thanh tiến trình, khoảng cách đo từ cảm biến và cảnh báo vi phạm. Người dùng bắt đầu phiên, xác nhận kết quả hoặc nhấn giữ 3 giây để hủy khẩn cấp ngay bằng nút bấm vật lý.
2. **Giám sát gian lận đa lớp:** Kết hợp đồng thời cảm biến siêu âm HC-SR04 đo khoảng cách đặt máy và cảm biến hồng ngoại MH-B giám sát đóng mở nắp. Mọi hành vi cậy nắp, rút điện thoại hay đóng nắp hộp rỗng đều kích hoạt báo động âm thanh, nhấp nháy màn hình và lập tức đóng băng đồng hồ đếm ngược.
3. **Điều khiển và theo dõi hai chiều qua Node-RED Dashboard:** Thiết bị trao đổi dữ liệu JSON thời gian thực qua giao thức MQTT với broker `broker.emqx.io`. Từ giao diện web, người dùng có thể cài đặt thời lượng linh hoạt theo giờ, phút, giây, ra lệnh bắt đầu, hủy phiên, đặt lịch khóa và tra cứu lịch sử kèm số lần vi phạm của từng phiên.

---

## 3. Đặt Bài Toán & Mục Tiêu Giải Pháp

### 3.1. Vấn đề thực tế

1. **Mất tập trung do điện thoại thông minh:** Thói quen vô thức cầm máy kiểm tra tin nhắn hoặc mạng xã hội làm gián đoạn luồng suy nghĩ sâu trong giờ học và làm việc.
2. **Hạn chế của các ứng dụng Pomodoro thuần phần mềm:** Người dùng có thể dễ dàng tắt ứng dụng hoặc bấm bỏ qua bộ đếm mà không có rào cản vật lý hay cơ chế ghi nhận vi phạm rõ ràng.
3. **Lỗ hổng ở các hộp khóa đơn cảm biến:** Nếu chỉ giám sát nắp hộp mà không kiểm tra vật thể bên trong, người dùng vẫn có thể chạy bộ đếm với hộp rỗng; ngược lại nếu không đóng băng thời gian khi mở nắp thì đồng hồ vẫn trôi hết dù điện thoại đã bị lấy ra.

### 3.2. Mục tiêu giải pháp

Xây dựng một hộp khóa tập trung nhỏ gọn, chi phí linh kiện hợp lý, đảm bảo kiểm tra đủ điều kiện trước khi khóa, phát hiện chính xác từng kiểu gian lận nhờ lọc nhiễu phần mềm, phản hồi tức thời trên màn hình tích hợp và đồng bộ đầy đủ dữ liệu lên Node-RED Dashboard.

---

## 4. Kiến Trúc Hệ Thống

```mermaid
flowchart LR
    subgraph SENSORS["Khối cảm biến & Nút nhấn"]
        HCSR04["HC-SR04<br/>Đo khoảng cách máy<br/>GPIO 5 / 19"]
        MHB["Hồng ngoại MH-B<br/>Kiểm tra nắp hộp<br/>GPIO 26"]
        BTN["Nút nhấn vật lý<br/>Bắt đầu / Giữ 3s hủy<br/>GPIO 14"]
    end

    subgraph MCU["Khối xử lý trung tâm"]
        ESP32["ESP32 DevKit V1<br/>Máy trạng thái 5 chế độ<br/>Lọc trung vị & Chống nhiễu"]
    end

    subgraph ACTUATORS["Khối chấp hành & Hiển thị"]
        TFT["Màn hình ST7789 240x240<br/>Giao diện tiếng Việt<br/>SPI + GPIO 21 / 4"]
        SERVO["Servo SG90 360°<br/>Chốt khóa cơ khí<br/>GPIO 13"]
        BUZZ["Còi Buzzer & LED<br/>Báo động & Phản hồi<br/>GPIO 25 / 2"]
    end

    subgraph CLOUD["Truyền thông & Giám sát từ xa"]
        MQTT["EMQX MQTT Broker<br/>broker.emqx.io:1883"]
        NODERED["Node-RED Dashboard<br/>Điều khiển, Cảnh báo & Lịch sử"]
    end

    HCSR04 --> ESP32
    MHB --> ESP32
    BTN --> ESP32

    ESP32 --> TFT
    ESP32 --> SERVO
    ESP32 --> BUZZ

    ESP32 <-->|"status / alert / cmd<br/>JSON qua Wi-Fi"| MQTT
    MQTT <-->|"Đồng bộ thời gian thực"| NODERED
```

---

## 5. Lưu Đồ Máy Trạng Thái

```mermaid
stateDiagram-v2
    [*] --> IDLE: Khởi động & Mở chốt

    IDLE --> IDLE: Bấm Start nhưng thiếu máy<br/>hoặc nắp mở (Bíp 2 lần + WARN)
    IDLE --> RUNNING: Đủ máy + Đóng nắp<br/>Khóa chốt SG90 & Bắt đầu đếm

    RUNNING --> TAMPER: Mở nắp > 250ms<br/>hoặc mất máy > 700ms
    TAMPER --> TAMPER: Đóng băng đồng hồ<br/>Hú còi, nháy LED & phân loại lỗi<br/>LID_OPEN / LID_AND_PHONE / NO_PHONE
    TAMPER --> RUNNING: Đã bỏ máy lại & đóng kín nắp<br/>ổn định >= 800ms

    RUNNING --> SUCCESS: Đếm ngược về 00:00:00<br/>Mở chốt & phân loại 0 lỗi / có lỗi
    RUNNING --> FAILED: Giữ nút 3s hoặc nhận lệnh ABORT
    TAMPER --> FAILED: Giữ nút 3s hoặc nhận lệnh ABORT

    SUCCESS --> IDLE: Sau 10s hoặc bấm nút / RESET
    FAILED --> IDLE: Sau 10s hoặc bấm nút / RESET
```

---

## 6. Tính Năng Kỹ Thuật Nổi Bật

- **Kiểm tra điều kiện đầu vào chặt chẽ:** Chỉ cho phép khóa chốt khi thỏa mãn đồng thời hai điều kiện: khoảng cách HC-SR04 nằm trong vùng `0.5 cm` đến `< 13.8 cm` (đáy hộp rỗng `14.5 cm`) và cảm biến MH-B báo nắp đã đóng kín. Nếu thiếu một trong hai, hộp phát 2 tiếng bíp, hiện cảnh báo đỏ trong `1.8` giây và đẩy thông báo `WARN` lên Dashboard.
- **Lọc nhiễu cảm biến đa tầng:**
  - Cảm biến siêu âm HC-SR04 lấy mẫu mỗi `100 ms` và đưa qua bộ lọc trung vị 5 mẫu để loại bỏ các xung nhiễu đơn lẻ.
  - Áp dụng ngưỡng thời gian xác nhận riêng cho từng tình huống: mở nắp `250 ms`, mất điện thoại lúc đang chạy `700 ms`, rút máy khi đang mở nắp `400 ms` và yêu cầu phục hồi ổn định liên tục `800 ms` mới tắt báo động.
- **Cơ chế chống gian lận đóng băng thời gian:** Ngay khi phát hiện vi phạm, bộ đếm ngược lập tức tạm dừng tại đúng giây hiện tại, còi báo động hú liên tục theo nhịp `250 ms` bật / `150 ms` tắt, khung màn hình nhấp nháy đỏ vàng kèm LED `GPIO 2` mỗi `180 ms`. Firmware phân biệt rõ 3 kịch bản `LID_OPEN`, `LID_AND_PHONE` và `NO_PHONE` để cập nhật lên màn hình và Dashboard theo thời gian thực.
- **Phân loại kết quả hoàn thành minh bạch:** Khi hết giờ, chốt servo tự động mở khóa và tách rõ hai mức đánh giá:
  - **Hoàn thành xuất sắc:** 0 lần vi phạm, khung viền xanh lá, bíp 3 tiếng.
  - **Hoàn thành có lỗi:** Khung viền cam, bíp 2 tiếng, thống kê rõ tổng số lần vi phạm và số lần lấy điện thoại ra khỏi hộp.
- **Hủy phiên khẩn cấp có thanh tiến trình:** Khi đang ở trạng thái chạy, nhấn giữ nút vật lý quá `300 ms` sẽ hiện thanh tiến trình màu đỏ tăng dần tới 100%; giữ đủ `3 giây` sẽ mở chốt, phát 1 tiếng bíp dài `750 ms` và ghi nhận phiên `FAILED`.
- **Điều khiển servo SG90 360 độ chính xác bằng xung 50 Hz:** Xuất trực tiếp chu kỳ `20 ms` với xung khóa `1000 µs`, xung mở `2000 µs`, kết hợp 4 xung phanh dừng `1500 µs` rồi cắt tín hiệu về `0 V` để chống trôi trục. Hỗ trợ lệnh căn góc và chỉnh nhanh thời gian trực tiếp qua Serial Monitor ở chế độ chờ (`+ms`, `-ms`, `L <ms>`, `O <ms>`, `t <phút>` hoặc `t <giây>s`).
- **Tối ưu ổn định kết nối mạng:** Tự động kiểm tra và kết nối lại Wi-Fi/MQTT mỗi 5 giây không gây đứng vòng lặp chính, hiển thị trực quan trạng thái `W/MQTT` trên thanh tiêu đề màn hình ST7789.

---

## 7. Danh Mục Phần Cứng & Sơ Đồ Đấu Nối GPIO

### 7.1. Bảng linh kiện sử dụng

| Tên linh kiện | Thông số kỹ thuật | Số lượng | Vai trò trong hệ thống |
| :--- | :--- | :---: | :--- |
| **ESP32 DevKit V1** | Vi xử lý 2 nhân 240 MHz, Wi-Fi 2.4 GHz, 30 chân | 1 | Bộ điều khiển trung tâm, xử lý máy trạng thái và kết nối MQTT |
| **Màn hình IPS ST7789** | 1.3 inch, độ phân giải 240×240, giao tiếp SPI | 1 | Hiển thị giao diện tiếng Việt, đồng hồ, cảm biến và cảnh báo |
| **Cảm biến siêu âm HC-SR04** | Tầm đo 2–400 cm, nguồn 5V DC | 1 | Phát hiện có hoặc không có điện thoại bên trong lòng hộp |
| **Cảm biến hồng ngoại MH-B** | Module dò vật cản điều chỉnh ngưỡng bằng biến trở | 1 | Giám sát trạng thái đóng hoặc mở của nắp hộp |
| **Servo SG90 360°** | Xoay liên tục, nguồn 5V, điều khiển xung 50 Hz | 1 | Đóng và mở chốt khóa cơ khí của nắp hộp |
| **Còi Buzzer tích cực** | Module kích mức thấp, nguồn 3.3V–5V | 1 | Phát âm thanh xác nhận thao tác và hú còi báo động |
| **Nút bấm cơ học** | Nút nhấn nhả 2 chân | 1 | Bắt đầu phiên, reset màn hình kết quả và giữ 3 giây để hủy sớm |

### 7.2. Bảng phân bổ chân GPIO trên ESP32

| Linh kiện | Chân linh kiện | Chân ESP32 | Chế độ cấu hình | Ghi chú |
| :--- | :--- | :--- | :--- | :--- |
| **ST7789** | `SCL` / `SDA` | `GPIO 18` / `GPIO 23` | SPI phần cứng | Bus VSPI mặc định của ESP32 (`SPI_MODE3`) |
| **ST7789** | `DC` / `RES` | `GPIO 21` / `GPIO 4` | `OUTPUT` | Không dùng chân `CS` (`TFT_CS = -1`) |
| **HC-SR04** | `TRIG` / `ECHO` | `GPIO 5` / `GPIO 19` | `OUTPUT` / `INPUT` | Cấp nguồn `5V`, lọc trung vị 5 mẫu |
| **Hồng ngoại MH-B** | `OUT` | `GPIO 26` | `INPUT_PULLUP` | Mức `LOW` tương ứng nắp đã đóng |
| **Servo SG90 360°** | `SIGNAL` | `GPIO 13` | `OUTPUT` | Dây nguồn đỏ cấp vào `VIN / 5V`, nâu nối `GND` |
| **Còi Buzzer** | `I/O` | `GPIO 25` | `OUTPUT` | Kích mức thấp (`BUZZER_ACTIVE_LOW = true`) |
| **Nút nhấn vật lý** | `PIN` | `GPIO 14` | `INPUT_PULLUP` | Chân còn lại nối `GND`, chống dội `40 ms` |
| **LED báo động** | LED tích hợp | `GPIO 2` | `OUTPUT` | Nhấp nháy chu kỳ `180 ms` khi đang báo động |

### 7.3. Hình ảnh phần cứng & giao diện thực tế

| Toàn cảnh hộp Pomodoro thực tế | Giao diện Node-RED Dashboard |
| :---: | :---: |
| ![Phần cứng thực tế](docs/images/hardware.jpg) | ![Node-RED Dashboard](docs/images/dashboard.png) |

---

## 8. Giao Thức Truyền Thông MQTT

Thiết bị kết nối tới broker `broker.emqx.io` cổng `1883` và sử dụng 3 topic sau:

| Topic | Chiều truyền | Tần suất | Nội dung chính |
| :--- | :---: | :--- | :--- |
| `pomo_box_01/status` | ESP32 → Dashboard | Định kỳ 1 giây và khi đổi trạng thái | Trạng thái máy, thời gian còn lại, cờ cảm biến, khoảng cách đo, số lần vi phạm |
| `pomo_box_01/alert` | ESP32 → Dashboard | Tức thời khi có sự kiện | Các sự kiện `START`, `WARN`, `TAMPER`, `PHONE_TAKEN`, `TAMPER_CLEARED`, `SUCCESS`, `FAILED` |
| `pomo_box_01/cmd` | Dashboard → ESP32 | Khi người dùng thao tác | Lệnh `SET_TIME`, `START`, `ABORT`, `RESET` |

**Ví dụ bản tin trạng thái (`pomo_box_01/status`):**
```json
{
  "state": "RUNNING",
  "remain_sec": 1495,
  "remain_str": "00:24:55",
  "total_sec": 1500,
  "phone": 1,
  "lid_closed": 1,
  "locked": 1,
  "tamper": 0,
  "tamper_count": 0,
  "phone_taken": 0,
  "tamper_reason": "",
  "dist_cm": 8.4
}
```

**Ví dụ lệnh điều khiển từ Dashboard (`pomo_box_01/cmd`):**
```json
{ "cmd": "START", "hours": 0, "minutes": 25, "seconds": 0 }
{ "cmd": "SET_TIME", "total_sec": 15 }
{ "cmd": "ABORT" }
{ "cmd": "RESET" }
```

---

## 9. Cấu Trúc Thư Mục & Công Nghệ Sử Dụng

### 9.1. Cấu trúc kho lưu trữ

```text
IOT-POMODORO-LOCK-BOX/
├── docs/
│   └── images/            # Hình ảnh phần cứng thực tế và ảnh chụp Dashboard
├── firmware/
│   └── main.cpp           # Mã nguồn firmware ESP32 đầy đủ
├── nodered/
│   └── flow.json          # Toàn bộ Flow và giao diện Node-RED Dashboard
└── README.md              # Tài liệu mô tả dự án
```

### 9.2. Công nghệ và thư viện

- **Firmware:** C++ trên nền tảng Arduino cho ESP32 (biên dịch qua PlatformIO hoặc Arduino IDE).
- **Thư viện chính:** `WiFi`, `PubSubClient`, `ArduinoJson`, `Adafruit_GFX`, `Adafruit_ST7789`, `U8g2_for_Adafruit_GFX`.
- **Truyền thông & Giao diện web:** Giao thức MQTT qua EMQX Broker và Node-RED Dashboard.

---

## 10. Hướng Dẫn Cài Đặt & Triển Khai

### 10.1. Nạp Firmware cho ESP32

1. Mở mã nguồn `firmware/main.cpp` bằng PlatformIO trên VS Code hoặc Arduino IDE.
2. Cài đặt đầy đủ các thư viện liệt kê ở mục 9.2.
3. Chỉnh lại thông tin mạng Wi-Fi, địa chỉ broker MQTT và các tham số căn chỉnh tại phần đầu file nếu cần:
   - `WIFI_SSID`, `WIFI_PASS`
   - `PHONE_DIST_MAX_CM` (mặc định `13.8f` cm theo chiều sâu lòng hộp)
   - `lockSpinMs`, `openSpinMs` (thời gian xoay chốt SG90 360°, mặc định `300 ms`)
4. Chọn bo mạch `ESP32 Dev Module`, biên dịch và nạp chương trình qua cổng USB.
5. Mở Serial Monitor tốc độ `115200` baud khi hộp ở trạng thái chờ nếu cần căn nhanh chốt servo bằng các lệnh `+20`, `-20`, `L 300`, `O 300` hoặc đặt nhanh thời gian test bằng `t 10s`.

### 10.2. Triển khai Node-RED Dashboard

1. Cài đặt Node-RED và gói `node-red-dashboard`.
2. Mở trình soạn thảo Node-RED tại `http://localhost:1880`, chọn **Import** và nạp file `nodered/flow.json`.
3. Kiểm tra cấu hình node kết nối MQTT trỏ tới `broker.emqx.io` cổng `1883` và trùng bộ topic `pomo_box_01/*`, sau đó bấm **Deploy**.
4. Mở trình duyệt truy cập `http://localhost:1880/ui` để sử dụng Dashboard.

---

## 11. Kịch Bản Kiểm Thử Thực Tế

| Mã | Kịch bản kiểm thử | Thao tác thực hiện | Kết quả đạt được | Đánh giá |
| :--- | :--- | :--- | :--- | :---: |
| **TC-01** | Chặn khóa khi thiếu điện thoại | Đóng nắp hộp rỗng, bấm nút bắt đầu | Hộp bíp 2 lần, hiện cảnh báo đỏ `Chưa có điện thoại!`, không khóa chốt và đẩy cảnh báo `WARN` | Đạt |
| **TC-02** | Chặn khóa khi mở nắp | Đặt điện thoại vào hộp, để mở nắp và bấm nút | Hộp bíp 2 lần, hiện cảnh báo `Chưa đóng nắp hộp!`, không khóa chốt và đồng bộ lên Dashboard | Đạt |
| **TC-03** | Hoàn thành chuẩn 0 lỗi | Đặt máy, đóng nắp, chạy hết phiên | Chốt tự khóa rồi tự mở khi về `00:00:00`, bíp 3 lần, màn hình báo `HOÀN THÀNH XUẤT SẮC!` | Đạt |
| **TC-04** | Báo động cậy nắp | Đang chạy thì mở nắp hộp rồi đóng lại | Đồng hồ đóng băng ngay sau `250 ms`, còi hú, báo `LID_OPEN`, đóng nắp kín đủ `800 ms` sẽ đếm tiếp | Đạt |
| **TC-05** | Báo động lấy máy & đóng nắp rỗng | Mở nắp rút điện thoại, thử đóng nắp rỗng rồi mới trả máy lại | Chuyển liên tiếp `LID_OPEN` → `LID_AND_PHONE` → `NO_PHONE`, giữ còi hú và đóng băng đồng hồ cho tới khi đủ cả máy và nắp; hết giờ báo `HOÀN THÀNH (CÓ LỖI)` | Đạt |
| **TC-06** | Hủy phiên sớm bằng nút cứng | Đang chạy, nhấn giữ nút vật lý 3 giây | Hiện thanh tiến trình hủy màu đỏ, đủ 3 giây mở chốt, bíp dài `750 ms` và ghi nhận `FAILED` | Đạt |
| **TC-07** | Điều khiển từ xa qua Dashboard | Đổi thời gian, bấm bắt đầu và hủy phiên trực tiếp trên web | ESP32 nhận lệnh qua `pomo_box_01/cmd`, phản hồi tức thời trên ST7789 và cập nhật bảng lịch sử | Đạt |

---

## 12. Thông Số Kỹ Thuật Chính

| Thông số | Giá trị thực tế | Ghi chú |
| :--- | :--- | :--- |
| Chu kỳ đo cảm biến HC-SR04 | `100 ms` | Lọc trung vị 5 mẫu gần nhất |
| Ngưỡng nhận diện điện thoại | `0.5 cm` đến `< 13.8 cm` | Đo với đáy hộp rỗng `14.5 cm` |
| Thời gian giữ nút hủy phiên | `3000 ms` | Bắt đầu vẽ thanh tiến trình sau `300 ms` |
| Ngưỡng chống nhiễu báo động | `250 ms` / `700 ms` / `400 ms` | Tương ứng mở nắp, mất máy lúc chạy, rút máy lúc mở nắp |
| Thời gian xác nhận phục hồi | `800 ms` | Đủ cả nắp đóng và điện thoại mới tắt báo động |
| Chu kỳ đồng bộ trạng thái MQTT | `1000 ms` | Kèm gửi tức thời mỗi khi có sự kiện hoặc đổi trạng thái |
| Thời gian hiển thị màn kết quả | `10000 ms` | Tự quay về màn chờ hoặc bấm nút để về ngay |

---

## 13. Hướng Phát Triển Mở Rộng

- Bổ sung pin sạc Li-ion kèm mạch sạc và đo dung lượng pin hiển thị ngay trên thanh trạng thái để hộp hoạt động di động không phụ thuộc dây USB.
- Chuyển kết nối MQTT sang cổng bảo mật TLS 8883 có xác thực tài khoản riêng và bổ sung cổng cấu hình Wi-Fi động thay vì nạp cứng trong mã nguồn.
- Lưu trữ lịch sử tập trung dài hạn vào cơ sở dữ liệu kết hợp thống kê biểu đồ theo ngày và tuần trên Dashboard.
- Thay cảm biến hồng ngoại MH-B bằng công tắc hành trình cơ học hoặc công tắc từ để miễn nhiễm hoàn toàn với ánh sáng mạnh từ môi trường ngoài.
