#include <Arduino.h>
#include <WiFi.h>
#include <PubSubClient.h>
#include <ArduinoJson.h>
#include <SPI.h>
#include <Adafruit_GFX.h>
#include <Adafruit_ST7789.h>
#include <U8g2_for_Adafruit_GFX.h>

// ================= CẤU HÌNH CẦN ĐIỀN TRƯỚC KHI UPLOAD =================
const char* WIFI_SSID    = "TP-LINK_EBD178";
const char* WIFI_PASS    = "06686505";

const char* MQTT_BROKER  = "broker.emqx.io";
const int   MQTT_PORT    = 1883;

const char* TOPIC_STATUS = "pomo_box_01/status";
const char* TOPIC_ALERT  = "pomo_box_01/alert";
const char* TOPIC_CMD    = "pomo_box_01/cmd";

// Thời lượng Pomodoro mặc định (tính bằng GIÂY: 25*60 = 00:25:00)
unsigned long pomodoroTotalSec = 25UL * 60UL;

// Ngưỡng nhận điện thoại HC-SR04 (đáy hộp rỗng = 14.5 cm -> < 13.8 cm là CÓ ĐIỆN THOẠI)
const float PHONE_DIST_MIN_CM = 0.5f;
const float PHONE_DIST_MAX_CM = 13.8f;

// Thông số Servo SG90 360° (mặc định ban đầu đang ở vị trí MỞ)
const uint32_t PULSE_LOCK_US  = 1000; // Chiều MỞ -> KHÓA (-)
const uint32_t PULSE_OPEN_US  = 2000; // Chiều KHÓA -> MỞ (+)
uint32_t       stopPulseUs    = 1500; // Xung phanh dừng
unsigned long  lockSpinMs     = 300;  // Đổi theo số L (ms) bạn đã căn
unsigned long  openSpinMs     = 300;  // Đổi theo số O (ms) bạn đã căn
const int      BRAKE_PULSES   = 4;    // 4 xung phanh = 80ms rồi cắt về 0V
// ======================================================================

#define TFT_CS     -1
#define TFT_DC     21
#define TFT_RST    4
#define TRIG_PIN   5
#define ECHO_PIN   19
#define SERVO_PIN  13
#define IR_PIN     26
#define BUZZER_PIN 25
#define BTN_PIN    14
#define LED_PIN    2

const bool BUZZER_ACTIVE_LOW = true;

const unsigned long DEBOUNCE_MS         = 40;
const unsigned long HOLD_CANCEL_MS      = 3000;
const unsigned long RESULT_SHOW_MS      = 10000;
const unsigned long TAMPER_DEBOUNCE     = 250;  // Lọc nhiễu mở nắp (ms)
const unsigned long PHONE_LOST_DEBOUNCE = 700;  // Lọc nhiễu mất máy khi đang chạy (ms)
const unsigned long PHONE_TAKE_DEBOUNCE = 400;  // Lọc nhiễu lấy máy khi đang mở nắp (ms)
const unsigned long RECOVER_DEBOUNCE    = 800;  // Cần đủ cả nắp + máy ổn định mới tắt còi (ms)

#define COLOR_DARKGREY 0x39E7
#define COLOR_ORANGE   0xFD20

enum BoxState {
  STATE_IDLE,
  STATE_RUNNING,
  STATE_TAMPER,
  STATE_SUCCESS,
  STATE_FAILED
};

enum TamperReason {
  REASON_NONE,
  REASON_LID_OPEN,
  REASON_NO_PHONE,
  REASON_LID_AND_PHONE
};

Adafruit_ST7789 tft = Adafruit_ST7789(TFT_CS, TFT_DC, TFT_RST);
U8G2_FOR_ADAFRUIT_GFX u8g2;
WiFiClient espClient;
PubSubClient mqtt(espClient);

// --- BỘ LỌC TRUNG VỊ 5 MẪU HC-SR04 ---
const int BUF_SIZE = 5;
float distBuf[BUF_SIZE] = {-1, -1, -1, -1, -1};
int   distIdx           = 0;
unsigned long lastPingMs = 0;

// --- BIẾN TRẠNG THÁI ---
BoxState currentState        = STATE_IDLE;
unsigned long totalSeconds   = 25UL * 60UL;
unsigned long remainSeconds  = 25UL * 60UL;
unsigned long lastTickMs     = 0;
unsigned long stateEnterMs   = 0;

bool  servoLocked            = false;
bool  phoneDetected          = false;
bool  lidClosed              = false;
float lastDistCm             = -1.0f;

unsigned int tamperCount          = 0;
unsigned int phoneTakenCount      = 0;
TamperReason currentTamperReason  = REASON_NONE;
bool         phoneTakenInEpisode  = false;

unsigned long lidOpenSinceMs      = 0;
unsigned long phoneLostSinceMs    = 0;
unsigned long recoverSinceMs      = 0;

int  lastBtnReading          = HIGH;
int  btnState                = HIGH;
unsigned long lastDebounceMs = 0;
unsigned long btnPressStart  = 0;
bool holdCancelTriggered     = false;
bool showingHoldBar          = false;
int  lastHoldBarStep         = -1;

enum BuzzerMode { BUZZ_IDLE, BUZZ_PATTERN, BUZZ_ALARM };
BuzzerMode buzzMode          = BUZZ_IDLE;
int  buzzRemainCount         = 0;
bool buzzIsOn                = false;
unsigned long buzzOnMs       = 0;
unsigned long buzzOffMs      = 0;
unsigned long buzzLastToggle = 0;

