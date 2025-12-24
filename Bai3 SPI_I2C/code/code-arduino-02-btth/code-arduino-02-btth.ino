// --- 1. Thư viện ---
#include <Wire.h>
#include "RTClib.h"
#include "LiquidCrystal_I2C.h"
#include <EEPROM.h> // Thư viện EEPROM được thêm vào

// --- 2. Khai báo Đối tượng & Chân PIN ---
LiquidCrystal_I2C lcd(0x27, 16, 2); // Địa chỉ I2C
RTC_DS1307 rtc;

// Định nghĩa chân PIN
#define BTN_MODE_PIN 2
#define BTN_UP_PIN   3
#define BTN_DOWN_PIN 4
#define BTN_SET_PIN  5
#define BUZZER_PIN   6
#define LED_PIN      7

// Địa chỉ EEPROM
#define EEPROM_ALARM_HOUR_ADDR 0
#define EEPROM_ALARM_MIN_ADDR  1
#define EEPROM_ALARM_ON_ADDR   2

// Cấu hình thời gian
#define LONG_PRESS_TIME 2000  // Nhấn giữ 2 giây để Bật/Tắt báo thức
#define ALARM_DURATION  30000 // Báo thức kêu trong 30 giây

// --- 3. Biến trạng thái (Thay thế ENUM bằng CONST INT) ---

const int MODE_VIEW_TIME = 0;
const int MODE_SET_ALARM = 1;
const int MODE_SET_TIME = 2;

// Biến trạng thái hiện tại
int currentMode = MODE_VIEW_TIME; 

// Biến toàn cục
DateTime now;
int editStep = 0; // 0: Không chỉnh, 1: Giờ, 2: Phút, 3: Giây, ...

// Biến tạm để chỉnh sửa
byte tempHour, tempMinute, tempSecond;
byte tempDay, tempMonth;
uint16_t tempYear;
byte tempAlarmHour, tempAlarmMinute;

// Biến báo thức (Lưu trong EEPROM)
byte alarmHour, alarmMinute;
bool isAlarmOn;

// Biến xử lý Alarm và giao diện
bool isAlarmRinging = false;
unsigned long alarmStartTime = 0;
unsigned long lastBlinkTime = 0;
bool blinkState = true; 
unsigned long lastButtonCheck = 0;

// Biến xử lý nút nhấn MODE (Nhấn giữ)
unsigned long modePressStartTime = 0;
bool modeButtonHeld = false;
bool modeLongPressHandled = false; 


// --- 4. Hàm SETUP ---
void setup() {
  Serial.begin(9600);

  // Khởi tạo LCD
  lcd.init();
  lcd.backlight();
  lcd.print("He thong khoi dong");

  // Khởi tạo RTC (Kiểm tra và cài đặt nếu cần)
  if (!rtc.begin()) { while (1) { /* Lỗi RTC */ } }
  if (!rtc.isrunning()) { rtc.adjust(DateTime(F(__DATE__), F(__TIME__))); }

  // Cấu hình chân PIN
  pinMode(BTN_MODE_PIN, INPUT_PULLUP);
  pinMode(BTN_UP_PIN, INPUT_PULLUP);
  pinMode(BTN_DOWN_PIN, INPUT_PULLUP);
  pinMode(BTN_SET_PIN, INPUT_PULLUP);
  pinMode(BUZZER_PIN, OUTPUT);
  pinMode(LED_PIN, OUTPUT);
  digitalWrite(BUZZER_PIN, LOW);
  digitalWrite(LED_PIN, LOW);

  // Tải cài đặt báo thức từ EEPROM
  loadAlarmFromEEPROM();

  delay(1500);
  lcd.clear();
}

