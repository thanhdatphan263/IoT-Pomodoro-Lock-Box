# Hộp Khóa Tập Trung Pomodoro IoT

![ESP32](https://img.shields.io/badge/MCU-ESP32-E7352C?style=for-the-badge&logo=espressif&logoColor=white)
![C++](https://img.shields.io/badge/Firmware-C%2B%2B%20%2F%20Arduino-00599C?style=for-the-badge&logo=cplusplus&logoColor=white)
![MQTT](https://img.shields.io/badge/Protocol-MQTT%20EMQX-660066?style=for-the-badge&logo=eclipse-mosquitto&logoColor=white)
![Node-RED](https://img.shields.io/badge/Dashboard-Node--RED-8F0000?style=for-the-badge&logo=nodered&logoColor=white)
![Display](https://img.shields.io/badge/Display-GMT130--V1.0%20ST7789-1E88E5?style=for-the-badge)

---

## 1. Thông Tin Đề Tài

- **Tên đề tài:** Hộp Khóa Tập Trung Pomodoro IoT
- **Học phần:** Phát triển ứng dụng IoT (`PHY3640`)
- **Sinh viên thực hiện:** Phan Thành Đạt - MSV: `23001595` 
- **Lớp / Đơn vị:** K68 Kỹ thuật Điện tử và Tin học - Khoa Vật lý, Trường Đại học Khoa học Tự nhiên, ĐHQGHN
- **Giảng viên hướng dẫn:** Nguyễn Anh Tuấn
- **Kho lưu trữ:** https://github.com/thanhdatphan263/IoT-Pomodoro-Lock-Box


---

## 2. Tổng Quan Dự Án

Hộp Khóa Tập Trung Pomodoro IoT là thiết bị hỗ trợ rèn luyện kỷ luật học tập và làm việc theo phương pháp Pomodoro trên nền tảng vi điều khiển **ESP32**. Thay vì chỉ đếm ngược bằng ứng dụng điện thoại rất dễ bị bỏ qua, hệ thống kết hợp chốt khóa vật lý cùng cảm biến kép để cách ly hoàn toàn điện thoại trong suốt phiên tập trung, đồng thời cho phép người dùng hoặc phụ huynh theo dõi quá trình học tập từ xa.

Hệ thống vận hành đồng bộ giữa phần cứng và nền tảng web:

1. **Tương tác trực tiếp trên hộp:** Màn hình màu IPS 1.3 inch `GMT130-V1.0` dùng chip điều khiển `ST7789` hiển thị đầy đủ tiếng Việt có dấu gồm trạng thái Wi-Fi, MQTT, đồng hồ đếm ngược, thanh tiến trình, khoảng cách đo từ cảm biến và cảnh báo vi phạm. Người dùng bắt đầu phiên, xác nhận kết quả hoặc nhấn giữ 3 giây để hủy khẩn cấp ngay bằng nút bấm vật lý.
2. **Giám sát gian lận đa lớp:** Kết hợp đồng thời cảm biến siêu âm HC-SR04 đo khoảng cách đặt máy và cảm biến hồng ngoại MH-B giám sát đóng mở nắp. Mọi hành vi cậy nắp, rút điện thoại hay đóng nắp hộp rỗng đều kích hoạt báo động âm thanh, nhấp nháy màn hình và lập tức đóng băng đồng hồ đếm ngược.
3. **Điều khiển và giám sát từ xa qua Node-RED Dashboard:** Thiết bị trao đổi dữ liệu JSON thời gian thực qua giao thức MQTT với broker `broker.emqx.io`. Trên giao diện web, người dùng có thể cài đặt thời lượng linh hoạt theo giờ, phút, giây, ra lệnh bắt đầu hoặc hủy phiên; đồng thời phụ huynh có thể giám sát trạng thái cất điện thoại của con từ xa, nhận cảnh báo vi phạm tức thời và xem lại lịch sử từng phiên học.

---

## 3. Đặt Bài Toán & Mục Tiêu Giải Pháp

### 3.1. Vấn đề thực tế

1. **Mất tập trung do điện thoại thông minh:** Thói quen vô thức cầm máy kiểm tra tin nhắn hoặc mạng xã hội làm gián đoạn luồng suy nghĩ sâu trong giờ học và làm việc.
2. **Hạn chế của các ứng dụng Pomodoro thuần phần mềm:** Người dùng có thể dễ dàng tắt ứng dụng hoặc bỏ qua bộ đếm mà không có rào cản vật lý hay cơ chế ghi nhận vi phạm rõ ràng.
3. **Khó khăn của phụ huynh khi giám sát con từ xa:** Khi bận đi làm hoặc không ngồi cạnh kiểm tra, phụ huynh khó biết con có thực sự tập trung học hay vẫn mở điện thoại sử dụng ngoài giờ quy định. Các nhắc nhở bằng lời nói thiếu dữ liệu theo dõi cụ thể và dễ tạo cảm giác bị soi mói trực tiếp.
4. **Lỗ hổng ở các hộp khóa đơn cảm biến:** Nếu chỉ giám sát nắp hộp mà không kiểm tra vật thể bên trong, người dùng vẫn có thể chạy bộ đếm với hộp rỗng; ngược lại nếu không đóng băng thời gian khi mở nắp thì đồng hồ vẫn trôi hết dù điện thoại đã bị lấy ra.

### 3.2. Mục tiêu giải pháp

Xây dựng một hộp khóa tập trung nhỏ gọn, chi phí linh kiện hợp lý, đảm bảo kiểm tra đủ điều kiện trước khi khóa, phát hiện chính xác từng kiểu gian lận nhờ lọc nhiễu phần mềm, phản hồi tức thời trên màn hình tích hợp và đồng bộ đầy đủ dữ liệu lên Node-RED Dashboard để người dùng tự rèn kỷ luật hoặc phụ huynh giám sát việc sử dụng điện thoại của con từ xa theo thời gian thực.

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
        TFT["Màn hình GMT130-V1.0<br/>ST7789 240x240, SPI<br/>GPIO 21 / 4"]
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
flowchart TD
    START([Bắt đầu]) --> IDLE

    IDLE["IDLE - Chờ sẵn sàng<br/>Mở chốt, đọc cảm biến"]
    WARN["Cảnh báo đầu vào<br/>Bíp 2 lần, hiện bảng đỏ<br/>Gửi sự kiện WARN"]
    RUNNING["RUNNING - Đang tập trung<br/>Khóa chốt SG90<br/>Đếm ngược và đồng bộ 1 giây"]
    TAMPER["TAMPER - Báo động<br/>Đóng băng đồng hồ, hú còi, nháy LED<br/>LID_OPEN / LID_AND_PHONE / NO_PHONE"]
    SUCCESS["SUCCESS - Hoàn thành<br/>Mở chốt, báo 0 lỗi hoặc có lỗi"]
    FAILED["FAILED - Thất bại<br/>Mở chốt, bíp dài 750 ms"]

    IDLE -->|"Thiếu máy hoặc mở nắp"| WARN
    WARN -->|"Sau 1.8 giây"| IDLE

    IDLE -->|"Đủ máy và đóng nắp"| RUNNING

    RUNNING -->|"Mở nắp trên 250 ms<br/>Mất máy trên 700 ms"| TAMPER
    TAMPER -->|"Đủ máy và đóng nắp<br/>ổn định từ 800 ms"| RUNNING

    RUNNING -->|"Về 00:00:00"| SUCCESS
    RUNNING -->|"Giữ nút 3s hoặc ABORT"| FAILED
    TAMPER -->|"Giữ nút 3s hoặc ABORT"| FAILED

    SUCCESS -->|"Sau 10s, bấm nút<br/>hoặc RESET"| IDLE
    FAILED -->|"Sau 10s, bấm nút<br/>hoặc RESET"| IDLE

    classDef idle fill:#E3F2FD,stroke:#1565C0,color:#0D47A1,stroke-width:1.5px
    classDef warn fill:#FFF8E1,stroke:#EF6C00,color:#E65100,stroke-width:1.5px
    classDef run fill:#E8F5E9,stroke:#2E7D32,color:#1B5E20,stroke-width:1.5px
    classDef tamper fill:#FFEBEE,stroke:#C62828,color:#B71C1C,stroke-width:1.5px
    classDef fail fill:#FCE4EC,stroke:#AD1457,color:#880E4F,stroke-width:1.5px

    class IDLE idle
    class WARN warn
    class RUNNING,SUCCESS run
    class TAMPER tamper
    class FAILED fail
```

---

## 6. Tính Năng Kỹ Thuật Nổi Bật

- **Kiểm tra điều kiện đầu vào chặt chẽ:** Chỉ cho phép khóa chốt khi thỏa mãn đồng thời hai điều kiện: khoảng cách HC-SR04 nằm trong vùng `0.5 cm` đến dưới `13.8 cm` (đáy hộp rỗng `14.5 cm`) và cảm biến MH-B báo nắp đã đóng kín. Nếu thiếu một trong hai, hộp phát 2 tiếng bíp, hiện cảnh báo đỏ trong `1.8` giây và đẩy thông báo `WARN` lên Dashboard.
- **Lọc nhiễu cảm biến đa tầng:**
  - Cảm biến siêu âm HC-SR04 lấy mẫu mỗi `100 ms` và đưa qua bộ lọc trung vị 5 mẫu để loại bỏ các xung nhiễu đơn lẻ.
  - Áp dụng ngưỡng thời gian xác nhận riêng cho từng tình huống: mở nắp `250 ms`, mất điện thoại lúc đang chạy `700 ms`, rút máy khi đang mở nắp `400 ms` và yêu cầu phục hồi ổn định liên tục `800 ms` mới tắt báo động.
- **Cơ chế chống gian lận đóng băng thời gian:** Ngay khi phát hiện vi phạm, bộ đếm ngược lập tức tạm dừng tại đúng giây hiện tại, còi báo động hú liên tục theo nhịp `250 ms` bật / `150 ms` tắt, khung màn hình nhấp nháy đỏ vàng kèm LED `GPIO 2` mỗi `180 ms`. Firmware phân biệt rõ 3 kịch bản `LID_OPEN`, `LID_AND_PHONE` và `NO_PHONE` để cập nhật lên màn hình và Dashboard theo thời gian thực.
- **Phân loại kết quả hoàn thành minh bạch:** Khi hết giờ, chốt servo tự động mở khóa và tách rõ hai mức đánh giá:
  - **Hoàn thành xuất sắc:** 0 lần vi phạm, khung viền xanh lá, bíp 3 tiếng.
  - **Hoàn thành có lỗi:** Khung viền cam, bíp 2 tiếng, thống kê rõ tổng số lần vi phạm và số lần lấy điện thoại ra khỏi hộp.
- **Hủy phiên khẩn cấp có thanh tiến trình:** Khi đang ở trạng thái chạy, nhấn giữ nút vật lý quá `300 ms` sẽ hiện thanh tiến trình màu đỏ tăng dần tới 100%; giữ đủ `3 giây` sẽ mở chốt, phát 1 tiếng bíp dài `750 ms` và ghi nhận phiên `FAILED`.
- **Điều khiển servo SG90 360 độ chính xác bằng xung 50 Hz:** Xuất trực tiếp chu kỳ `20 ms` với xung khóa `1000 µs`, xung mở `2000 µs`, kết hợp 4 xung phanh dừng `1500 µs` rồi cắt tín hiệu về `0 V` để chống trôi trục. Hỗ trợ lệnh căn góc và chỉnh nhanh thời gian trực tiếp qua Serial Monitor ở chế độ chờ (`+ms`, `-ms`, `L <ms>`, `O <ms>`, `t <phút>` hoặc `t <giây>s`).
- **Tối ưu ổn định kết nối mạng:** Tự động kiểm tra và kết nối lại Wi-Fi/MQTT mỗi 5 giây không gây đứng vòng lặp chính, hiển thị trực quan trạng thái `W/MQTT` trên thanh tiêu đề màn hình `GMT130-V1.0`.

---

## 7. Danh Mục Phần Cứng & Sơ Đồ Đấu Nối GPIO

### 7.1. Bảng linh kiện sử dụng

| Hình ảnh | Tên linh kiện | Thông số kỹ thuật | Số lượng | Vai trò trong hệ thống |
| :---: | :--- | :--- | :---: | :--- |
| <img src="docs/images/esp32.jpg" width="110" alt="ESP32 DevKit V1" /> | **ESP32 DevKit V1** | Vi xử lý 2 nhân 240 MHz, Wi-Fi 2.4 GHz, 30 chân | 1 | Bộ điều khiển trung tâm, xử lý máy trạng thái và kết nối MQTT |
| <img src="docs/images/gmt130-st7789.jpg" width="110" alt="Màn hình GMT130-V1.0" /> | **Màn hình IPS 1.3 inch GMT130-V1.0** | Độ phân giải 240×240, chip điều khiển ST7789, giao tiếp SPI | 1 | Hiển thị giao diện tiếng Việt, đồng hồ, cảm biến và cảnh báo |
| <img src="docs/images/hc-sr04.jpg" width="110" alt="Cảm biến HC-SR04" /> | **Cảm biến siêu âm HC-SR04** | Tầm đo 2–400 cm, nguồn 5V DC | 1 | Phát hiện có hoặc không có điện thoại bên trong lòng hộp |
| <img src="docs/images/mh-b.jpg" width="110" alt="Cảm biến hồng ngoại MH-B" /> | **Cảm biến hồng ngoại MH-B** | Module dò vật cản chỉnh ngưỡng bằng biến trở | 1 | Giám sát trạng thái đóng hoặc mở của nắp hộp |
| <img src="docs/images/servo-sg90.jpg" width="110" alt="Servo SG90 360 độ" /> | **Servo SG90 360°** | Xoay liên tục, nguồn 5V, điều khiển xung 50 Hz | 1 | Đóng và mở chốt khóa cơ khí của nắp hộp |
| <img src="docs/images/buzzer.jpg" width="110" alt="Còi Buzzer tích cực" /> | **Còi Buzzer tích cực** | Module kích mức thấp, nguồn 3.3V–5V | 1 | Phát âm thanh xác nhận thao tác và hú còi báo động |
| <img src="docs/images/button.jpg" width="110" alt="Nút bấm cơ học" /> | **Nút bấm cơ học** | Nút nhấn nhả 2 chân | 1 | Bắt đầu phiên, reset màn kết quả và giữ 3 giây để hủy sớm |
| <img src="docs/images/tu.jpg" width="110" alt="Tụ hóa 470 µF" /> | **Tụ hóa 470 µF** | Tụ phân cực, lọc nguồn 5V | 1 | Lọc nhiễu và chống sụt áp gây reset ESP32 khi servo SG90 quay hoặc bật Wi-Fi |
| <img src="docs/images/tro.jpg" width="110" alt="Điện trở cầu phân áp" /> | **Điện trở cầu phân áp** | 1 kΩ (R1) & 2 kΩ (R2), 1/4W | 2 | Hạ mức logic chân `ECHO` của HC-SR04 từ 5V xuống ~3.3V cho `GPIO 19` |

### 7.2. Bảng phân bổ chân GPIO trên ESP32

| Linh kiện | Chân linh kiện | Chân ESP32 | Chế độ cấu hình | Ghi chú |
| :--- | :--- | :--- | :--- | :--- |
| **GMT130-V1.0 / ST7789** | `SCL` / `SDA` | `GPIO 18` / `GPIO 23` | SPI phần cứng | Bus VSPI mặc định của ESP32 (`SPI_MODE3`) |
| **GMT130-V1.0 / ST7789** | `DC` / `RES` | `GPIO 21` / `GPIO 4` | `OUTPUT` | Không dùng chân `CS` (`TFT_CS = -1`) |
| **HC-SR04** | `TRIG` | `GPIO 5` | `OUTPUT` | Cấp nguồn `5V`, phát xung đo khoảng cách (lọc trung vị 5 mẫu) |
| **HC-SR04** | `ECHO` | `GPIO 19` *(qua cầu phân áp)* | `INPUT` | Đi qua cầu phân áp `R1 / R2` để hạ mức logic từ `5V` xuống `~3.3V` |
| **Cầu phân áp (`R1`, `R2`)** | `R1` (`1 kΩ`) / `R2` (`2 kΩ`) | `GPIO 19` & `GND` | Mạch phân áp | `R1` nối tiếp từ `ECHO` vào `GPIO 19`; `R2` nối từ `GPIO 19` xuống `GND` |
| **Hồng ngoại MH-B** | `OUT` | `GPIO 26` | `INPUT_PULLUP` | Mức `LOW` tương ứng nắp đã đóng |
| **Servo SG90 360°** | `SIGNAL` | `GPIO 13` | `OUTPUT` | Dây nguồn đỏ cấp vào `VIN / 5V`, nâu nối `GND` |
| **Tụ hóa `470 µF`** | Chân `(+)` / `(-)` | `VIN (5V)` / `GND` | Lọc nguồn | Mắc song song nguồn `5V`, chống sụt áp cho ESP32 khi servo hoạt động *(chân dài `+` vào `5V`, chân ngắn có sọc `-` vào `GND`)* |
| **Còi Buzzer** | `I/O` | `GPIO 25` | `OUTPUT` | Kích mức thấp (`BUZZER_ACTIVE_LOW = true`) |
| **Nút nhấn vật lý** | `PIN` | `GPIO 14` | `INPUT_PULLUP` | Chân còn lại nối `GND`, chống dội `40 ms` |
| **LED báo động** | LED tích hợp | `GPIO 2` | `OUTPUT` | Nhấp nháy chu kỳ `180 ms` khi đang báo động |

### 7.3. Hình ảnh phần cứng thực tế

<p align="center">
  <img src="docs/images/hardware-1.jpg" height="210" alt="Toàn cảnh hộp và mạch điều khiển" />
  <img src="docs/images/hardware-2.jpg" height="210" alt="Chốt khóa Servo SG90 bên trong hộp" />
  <img src="docs/images/hardware-3.jpg" height="210" alt="Cảm biến siêu âm HC-SR04 và hồng ngoại MH-B" />
</p>

### 7.4. Giao diện dashboard

 <img src="docs/images/dashboard.png" width="800" alt="Giao diện Node-RED Dashboard tổng quan" />
 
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
│   └── images/            # Ảnh từng linh kiện, ảnh hộp thực tế và ảnh Dashboard
├── src/
│   └── main.cpp           # Mã nguồn firmware ESP32 đầy đủ
├── nodered/
│   └── flow.json          # Toàn bộ Flow và giao diện Node-RED Dashboard
└── README.md              # Tài liệu mô tả dự án
```

### 9.2. Công nghệ và thư viện

- **Firmware:** C++ trên nền tảng Arduino cho ESP32, biên dịch qua PlatformIO hoặc Arduino IDE.
- **Thư viện chính:** `WiFi`, `PubSubClient`, `ArduinoJson`, `Adafruit_GFX`, `Adafruit_ST7789`, `U8g2_for_Adafruit_GFX`.
- **Truyền thông & Giao diện web:** Giao thức MQTT qua EMQX Broker và Node-RED Dashboard.

---

## 10. Hướng Dẫn Cài Đặt & Triển Khai

### 10.1. Nạp Firmware cho ESP32

1. Mở mã nguồn `src/main.cpp` bằng PlatformIO trên VS Code hoặc Arduino IDE.
2. Cài đặt đầy đủ các thư viện liệt kê ở mục 9.2.
3. Chỉnh lại thông tin mạng Wi-Fi, địa chỉ broker MQTT và các tham số căn chỉnh tại phần đầu file nếu cần:
   - `WIFI_SSID`, `WIFI_PASS`
   - `PHONE_DIST_MAX_CM` (mặc định `13.8f` cm theo chiều sâu lòng hộp)
   - `lockSpinMs`, `openSpinMs` (thời gian xoay chốt SG90 360°, mặc định `300 ms`)
4. Chọn bo mạch `ESP32 Dev Module`, biên dịch và nạp chương trình qua cổng USB.
5. Mở Serial Monitor tốc độ `115200` baud khi hộp ở trạng thái chờ nếu cần căn nhanh chốt servo bằng các lệnh `+20`, `-20`, `L 300`, `O 300` hoặc đặt nhanh thời gian kiểm thử bằng `t 10s`.

### 10.2. Triển khai Node-RED Dashboard

1. Cài đặt Node-RED và gói `node-red-dashboard`.
2. Mở trình soạn thảo Node-RED tại `http://localhost:1880`, chọn **Import** và nạp file `nodered/flow.json`.
3. Kiểm tra cấu hình node kết nối MQTT trỏ tới `broker.emqx.io` cổng `1883` và trùng bộ topic `pomo_box_01/*`, sau đó bấm **Deploy**.
4. Mở trình duyệt truy cập `http://localhost:1880/ui` để sử dụng Dashboard.

---

## 11. Kiểm Thử Thực Tế

### 11.1. Kịch Bản 

| Mã | Kịch bản kiểm thử | Thao tác thực hiện | Kết quả đạt được | Đánh&nbsp;giá |
| :--- | :--- | :--- | :--- | :---: |
| **TC&#8209;01** | Chặn khóa khi thiếu điện thoại | Đóng nắp hộp rỗng, bấm nút bắt đầu | Hộp bíp 2 lần, hiện cảnh báo đỏ `Chưa có điện thoại!`, không khóa chốt và đẩy cảnh báo `WARN` | Đạt |
| **TC&#8209;02** | Chặn khóa khi mở nắp | Đặt điện thoại vào hộp, để mở nắp và bấm nút | Hộp bíp 2 lần, hiện cảnh báo `Chưa đóng nắp hộp!`, không khóa chốt và đồng bộ lên Dashboard | Đạt |
| **TC&#8209;03** | Hoàn thành chuẩn 0 lỗi | Đặt máy, đóng nắp, chạy hết phiên | Chốt tự khóa rồi tự mở khi về `00:00:00`, bíp 3 lần, màn hình báo `HOÀN THÀNH XUẤT SẮC!` | Đạt |
| **TC&#8209;04** | Báo động cậy nắp | Đang chạy thì mở nắp hộp rồi đóng lại | Đồng hồ đóng băng ngay sau <code>250&nbsp;ms</code>, còi hú, báo `LID_OPEN`, đóng nắp kín đủ <code>800&nbsp;ms</code> sẽ đếm tiếp | Đạt |
| **TC&#8209;05** | Báo động lấy máy & đóng nắp rỗng | Mở nắp rút điện thoại, thử đóng nắp rỗng rồi mới trả máy lại | Chuyển liên tiếp `LID_OPEN` → `LID_AND_PHONE` → `NO_PHONE`, giữ còi hú và đóng băng đồng hồ cho tới khi đủ cả máy và nắp; hết giờ báo `HOÀN THÀNH (CÓ LỖI)` | Đạt |
| **TC&#8209;06** | Hủy phiên sớm bằng nút cứng | Đang chạy, nhấn giữ nút vật lý 3 giây | Hiện thanh tiến trình hủy màu đỏ, đủ 3 giây mở chốt, bíp dài <code>750&nbsp;ms</code> và ghi nhận `FAILED` | Đạt |
| **TC&#8209;07** | Điều khiển từ xa qua Dashboard | Đổi thời gian, bấm bắt đầu và hủy phiên trực tiếp trên web | ESP32 nhận lệnh qua `pomo_box_01/cmd`, phản hồi tức thời trên `GMT130-V1.0` và cập nhật bảng lịch sử | Đạt |

### 11.2. Một số hình ảnh giao diện Node-RED Dashboard thực tế

| Tổng quan / Đang tập trung | Hoàn thành xuất sắc (TC&#8209;03) |
| :---: | :---: |
| <img src="docs/images/dashboard.png" width="400" alt="Giao diện Node-RED Dashboard tổng quan" /> | <img src="docs/images/dashboard-success.png" width="400" alt="Giao diện hoàn thành xuất sắc" /> |
| **Cảnh báo gian lận (TC&#8209;04 / TC&#8209;05)** | **Hủy phiên sớm (TC&#8209;06)** |
| <img src="docs/images/dashboard-tamper.png" width="400" alt="Giao diện cảnh báo gian lận" /> | <img src="docs/images/dashboard-failed.png" width="400" alt="Giao diện hủy phiên sớm" /> |

---

## 12. Thông Số Kỹ Thuật Chính

| Thông số | Giá trị thực tế | Ghi chú |
| :--- | :--- | :--- |
| Chu kỳ đo cảm biến HC-SR04 | <code>100&nbsp;ms</code> | Lọc trung vị 5 mẫu gần nhất |
| Ngưỡng nhận diện điện thoại | `0.5 cm` đến dưới `13.8 cm` | Đo với đáy hộp rỗng `14.5 cm` |
| Thời gian giữ nút hủy phiên | <code>3000&nbsp;ms</code> | Bắt đầu vẽ thanh tiến trình sau <code>300&nbsp;ms</code> |
| Ngưỡng chống nhiễu báo động | <code>250&nbsp;ms</code> / <code>700&nbsp;ms</code> / <code>400&nbsp;ms</code> | Tương ứng mở nắp, mất máy lúc chạy, rút máy lúc mở nắp |
| Thời gian xác nhận phục hồi | <code>800&nbsp;ms</code> | Đủ cả nắp đóng và điện thoại mới tắt báo động |
| Chu kỳ đồng bộ trạng thái MQTT | <code>1000&nbsp;ms</code> | Kèm gửi tức thời mỗi khi có sự kiện hoặc đổi trạng thái |
| Thời gian hiển thị màn kết quả | <code>10000&nbsp;ms</code> | Tự quay về màn chờ hoặc bấm nút để về ngay |

---
## 13. Hoạt động thực tế

- **Video minh họa hoạt động:** *https://drive.google.com/drive/u/1/folders/1rhRuUBqsJ9-9mixpIEoSOtSJJHyyc650*
 
## 14. Hướng Phát Triển Mở Rộng

- Bổ sung pin sạc Li-ion kèm mạch sạc và đo dung lượng pin hiển thị ngay trên thanh trạng thái để hộp hoạt động di động không phụ thuộc dây USB.
- Chuyển kết nối MQTT sang cổng bảo mật TLS 8883 có xác thực tài khoản riêng và bổ sung cổng cấu hình Wi-Fi động thay vì nạp cứng trong mã nguồn.
- Lưu trữ lịch sử tập trung dài hạn vào cơ sở dữ liệu kết hợp thống kê biểu đồ theo ngày và tuần trên Dashboard để phụ huynh dễ theo dõi tiến độ học tập dài ngày.
- Thay cảm biến hồng ngoại MH-B bằng công tắc hành trình cơ học hoặc công tắc từ để miễn nhiễm hoàn toàn với ánh sáng mạnh từ môi trường ngoài.

## 15. Tài Liệu Tham Khảo

1. **Espressif Systems** — Kho mã nguồn và tài liệu lập trình ESP32 trên nền tảng Arduino: [Arduino Core for ESP32](https://github.com/espressif/arduino-esp32)
2. **PlatformIO** — Tài liệu hướng dẫn cấu hình môi trường, quản lý thư viện và biên dịch firmware nhúng: [PlatformIO Documentation](https://docs.platformio.org/)
3. **Adafruit Industries** — Thư viện điều khiển màn hình màu IPS ST7789 giao tiếp SPI: [Adafruit ST7735 & ST7789 Library](https://github.com/adafruit/Adafruit-ST7735-Library)
4. **Olikraus** — Thư viện mở rộng hỗ trợ hiển thị font chữ tiếng Việt UTF-8 trên màn hình TFT: [U8g2 for Adafruit GFX](https://github.com/olikraus/U8g2_for_Adafruit_GFX)
5. **Nick O'Leary** — Thư viện kết nối và truyền nhận bản tin giao thức MQTT cho vi điều khiển: [PubSubClient](https://github.com/knolleary/pubsubclient)
6. **Benoît Blanchon** — Tài liệu và thư viện đóng gói, phân tích chuỗi JSON trên hệ thống nhúng: [ArduinoJson](https://arduinojson.org/)
7. **OpenJS Foundation** — Nền tảng luồng xử lý IoT và gói giao diện điều khiển web thời gian thực: [Node-RED](https://nodered.org/) & [Node-RED Dashboard](https://github.com/node-red/node-red-dashboard)