bool alertBlinkPhase         = false;
unsigned long lastAlertBlink = 0;

unsigned long lastUiSensorMs = 0;
unsigned long lastMqttPubMs  = 0;
unsigned long lastNetRetryMs = 0;
unsigned long warnBannerEnd  = 0;

bool prevWifiOk              = false;
bool prevMqttOk              = false;
bool prevPhone               = false;
bool prevLid                 = false;
int  prevDistTenths          = -999;
unsigned long prevRemainSec  = 99999999UL;

// ================= HÀM VẼ CHỮ TIẾNG VIỆT =================
void drawVN(int x, int baselineY, uint16_t color, const char* text) {
  u8g2.setForegroundColor(color);
  u8g2.setCursor(x, baselineY);
  u8g2.print(text);
}

void drawVNCentered(int baselineY, uint16_t color, const char* text) {
  int16_t w = u8g2.getUTF8Width(text);
  int x = (240 - w) / 2;
  if (x < 2) x = 2;
  drawVN(x, baselineY, color, text);
}

// ================= ĐIỀU KHIỂN SERVO 360° =================
void emitExactFrame(uint32_t pulseUs) {
  unsigned long frameStart = micros();
  digitalWrite(SERVO_PIN, HIGH);
  delayMicroseconds(pulseUs);
  digitalWrite(SERVO_PIN, LOW);

  delay(15);
  while ((long)(micros() - frameStart) < 20000L) {
    // Đủ đúng chu kỳ 50Hz
  }
}

void spinServoExact(uint32_t pulseUs, unsigned long durationMs) {
  int pulses = (int)((durationMs + 19) / 20);
  if (pulses < 1) pulses = 1;

  for (int i = 0; i < pulses; i++) emitExactFrame(pulseUs);
  for (int i = 0; i < BRAKE_PULSES; i++) emitExactFrame(stopPulseUs);
  digitalWrite(SERVO_PIN, LOW);
}

void setLock(bool lock) {
  if (servoLocked == lock) return;
  servoLocked = lock;
  if (lock) {
    spinServoExact(PULSE_LOCK_US, lockSpinMs);
  } else {
    spinServoExact(PULSE_OPEN_US, openSpinMs);
  }
}

// ================= CẢM BIẾN & BUZZER =================
void setBuzzerPin(bool on) {
  buzzIsOn = on;
  digitalWrite(BUZZER_PIN, on ? (BUZZER_ACTIVE_LOW ? LOW : HIGH)
                              : (BUZZER_ACTIVE_LOW ? HIGH : LOW));
}

void stopBuzzer() {
  buzzMode = BUZZ_IDLE;
  buzzRemainCount = 0;
  setBuzzerPin(false);
}

void playBeepPattern(int count, unsigned long onMs, unsigned long offMs) {
  buzzMode = BUZZ_PATTERN;
  buzzRemainCount = count;
  buzzOnMs = onMs;
  buzzOffMs = offMs;
  buzzLastToggle = millis();
  setBuzzerPin(true);
}

void startAlarmBuzzer() {
  buzzMode = BUZZ_ALARM;
  buzzOnMs = 250;
  buzzOffMs = 150;
  buzzLastToggle = millis();
  setBuzzerPin(true);
}

void updateBuzzer() {
  if (buzzMode == BUZZ_IDLE) return;
  unsigned long now = millis();

  if (buzzMode == BUZZ_ALARM) {
    unsigned long wait = buzzIsOn ? buzzOnMs : buzzOffMs;
    if ((long)(now - buzzLastToggle) >= (long)wait) {
      buzzLastToggle = now;
      setBuzzerPin(!buzzIsOn);
    }
    return;
  }

  if (buzzIsOn) {
    if ((long)(now - buzzLastToggle) >= (long)buzzOnMs) {
      setBuzzerPin(false);
      buzzLastToggle = now;
      buzzRemainCount--;
      if (buzzRemainCount <= 0) buzzMode = BUZZ_IDLE;
    }
  } else {
    if ((long)(now - buzzLastToggle) >= (long)buzzOffMs) {
      setBuzzerPin(true);
      buzzLastToggle = now;
    }
  }
}

float pingOnceCm() {
  digitalWrite(TRIG_PIN, LOW);
  delayMicroseconds(2);
  digitalWrite(TRIG_PIN, HIGH);
  delayMicroseconds(10);
  digitalWrite(TRIG_PIN, LOW);

  long duration = pulseIn(ECHO_PIN, HIGH, 20000);
  if (duration == 0) return -1.0f;
  return (duration * 0.0343f) / 2.0f;
}

float getMedianDistanceCm() {
  float valid[BUF_SIZE];
  int count = 0;
  for (int i = 0; i < BUF_SIZE; i++) {
    if (distBuf[i] > 0.0f) valid[count++] = distBuf[i];
  }
  if (count == 0) return -1.0f;

  for (int i = 0; i < count - 1; i++) {
    for (int j = i + 1; j < count; j++) {
      if (valid[j] < valid[i]) {
        float tmp = valid[i];
        valid[i] = valid[j];
        valid[j] = tmp;
      }
    }
  }
  return valid[count / 2];
}

const char* stateToStr(BoxState st) {
  switch (st) {
    case STATE_IDLE:    return "IDLE";
    case STATE_RUNNING: return "RUNNING";
    case STATE_TAMPER:  return "TAMPER";
    case STATE_SUCCESS: return "SUCCESS";
    case STATE_FAILED:  return "FAILED";
    default:            return "UNKNOWN";
  }
}