// --- 5. Hàm LOOP ---
void loop() {
  unsigned long currentMillis = millis();

  // 1. Đọc thời gian và xử lý Alarm/Nút nhấn
  now = rtc.now();
  handleAlarm(currentMillis);
  
  // Nút nhấn chỉ được xử lý nếu báo thức không reo
  if (!isAlarmRinging) {
    handleButtons(currentMillis);
  } else {
    // Nếu báo thức reo, nhấn bất kỳ nút nào để tắt
    if (digitalRead(BTN_MODE_PIN) == LOW || digitalRead(BTN_UP_PIN) == LOW ||
        digitalRead(BTN_DOWN_PIN) == LOW || digitalRead(BTN_SET_PIN) == LOW) {
      // Dùng millis để debounce khi tắt
      if (currentMillis - lastButtonCheck > 50) { 
          stopAlarm();
          lastButtonCheck = currentMillis;
      }
    }
  }

  // 2. Cập nhật Màn hình
  if (currentMillis - lastBlinkTime > 400) {
      blinkState = !blinkState;
      lastBlinkTime = currentMillis;
  }
  updateDisplay(currentMillis);
}

// ----------------------------------------------------------------------------------------------------------------------------------

// --- 6. Các Hàm Xử lý Nút nhấn ---

void handleButtons(unsigned long currentMillis) {
  // --- Xử lý nhấn giữ cho nút MODE (Bật/Tắt Alarm) ---
  bool modePressed = (digitalRead(BTN_MODE_PIN) == LOW);

  if (modePressed && !modeButtonHeld) {
    modePressStartTime = currentMillis;
    modeButtonHeld = true;
    modeLongPressHandled = false;
  } 
  else if (!modePressed && modeButtonHeld) {
    // Nhả nút
    if (currentMillis - modePressStartTime < LONG_PRESS_TIME) {
      // NHẤN NGẮN
      handleShortModePress();
    }
    modeButtonHeld = false; 
    modePressStartTime = 0;
  }
  else if (modePressed && modeButtonHeld) {
    // Vẫn đang nhấn giữ
    if (!modeLongPressHandled && currentMillis - modePressStartTime >= LONG_PRESS_TIME) {
      // NHẤN GIỮ
      handleLongModePress();
      modeLongPressHandled = true; 
    }
  }

  // --- Xử lý nhấn đơn giản cho UP/DOWN/SET (Chống dội 50ms) ---
  if (currentMillis - lastButtonCheck > 50) { 
    bool upPressed = (digitalRead(BTN_UP_PIN) == LOW);
    bool downPressed = (digitalRead(BTN_DOWN_PIN) == LOW);
    bool setPressed = (digitalRead(BTN_SET_PIN) == LOW);

    if (upPressed) { handleUpPress(); lastButtonCheck = currentMillis + 150; } 
    else if (downPressed) { handleDownPress(); lastButtonCheck = currentMillis + 150; } 
    else if (setPressed) { handleSetPress(); lastButtonCheck = currentMillis + 150; } 
    else { lastButtonCheck = currentMillis; }
  }
}

void handleShortModePress() {
  editStep = 0; 
  if (currentMode == MODE_VIEW_TIME) {
    currentMode = MODE_SET_ALARM;
    tempAlarmHour = alarmHour;
    tempAlarmMinute = alarmMinute;
    editStep = 1; // Chỉnh giờ báo thức
  } else if (currentMode == MODE_SET_ALARM) {
    currentMode = MODE_SET_TIME;
    tempHour = now.hour(); tempMinute = now.minute(); tempSecond = now.second();
    tempDay = now.day(); tempMonth = now.month(); tempYear = now.year();
    editStep = 1; // Chỉnh giờ thời gian thực
  } else if (currentMode == MODE_SET_TIME) {
    currentMode = MODE_VIEW_TIME;
  }
  lcd.clear(); 
}

void handleLongModePress() {
  if (currentMode == MODE_VIEW_TIME) { 
    isAlarmOn = !isAlarmOn;
    EEPROM.write(EEPROM_ALARM_ON_ADDR, isAlarmOn);
    
    lcd.clear();
    lcd.print("Bao thuc:");
    lcd.setCursor(0, 1);
    lcd.print(isAlarmOn ? "   Da BAT" : "   Da TAT");
    delay(1500); // Dùng delay ngắn cho UX thông báo là chấp nhận được
    lcd.clear();
  }
}