const char* reasonToStr(TamperReason r) {
  switch (r) {
    case REASON_LID_OPEN:      return "LID_OPEN";
    case REASON_NO_PHONE:      return "NO_PHONE";
    case REASON_LID_AND_PHONE: return "LID_AND_PHONE";
    default:                   return "";
  }
}

// Định dạng chuẩn Giờ:Phút:Giây (HH:MM:SS)
void formatTimeStr(unsigned long sec, char* buf, size_t len) {
  unsigned long h = sec / 3600UL;
  unsigned long m = (sec % 3600UL) / 60UL;
  unsigned long s = sec % 60UL;
  snprintf(buf, len, "%02lu:%02lu:%02lu", h, m, s);
}

// ================= GIAO DIỆN MÀN HÌNH ST7789 =================
void drawTopBar(bool force) {
  bool wifiOk = (WiFi.status() == WL_CONNECTED);
  bool mqttOk = mqtt.connected();
  if (!force && wifiOk == prevWifiOk && mqttOk == prevMqttOk) return;
  prevWifiOk = wifiOk;
  prevMqttOk = mqttOk;

  tft.fillRect(0, 0, 240, 26, COLOR_DARKGREY);
  drawVN(8, 19, ST77XX_CYAN, "HỘP POMO");

  drawVN(178, 19, wifiOk ? ST77XX_GREEN : ST77XX_RED, "W");
  drawVN(188, 19, ST77XX_WHITE, "/");
  drawVN(198, 19, mqttOk ? ST77XX_GREEN : COLOR_ORANGE, "MQTT");
}

void drawCenterTime(unsigned long sec, uint16_t color, bool force) {
  if (!force && sec == prevRemainSec) return;
  prevRemainSec = sec;

  char timeBuf[12];
  formatTimeStr(sec, timeBuf, sizeof(timeBuf));

  tft.fillRect(10, 76, 220, 48, ST77XX_BLACK);
  tft.setTextSize(4); // 8 ký tự x 24px = 192px -> căn giữa đẹp trên màn 240px
  tft.setTextColor(color);
  tft.setCursor(24, 84);
  tft.print(timeBuf);
}

void drawProgressBar(unsigned long remain, unsigned long total, uint16_t barColor) {
  const int x = 16, y = 138, w = 208, h = 16;
  tft.drawRect(x, y, w, h, ST77XX_WHITE);
  tft.fillRect(x + 2, y + 2, w - 4, h - 4, ST77XX_BLACK);
  if (total == 0) return;

  unsigned long elapsed = (total > remain) ? (total - remain) : 0;
  int fillW = (int)((elapsed * (unsigned long)(w - 4)) / total);
  if (fillW > 0) tft.fillRect(x + 2, y + 2, fillW, h - 4, barColor);
}

void drawIdleSensors(bool force) {
  if (currentState != STATE_IDLE) return;
  int distTenths = (lastDistCm < 0) ? -1 : (int)round(lastDistCm * 10.0f);
  if (!force && phoneDetected == prevPhone && lidClosed == prevLid && distTenths == prevDistTenths) {
    return;
  }
  prevPhone      = phoneDetected;
  prevLid        = lidClosed;
  prevDistTenths = distTenths;

  if (warnBannerEnd == 0) {
    tft.fillRect(0, 30, 240, 34, ST77XX_BLACK);
    if (phoneDetected && lidClosed) {
      drawVNCentered(53, ST77XX_GREEN, "Sẵn sàng - Bấm nút");
    } else if (!phoneDetected) {
      drawVNCentered(53, ST77XX_YELLOW, "Bỏ điện thoại vào hộp");
    } else {
      drawVNCentered(53, COLOR_ORANGE, "Đóng nắp hộp lại");
    }
  }

  tft.fillRect(0, 146, 240, 94, ST77XX_BLACK);
  tft.drawFastHLine(0, 142, 240, COLOR_DARKGREY);

  drawVN(8, 170, ST77XX_WHITE, "Điện thoại: ");
  drawVN(104, 170, phoneDetected ? ST77XX_GREEN : ST77XX_RED,
         phoneDetected ? "CÓ" : "CHƯA");

  char distStr[16];
  if (lastDistCm < 0) snprintf(distStr, sizeof(distStr), "(--)");
  else snprintf(distStr, sizeof(distStr), "(%.1fcm)", lastDistCm);
  drawVN(phoneDetected ? 132 : 148, 170, ST77XX_CYAN, distStr);

  drawVN(8, 199, ST77XX_WHITE, "Nắp hộp   : ");
  drawVN(104, 199, lidClosed ? ST77XX_GREEN : ST77XX_RED,
         lidClosed ? "ĐÃ ĐÓNG" : "ĐANG MỞ");

  drawVN(8, 228, ST77XX_WHITE, "Khóa chốt : ");
  drawVN(104, 228, ST77XX_CYAN, "ĐANG MỞ");
}

void drawRunningFooter(bool holding, int percent) {
  tft.fillRect(0, 172, 240, 68, ST77XX_BLACK);

  if (holding) {
    drawVNCentered(196, ST77XX_RED, "Đang hủy phiên sớm...");
    int w = 200;
    int fillW = (w * percent) / 100;
    tft.drawRect(20, 210, w, 16, ST77XX_WHITE);
    tft.fillRect(22, 212, fillW > 4 ? fillW - 4 : 0, 12, ST77XX_RED);
  } else {
    drawVNCentered(196, ST77XX_CYAN, "Khóa chốt: ĐÃ KHÓA");
    drawVNCentered(224, COLOR_ORANGE, "Giữ nút 3s để hủy");
  }
}

void drawTamperBody() {
  tft.fillRect(0, 26, 240, 214, ST77XX_RED);
  tft.drawRect(12, 38, 216, 34, ST77XX_YELLOW);
  tft.drawRect(13, 39, 214, 32, ST77XX_YELLOW);

  if (currentTamperReason == REASON_LID_AND_PHONE) {
    drawVNCentered(61, ST77XX_WHITE, "MỞ NẮP & MẤT MÁY!");
    drawVNCentered(104, ST77XX_YELLOW, "Đồng hồ đã TẠM DỪNG!");
    drawVNCentered(134, ST77XX_WHITE, "Bỏ máy lại & đóng nắp");
    drawVNCentered(162, ST77XX_WHITE, "để tắt còi báo động!");
  } else if (currentTamperReason == REASON_NO_PHONE) {
    drawVNCentered(61, ST77XX_WHITE, "THIẾU ĐIỆN THOẠI!");
    drawVNCentered(104, ST77XX_YELLOW, "Đồng hồ đã TẠM DỪNG!");
    drawVNCentered(134, ST77XX_WHITE, "Hộp rỗng - không có máy!");
    drawVNCentered(162, ST77XX_WHITE, "Đặt máy lại để tắt còi");
  } else {
    drawVNCentered(61, ST77XX_WHITE, "CẢNH BÁO CẠY NẮP!");
    drawVNCentered(104, ST77XX_YELLOW, "Đồng hồ đã TẠM DỪNG!");
    drawVNCentered(134, ST77XX_WHITE, "Phát hiện mở nắp hộp!");
    drawVNCentered(162, ST77XX_WHITE, "Đóng nắp lại để tắt còi");
  }

  char timeBuf[12];
  formatTimeStr(remainSeconds, timeBuf, sizeof(timeBuf));
  char infoBuf[36];
  snprintf(infoBuf, sizeof(infoBuf), "Còn %s | Lỗi: %u", timeBuf, tamperCount);
  drawVNCentered(194, ST77XX_WHITE, infoBuf);
  drawVNCentered(222, ST77XX_YELLOW, "Giữ nút 3s để hủy phiên");
}

void drawFullStateScreen() {
  tft.fillScreen(ST77XX_BLACK);
  drawTopBar(true);
  prevRemainSec  = 99999999UL;
  prevDistTenths = -999;

  if (currentState == STATE_IDLE) {
    drawCenterTime(pomodoroTotalSec, ST77XX_WHITE, true);
    drawIdleSensors(true);

  } else if (currentState == STATE_RUNNING) {
    drawVNCentered(53, ST77XX_GREEN, "ĐANG TẬP TRUNG!");
    drawCenterTime(remainSeconds, ST77XX_WHITE, true);
    drawProgressBar(remainSeconds, totalSeconds, ST77XX_GREEN);
    drawRunningFooter(false, 0);

  } else if (currentState == STATE_TAMPER) {
    drawTamperBody();

  } else if (currentState == STATE_SUCCESS) {
    bool isPerfect = (tamperCount == 0 && phoneTakenCount == 0);
    uint16_t borderCol = isPerfect ? ST77XX_GREEN : COLOR_ORANGE;
    tft.fillRect(0, 26, 240, 214, ST77XX_BLACK);
    tft.drawRect(4, 30, 232, 206, borderCol);
    tft.drawRect(5, 31, 230, 204, borderCol);

    if (isPerfect) {
      drawVNCentered(58, ST77XX_GREEN, "HOÀN THÀNH XUẤT SẮC!");
      drawCenterTime(0, ST77XX_GREEN, true);
      drawVNCentered(148, ST77XX_YELLOW, "Kỷ luật thép - 0 lỗi!");
      drawVNCentered(178, ST77XX_WHITE, "Đã mở khóa hộp");
      drawVNCentered(212, ST77XX_CYAN, "Bấm nút để tiếp tục");
    } else {
      drawVNCentered(58, ST77XX_YELLOW, "HOÀN THÀNH (CÓ LỖI)");
      drawCenterTime(0, COLOR_ORANGE, true);
      char vBuf[36];
      if (phoneTakenCount > 0) {
        snprintf(vBuf, sizeof(vBuf), "Lỗi: %u (lấy máy %u lần)", tamperCount, phoneTakenCount);
      } else {
        snprintf(vBuf, sizeof(vBuf), "Đã thử mở nắp %u lần!", tamperCount);
      }
      drawVNCentered(146, COLOR_ORANGE, vBuf);
      drawVNCentered(174, ST77XX_YELLOW, "Lần sau kiên trì hơn!");
      drawVNCentered(200, ST77XX_WHITE, "Đã mở khóa hộp");
      drawVNCentered(224, ST77XX_CYAN, "Bấm nút để tiếp tục");
    }

  } else if (currentState == STATE_FAILED) {
    tft.fillRect(0, 26, 240, 214, ST77XX_BLACK);
    tft.drawRect(4, 30, 232, 206, ST77XX_RED);
    tft.drawRect(5, 31, 230, 204, ST77XX_RED);

    drawVNCentered(68, ST77XX_RED, "THẤT BẠI!");
    drawVNCentered(118, ST77XX_YELLOW, "Đã hủy phiên sớm");
    drawVNCentered(158, ST77XX_WHITE, "Đã mở khóa hộp");
    drawVNCentered(208, ST77XX_CYAN, "Bấm nút để tiếp tục");
  }
}