void handleUpPress() {
  if (currentMode == MODE_SET_ALARM) {
    if (editStep == 1) tempAlarmHour = (tempAlarmHour + 1) % 24;
    if (editStep == 2) tempAlarmMinute = (tempAlarmMinute + 1) % 60;
  } 
  else if (currentMode == MODE_SET_TIME) {
    if (editStep == 1) tempHour = (tempHour + 1) % 24;
    if (editStep == 2) tempMinute = (tempMinute + 1) % 60;
    if (editStep == 3) tempSecond = (tempSecond + 1) % 60;
    // ... Thêm logic chỉnh ngày/tháng/năm nếu muốn
  }
}

void handleDownPress() {
  if (currentMode == MODE_SET_ALARM) {
    if (editStep == 1) tempAlarmHour = (tempAlarmHour == 0) ? 23 : tempAlarmHour - 1;
    if (editStep == 2) tempAlarmMinute = (tempAlarmMinute == 0) ? 59 : tempAlarmMinute - 1;
  } 
  else if (currentMode == MODE_SET_TIME) {
    if (editStep == 1) tempHour = (tempHour == 0) ? 23 : tempHour - 1;
    if (editStep == 2) tempMinute = (tempMinute == 0) ? 59 : tempMinute - 1;
    if (editStep == 3) tempSecond = (tempSecond == 0) ? 59 : tempSecond - 1;
    // ... Thêm logic chỉnh ngày/tháng/năm nếu muốn
  }
}

void handleSetPress() {
  if (currentMode == MODE_SET_ALARM) {
    if (editStep == 1) {
      editStep = 2; // Giờ -> Phút
    } else if (editStep == 2) {
      // Lưu báo thức và thoát
      alarmHour = tempAlarmHour;
      alarmMinute = tempAlarmMinute;
      saveAlarmToEEPROM();
      
      editStep = 0; 
      currentMode = MODE_VIEW_TIME;
      lcd.clear();
      lcd.print("Bao thuc da luu!");
      delay(1000);
    }
  }
  else if (currentMode == MODE_SET_TIME) {
    editStep++; 
    // Giả sử chỉ chỉnh Giờ, Phút, Giây (3 bước)
    if (editStep > 3) { 
      // Lưu thời gian mới vào RTC và thoát
      rtc.adjust(DateTime(tempYear, tempMonth, tempDay, tempHour, tempMinute, tempSecond));
      
      editStep = 0; 
      currentMode = MODE_VIEW_TIME;
      lcd.clear();
      lcd.print("Thoi gian da luu!");
      delay(1000);
    }
  }
}

// ----------------------------------------------------------------------------------------------------------------------------------

// --- 7. Các Hàm Xử lý Logic ---

void loadAlarmFromEEPROM() {
  alarmHour = EEPROM.read(EEPROM_ALARM_HOUR_ADDR);
  alarmMinute = EEPROM.read(EEPROM_ALARM_MIN_ADDR);
  isAlarmOn = EEPROM.read(EEPROM_ALARM_ON_ADDR);

  // Đảm bảo giá trị khởi tạo hợp lệ (tránh rác)
  if (alarmHour > 23 || alarmMinute > 59) { alarmHour = 6; alarmMinute = 0; }
  if (isAlarmOn > 1) { isAlarmOn = false; }
}

void saveAlarmToEEPROM() {
  EEPROM.write(EEPROM_ALARM_HOUR_ADDR, alarmHour);
  EEPROM.write(EEPROM_ALARM_MIN_ADDR, alarmMinute);
}