void showCannotStartWarning() {
  tft.fillRect(0, 30, 240, 34, ST77XX_RED);
  if (!phoneDetected) {
    drawVNCentered(53, ST77XX_WHITE, "Chưa có điện thoại!");
  } else {
    drawVNCentered(53, ST77XX_WHITE, "Chưa đóng nắp hộp!");
  }
  warnBannerEnd = millis() + 1800;
}

// ================= MQTT & MÁY TRẠNG THÁI =================
void publishStatus() {
  if (!mqtt.connected()) return;

  JsonDocument doc;
  char timeBuf[12];
  unsigned long secToShow = (currentState == STATE_IDLE) ? pomodoroTotalSec : remainSeconds;
  formatTimeStr(secToShow, timeBuf, sizeof(timeBuf));

  doc["state"]         = stateToStr(currentState);
  doc["remain_sec"]    = secToShow;
  doc["remain_str"]    = timeBuf;
  doc["total_sec"]     = pomodoroTotalSec;
  doc["phone"]         = phoneDetected ? 1 : 0;
  doc["lid_closed"]    = lidClosed ? 1 : 0;
  doc["locked"]        = servoLocked ? 1 : 0;
  doc["tamper"]        = (currentState == STATE_TAMPER) ? 1 : 0;
  doc["tamper_count"]  = tamperCount;
  doc["phone_taken"]   = phoneTakenCount;
  doc["tamper_reason"] = (currentState == STATE_TAMPER) ? reasonToStr(currentTamperReason) : "";
  doc["dist_cm"]       = round(lastDistCm * 10.0) / 10.0;

  char out[450];
  serializeJson(doc, out, sizeof(out));
  mqtt.publish(TOPIC_STATUS, out);
}

void publishAlert(const char* eventName, const char* message, const char* reasonStr = "") {
  if (!mqtt.connected()) return;

  JsonDocument doc;
  char totalBuf[12];
  formatTimeStr(pomodoroTotalSec, totalBuf, sizeof(totalBuf));

  doc["event"]        = eventName;
  doc["msg"]          = message;
  doc["reason"]       = reasonStr;
  doc["remain_sec"]   = remainSeconds;
  doc["total_sec"]    = pomodoroTotalSec;
  doc["total_str"]    = totalBuf;
  doc["tamper_count"] = tamperCount;
  doc["phone_taken"]  = phoneTakenCount;
  doc["perfect"]      = (tamperCount == 0 && phoneTakenCount == 0) ? 1 : 0;

  char out[450];
  serializeJson(doc, out, sizeof(out));
  mqtt.publish(TOPIC_ALERT, out);
}

void enterIdle() {
  currentState        = STATE_IDLE;
  currentTamperReason = REASON_NONE;
  phoneTakenInEpisode = false;
  stopBuzzer();
  digitalWrite(LED_PIN, LOW);
  drawFullStateScreen();
  setLock(false);
  stateEnterMs = millis();
  publishStatus();
  Serial.println("[STATE] -> IDLE");
}

bool tryStartPomodoro() {
  if (currentState != STATE_IDLE) {
    publishAlert("WARN", "Hộp đang chạy hoặc chưa về màn hình chờ!");
    return false;
  }

  lidClosed = (digitalRead(IR_PIN) == LOW);
  if (!phoneDetected || !lidClosed) {
    playBeepPattern(2, 120, 100);
    showCannotStartWarning();
    const char* errMsg = !phoneDetected
      ? "Không thể khóa: Chưa bỏ điện thoại vào hộp!"
      : "Không thể khóa: Nắp hộp đang mở, hãy đóng nắp lại!";
    publishAlert("WARN", errMsg);
    Serial.println(errMsg);
    return false;
  }

  currentState        = STATE_RUNNING;
  totalSeconds        = pomodoroTotalSec;
  remainSeconds       = totalSeconds;
  tamperCount         = 0;
  phoneTakenCount     = 0;
  currentTamperReason = REASON_NONE;
  phoneTakenInEpisode = false;
  lidOpenSinceMs      = 0;
  phoneLostSinceMs    = 0;
  recoverSinceMs      = 0;

  digitalWrite(LED_PIN, LOW);
  drawFullStateScreen();
  setLock(true);
  playBeepPattern(1, 150, 0);

  lastTickMs   = millis();
  stateEnterMs = lastTickMs;

  publishStatus();
  publishAlert("START", "Bắt đầu phiên Pomodoro!");
  Serial.println("[STATE] -> RUNNING (DA KHOA)");
  return true;
}

void triggerTamper(TamperReason reason) {
  currentState        = STATE_TAMPER;
  currentTamperReason = reason;
  recoverSinceMs      = 0;
  phoneLostSinceMs    = 0;
  tamperCount++;

  bool missingPhone = (reason == REASON_LID_AND_PHONE || reason == REASON_NO_PHONE);
  phoneTakenInEpisode = missingPhone;
  if (missingPhone) {
    phoneTakenCount++;
  }

  startAlarmBuzzer();
  alertBlinkPhase = true;
  lastAlertBlink  = millis();
  digitalWrite(LED_PIN, HIGH);
  drawFullStateScreen();
  stateEnterMs = millis();

  publishStatus();
  if (reason == REASON_LID_AND_PHONE) {
    publishAlert("PHONE_TAKEN", "BÁO ĐỘNG: Mở nắp và lấy điện thoại khỏi hộp! Đồng hồ đã tạm dừng.", "LID_AND_PHONE");
  } else if (reason == REASON_NO_PHONE) {
    publishAlert("TAMPER", "BÁO ĐỘNG: Không phát hiện điện thoại trong hộp! Đồng hồ đã tạm dừng.", "NO_PHONE");
  } else {
    publishAlert("TAMPER", "CẢNH BÁO: Phát hiện cạy/mở nắp hộp! Đồng hồ đã tạm dừng.", "LID_OPEN");
  }
}

void resumeFromTamper() {
  currentState        = STATE_RUNNING;
  currentTamperReason = REASON_NONE;
  phoneTakenInEpisode = false;
  lidOpenSinceMs      = 0;
  phoneLostSinceMs    = 0;
  recoverSinceMs      = 0;

  stopBuzzer();
  digitalWrite(LED_PIN, LOW);
  drawFullStateScreen();
  lastTickMs = millis(); // Khôi phục đếm tiếp đúng từ giây đang dừng

  publishStatus();
  publishAlert("TAMPER_CLEARED", "Điện thoại đã ở trong hộp và nắp đã đóng kín - Tiếp tục đếm ngược!");
}

void triggerSuccess() {
  currentState        = STATE_SUCCESS;
  currentTamperReason = REASON_NONE;
  remainSeconds       = 0;

  stopBuzzer();
  digitalWrite(LED_PIN, LOW);
  drawFullStateScreen();
  setLock(false);

  if (tamperCount == 0 && phoneTakenCount == 0) {
    playBeepPattern(3, 180, 120);
  } else {
    playBeepPattern(2, 220, 160);
  }
  stateEnterMs = millis();

  publishStatus();
  if (tamperCount == 0 && phoneTakenCount == 0) {
    publishAlert("SUCCESS", "Hoàn thành xuất sắc! Không vi phạm lần nào - Hộp đã mở khóa.");
  } else {
    publishAlert("SUCCESS", "Hoàn thành phiên nhưng có vi phạm trong lúc tập trung - Lần sau kiên trì hơn nhé!");
  }
}

void triggerFail(const char* reasonMsg) {
  currentState        = STATE_FAILED;
  currentTamperReason = REASON_NONE;

  stopBuzzer();
  digitalWrite(LED_PIN, LOW);
  drawFullStateScreen();
  setLock(false);
  playBeepPattern(1, 750, 0);
  stateEnterMs = millis();

  publishStatus();
  publishAlert("FAILED", reasonMsg);
}

unsigned long parseDurationSec(JsonDocument& doc, unsigned long fallbackSec) {
  if (doc["total_sec"].is<long>()) {
    long s = doc["total_sec"].as<long>();
    if (s >= 5 && s <= 359999L) return (unsigned long)s;
  }
  if (doc["hours"].is<int>() || doc["minutes"].is<int>() || doc["seconds"].is<int>()) {
    long h = doc["hours"] | 0;
    long m = doc["minutes"] | 0;
    long s = doc["seconds"] | 0;
    long sum = h * 3600L + m * 60L + s;
    if (sum >= 5 && sum <= 359999L) return (unsigned long)sum;
  }
  return fallbackSec;
}

void mqttCallback(char* topic, byte* payload, unsigned int length) {
  JsonDocument doc;
  if (deserializeJson(doc, payload, length)) return;

  const char* cmd = doc["cmd"] | "";
  if (strcmp(cmd, "SET_TIME") == 0) {
    pomodoroTotalSec = parseDurationSec(doc, pomodoroTotalSec);
    if (currentState == STATE_IDLE) {
      drawCenterTime(pomodoroTotalSec, ST77XX_WHITE, true);
    }
    publishStatus();
  } else if (strcmp(cmd, "START") == 0) {
    pomodoroTotalSec = parseDurationSec(doc, pomodoroTotalSec);
    tryStartPomodoro();
  } else if (strcmp(cmd, "ABORT") == 0) {
    if (currentState == STATE_RUNNING || currentState == STATE_TAMPER) {
      triggerFail("Hủy phiên sớm từ giao diện Web/MQTT");
    }
  } else if (strcmp(cmd, "RESET") == 0) {
    if (currentState == STATE_SUCCESS || currentState == STATE_FAILED) {
      enterIdle();
    }
  }
}

void handleNetwork() {
  unsigned long now = millis();
  if (WiFi.status() != WL_CONNECTED) {
    if ((long)(now - lastNetRetryMs) >= 5000) {
      lastNetRetryMs = now;
      WiFi.begin(WIFI_SSID, WIFI_PASS);
    }
    drawTopBar(false);
    return;
  }

  if (!mqtt.connected()) {
    if ((long)(now - lastNetRetryMs) >= 5000) {
      lastNetRetryMs = now;
      String clientId = "ESP32_PomoBox_" + String((uint32_t)ESP.getEfuseMac(), HEX);
      if (mqtt.connect(clientId.c_str())) {
        mqtt.subscribe(TOPIC_CMD);
        publishStatus();
      }
    }
  } else {
    mqtt.loop();
  }

  drawTopBar(false);
}