void handleAlarm(unsigned long currentMillis) {
  if (isAlarmRinging) {
    // 1. Tắt theo Timeout
    if (currentMillis - alarmStartTime > ALARM_DURATION) {
      stopAlarm();
    }
    
    // 2. Tạo nhịp Buzzer + LED (nhịp 500ms)
    unsigned long timeSinceStart = currentMillis - alarmStartTime;
    if ( (timeSinceStart / 250) % 2 == 0 ) { // HIGH 250ms
      digitalWrite(BUZZER_PIN, HIGH);
      digitalWrite(LED_PIN, HIGH);
    } else { // LOW 250ms
      digitalWrite(BUZZER_PIN, LOW);
      digitalWrite(LED_PIN, LOW);
    }
    
  } else {
    // Kiểm tra kích hoạt
    if (isAlarmOn && 
        now.hour() == alarmHour && 
        now.minute() == alarmMinute && 
        now.second() == 0) 
    {
      isAlarmRinging = true;
      alarmStartTime = currentMillis;
      lcd.clear(); 
    }
  }
}

void stopAlarm() {
  isAlarmRinging = false;
  digitalWrite(BUZZER_PIN, LOW);
  digitalWrite(LED_PIN, LOW);
  lcd.clear();
  lcd.print("Bao thuc da tat!");
  delay(1000);
  lcd.clear();
}

// ----------------------------------------------------------------------------------------------------------------------------------
// --- 8. Các Hàm Hiển thị ---

void updateDisplay(unsigned long currentMillis) {
  static String lastLine1 = "";
  static String lastLine2 = "";
  
  String line1 = "";
  String line2 = "";

  if (isAlarmRinging) {
    // Hiển thị nhấp nháy khi báo thức reo
    if (blinkState) {
        line1 = "  BAO THUC !!!";
        line2 = "  Nhan de tat...";
    } else {
        line1 = ""; // Xóa dòng 1
        line2 = ""; // Xóa dòng 2
    }
  } else {
    // Hiển thị theo chế độ
    switch (currentMode) {
      case MODE_VIEW_TIME:
        line1 = formatPadded(now.hour()) + ":" + formatPadded(now.minute()) + ":" + formatPadded(now.second());
        line2 = formatPadded(now.day()) + "/" + formatPadded(now.month()) + "/" + String(now.year());
        line2 += (isAlarmOn ? " A:ON" : " A:OFF");
        break;

      case MODE_SET_ALARM:
        line1 = "Cai dat Bao thuc";
        
        // Hiển thị Giờ 
        if (editStep == 1 && !blinkState) line2 += "  "; 
        else line2 += formatPadded(tempAlarmHour);
        
        line2 += ":";
        
        // Hiển thị Phút 
        if (editStep == 2 && !blinkState) line2 += "  ";
        else line2 += formatPadded(tempAlarmMinute);
        
        line2 += "     "; 
        break;
        
      case MODE_SET_TIME:
        line1 = "Cai dat Thoi gian";
        
        // Hiển thị Giờ
        if (editStep == 1 && !blinkState) line2 += "  ";
        else line2 += formatPadded(tempHour);
        
        line2 += ":";
        
        // Hiển thị Phút 
        if (editStep == 2 && !blinkState) line2 += "  ";
        else line2 += formatPadded(tempMinute);
        
        line2 += ":";
        
        // Hiển thị Giây
        if (editStep == 3 && !blinkState) line2 += "  ";
        else line2 += formatPadded(tempSecond);
        
        line2 += " "; 
        break;
    }
  }
  // Chỉ viết lên LCD nếu nội dung thay đổi
  if (line1 != lastLine1) {
    lcd.setCursor(0, 0);
    lcd.print("                "); // Xóa dòng cũ
    lcd.setCursor(0, 0);
    lcd.print(line1);
    lastLine1 = line1;
  }
  if (line2 != lastLine2) {
    lcd.setCursor(0, 1);
    lcd.print("                "); // Xóa dòng cũ
    lcd.setCursor(0, 1);
    lcd.print(line2);
    lastLine2 = line2;
  }
}

String formatPadded(int number) {
  if (number < 10) {
    return "0" + String(number);
  }
  return String(number);
}