// Chỉnh nhanh qua Serial khi đang ở IDLE: +20/-20, L <ms>, O <ms>, t 20s hoặc t 1
void handleSerialInIdle() {
  if (!Serial.available()) return;
  String cmd = Serial.readStringUntil('\n');
  cmd.trim();
  if (cmd.length() == 0 || currentState != STATE_IDLE) return;

  if (cmd.startsWith("+") || cmd.startsWith("-")) {
    bool isOpenDir = cmd.startsWith("+");
    long ms = cmd.substring(1).toInt();
    if (ms >= 10 && ms <= 2000) {
      spinServoExact(isOpenDir ? PULSE_OPEN_US : PULSE_LOCK_US, (unsigned long)ms);
    }
  } else if ((cmd.startsWith("l ") || cmd.startsWith("L ")) && cmd.length() > 2) {
    long ms = cmd.substring(2).toInt();
    if (ms >= 20 && ms <= 2000) lockSpinMs = (unsigned long)ms;
  } else if ((cmd.startsWith("o ") || cmd.startsWith("O ")) && cmd.length() > 2) {
    long ms = cmd.substring(2).toInt();
    if (ms >= 20 && ms <= 2000) openSpinMs = (unsigned long)ms;
  } else if ((cmd.startsWith("t ") || cmd.startsWith("T ")) && cmd.length() > 2) {
    String val = cmd.substring(2);
    val.trim();
    long sec = val.endsWith("s") || val.endsWith("S") ? val.toInt() : val.toInt() * 60L;
    if (sec >= 5 && sec <= 359999L) {
      pomodoroTotalSec = (unsigned long)sec;
      drawCenterTime(pomodoroTotalSec, ST77XX_WHITE, true);
      publishStatus();
    }
  }
}

void handleButton() {
  unsigned long now = millis();
  int reading = digitalRead(BTN_PIN);
  if (reading != lastBtnReading) {
    lastDebounceMs = now;
    lastBtnReading = reading;
  }

  if ((long)(now - lastDebounceMs) >= (long)DEBOUNCE_MS && reading != btnState) {
    btnState = reading;

    if (btnState == LOW) {
      btnPressStart       = now;
      holdCancelTriggered = false;
      showingHoldBar      = false;
      lastHoldBarStep     = -1;
    } else {
      if (showingHoldBar && currentState == STATE_RUNNING) {
        drawRunningFooter(false, 0);
      }
      showingHoldBar = false;

      if (!holdCancelTriggered) {
        if (currentState == STATE_IDLE) {
          tryStartPomodoro();
        } else if (currentState == STATE_SUCCESS || currentState == STATE_FAILED) {
          enterIdle();
        }
      }
    }
  }

  if (btnState == LOW && !holdCancelTriggered &&
      (currentState == STATE_RUNNING || currentState == STATE_TAMPER)) {
    unsigned long heldMs = millis() - btnPressStart;

    if (currentState == STATE_RUNNING && heldMs >= 300) {
      showingHoldBar = true;
      int pct = (int)((heldMs * 100UL) / HOLD_CANCEL_MS);
      if (pct > 100) pct = 100;
      if (pct / 5 != lastHoldBarStep) {
        lastHoldBarStep = pct / 5;
        drawRunningFooter(true, pct);
      }
    }

    if (heldMs >= HOLD_CANCEL_MS) {
      holdCancelTriggered = true;
      showingHoldBar      = false;
      triggerFail("Người dùng giữ nút hủy phiên sớm");
    }
  }
}

// ================= SETUP & LOOP =================
void setup() {
  pinMode(SERVO_PIN, OUTPUT);
  digitalWrite(SERVO_PIN, LOW);
  servoLocked = false;

  Serial.begin(115200);

  tft.init(240, 240, SPI_MODE3);
  tft.setRotation(2);
  u8g2.begin(tft);
  u8g2.setFontMode(1);
  u8g2.setFontDirection(0);
  u8g2.setFont(u8g2_font_unifont_t_vietnamese2);

  pinMode(TRIG_PIN, OUTPUT);
  pinMode(ECHO_PIN, INPUT);
  pinMode(IR_PIN, INPUT_PULLUP);
  pinMode(BTN_PIN, INPUT_PULLUP);
  btnState       = digitalRead(BTN_PIN);
  lastBtnReading = btnState;

  pinMode(LED_PIN, OUTPUT);
  digitalWrite(LED_PIN, LOW);

  pinMode(BUZZER_PIN, OUTPUT);
  setBuzzerPin(false);

  for (int i = 0; i < BUF_SIZE; i++) {
    distBuf[i] = pingOnceCm();
    delay(35);
  }
  lastDistCm    = getMedianDistanceCm();
  phoneDetected = (lastDistCm >= PHONE_DIST_MIN_CM && lastDistCm < PHONE_DIST_MAX_CM);
  lidClosed     = (digitalRead(IR_PIN) == LOW);

  WiFi.mode(WIFI_STA);
  WiFi.setTxPower(WIFI_POWER_11dBm);
  WiFi.begin(WIFI_SSID, WIFI_PASS);
  mqtt.setServer(MQTT_BROKER, MQTT_PORT);
  mqtt.setBufferSize(768);
  mqtt.setCallback(mqttCallback);

  playBeepPattern(1, 100, 0);
  enterIdle();
}

void loop() {
  updateBuzzer();
  handleButton();
  handleNetwork();
  handleSerialInIdle();

  unsigned long sensorNow = millis();
  if ((long)(sensorNow - lastPingMs) >= 100) {
    lastPingMs = sensorNow;
    distBuf[distIdx] = pingOnceCm();
    distIdx = (distIdx + 1) % BUF_SIZE;
    lastDistCm = getMedianDistanceCm();
    phoneDetected = (lastDistCm >= PHONE_DIST_MIN_CM && lastDistCm < PHONE_DIST_MAX_CM);
  }

  bool rawLidClosed = (digitalRead(IR_PIN) == LOW);
  lidClosed = rawLidClosed;

  if (currentState == STATE_IDLE && (long)(sensorNow - lastUiSensorMs) >= 250) {
    lastUiSensorMs = sensorNow;
    if (warnBannerEnd > 0 && (long)(sensorNow - warnBannerEnd) >= 0) {
      warnBannerEnd = 0;
      drawIdleSensors(true);
    } else {
      drawIdleSensors(false);
    }
  }

  unsigned long stateNow = millis();
  switch (currentState) {
    case STATE_IDLE:
      break;

    case STATE_RUNNING:
      // 1. Kiểm tra cạy nắp
      if (!rawLidClosed) {
        if (lidOpenSinceMs == 0) lidOpenSinceMs = stateNow;
        if ((long)(stateNow - lidOpenSinceMs) >= (long)TAMPER_DEBOUNCE) {
          triggerTamper(phoneDetected ? REASON_LID_OPEN : REASON_LID_AND_PHONE);
          break;
        }
      } else {
        lidOpenSinceMs = 0;
      }

      // 2. Luôn kiểm tra điện thoại trong hộp kể cả khi nắp đang báo đóng
      if (!phoneDetected) {
        if (phoneLostSinceMs == 0) phoneLostSinceMs = stateNow;
        if ((long)(stateNow - phoneLostSinceMs) >= (long)PHONE_LOST_DEBOUNCE) {
          triggerTamper(rawLidClosed ? REASON_NO_PHONE : REASON_LID_AND_PHONE);
          break;
        }
      } else {
        phoneLostSinceMs = 0;
      }

      // 3. Chỉ đếm ngược khi CẢ nắp đã đóng VÀ điện thoại còn trong hộp
      if ((long)(stateNow - lastTickMs) >= 1000) {
        lastTickMs += 1000;
        if ((long)(stateNow - lastTickMs) >= 2000) {
          lastTickMs = stateNow;
        }
        if (remainSeconds > 0) {
          remainSeconds--;
          drawCenterTime(remainSeconds, ST77XX_WHITE, false);
          drawProgressBar(remainSeconds, totalSeconds, ST77XX_GREEN);
        }
        if (remainSeconds == 0) {
          triggerSuccess();
        }
      }
      break;

    case STATE_TAMPER:
      // Giữ đồng hồ đóng băng, nhấp nháy khung cảnh báo & hú còi liên tục
      if ((long)(stateNow - lastAlertBlink) >= 180) {
        lastAlertBlink  = stateNow;
        alertBlinkPhase = !alertBlinkPhase;
        digitalWrite(LED_PIN, alertBlinkPhase ? HIGH : LOW);
        uint16_t borderColor = alertBlinkPhase ? ST77XX_YELLOW : ST77XX_RED;
        for (int i = 0; i < 5; i++) {
          tft.drawRect(i, 26 + i, 240 - 2 * i, 214 - 2 * i, borderColor);
        }
      }

      // Chỉ khôi phục về RUNNING khi ĐỒNG THỜI nắp đã đóng VÀ có điện thoại liên tục >= 800ms
      if (rawLidClosed && phoneDetected) {
        phoneLostSinceMs = 0;
        if (recoverSinceMs == 0) recoverSinceMs = stateNow;
        if ((long)(stateNow - recoverSinceMs) >= (long)RECOVER_DEBOUNCE) {
          resumeFromTamper();
          break;
        }
      } else {
        recoverSinceMs = 0;

        // Cập nhật lý do báo động theo thời gian thực nếu lấy máy hoặc đóng nắp rỗng
        if (!phoneDetected) {
          if (phoneLostSinceMs == 0) phoneLostSinceMs = stateNow;
          bool phoneMissingConfirmed =
            (currentTamperReason == REASON_LID_AND_PHONE || currentTamperReason == REASON_NO_PHONE) ||
            ((long)(stateNow - phoneLostSinceMs) >= (long)PHONE_TAKE_DEBOUNCE);

          if (phoneMissingConfirmed) {
            TamperReason newReason = rawLidClosed ? REASON_NO_PHONE : REASON_LID_AND_PHONE;
            bool newlyTaken = !phoneTakenInEpisode;

            if (newlyTaken) {
              phoneTakenInEpisode = true;
              phoneTakenCount++;
            }

            if (newlyTaken || newReason != currentTamperReason) {
              currentTamperReason = newReason;
              drawTamperBody();
              publishStatus();

              if (newReason == REASON_LID_AND_PHONE) {
                publishAlert("PHONE_TAKEN", "BÁO ĐỘNG: Đã lấy mất điện thoại khỏi hộp! Đồng hồ đang tạm dừng.", "LID_AND_PHONE");
              } else {
                publishAlert("TAMPER", "BÁO ĐỘNG: Đã đóng nắp nhưng không có điện thoại trong hộp!", "NO_PHONE");
              }
            }
          }
        } else {
          // Đã bỏ điện thoại lại vào hộp nhưng nắp vẫn đang mở
          phoneLostSinceMs = 0;
          if (!rawLidClosed && currentTamperReason != REASON_LID_OPEN) {
            currentTamperReason = REASON_LID_OPEN;
            drawTamperBody();
            publishStatus();
          }
        }
      }
      break;

    case STATE_SUCCESS:
    case STATE_FAILED:
      if ((long)(stateNow - stateEnterMs) >= (long)RESULT_SHOW_MS) {
        enterIdle();
      }
      break;
  }

  if ((long)(millis() - lastMqttPubMs) >= 1000) {
    lastMqttPubMs = millis();
    publishStatus();
  }
}