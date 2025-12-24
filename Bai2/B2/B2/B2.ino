// 2 arduino giao tiep 1 con truyen 1 con nhan
// - khi an nut nhan >3s chuyen sang che do cau hinh toc do truyen
//   + 1 lan nhan tang cau hinh len 9600 (led nhay 1 lan)
//   + 2 lan nhan tang cau hinh len 115200 (led nhay 2 lan)
//   + 3 lan nhan tro ve 4800 (led nhay 3 lan)
// - Khi an nut nhan >3s lan nua se tat che do cau hinh
// - Gui thong bao xac nhan qua serial port
// - Led nhay nhanh trong 3 giay khi vao che do cau hinh
#define Button 7
#define LED 6
int baudRateDefault = 4800;
int baudRate = baudRateDefault; // thay doi theo so lan nhan 
int pressCount = 0; // dem so lan nhan
unsigned long pressTime = 0; // thoi gian dem 
bool configMode = false; // trang thai che do cau hinh 
void setup() {
  Serial.begin(baudRateDefault);
  pinMode(Button, INPUT_PULLUP);
  pinMode(LED, OUTPUT);
  Serial.println("KHOI DONG - Baud: 4800");
}
// Nhanh led lien tuc trong 3 giay khi vao che do cau hinh
void BlinkLedConfigMode()
{
  unsigned long t0 = millis();
  while(millis() - t0 < 3000)
  {
    digitalWrite(LED, HIGH);
    delay(100);
    digitalWrite(LED, LOW);
    delay(100);
  }
}
// Led nhay theo so lan da chon (su dung khi chon toc do baud)
void BlinkLedSelect(int times)
{
  for (int i = 0; i < times; i++)
  {
    digitalWrite(LED, HIGH);
    delay(300);
    digitalWrite(LED, LOW);
    delay(300);
  }
  delay(1000);
}
// Ap dung toc do baud moi len Serial
void ApplyBaud()
{
  Serial.end();
  delay(100);
  Serial.begin(baudRate);
  delay(300);
  Serial.print("Da chon BAUD MOI: ");
  Serial.println(baudRate);
}
void loop() {
  // Kiem tra nut nhan
  if(digitalRead(Button) == LOW) {
    if(pressTime == 0) pressTime = millis();
    // Neu giu nut > 3 giay thi chuyen che do
    if(millis() - pressTime > 3000) {
      configMode = !configMode; 
      pressCount = 0;
      if(configMode) {
        Serial.println("");
        Serial.println("=== CHE DO CAU HINH BAUD ===");
        Serial.println("Nhan Nut: x1 -> 9600 | x2 -> 115200 | x3 -> 4800");
        BlinkLedConfigMode(); 
      } else {
        Serial.print("THOAT CAU HINH - BAUD DANG DUNG: ");
        Serial.println(baudRate);
      }
      delay(800);
    }
  } 
  else { 
    // Neu nha nut nhanh <3s thi tinh la nhan ngan
    if(pressTime != 0 && millis() - pressTime < 3000) {

      if(configMode) {
        pressCount++;

        if(pressCount == 1) baudRate = 9600;
        else if(pressCount == 2) baudRate = 115200;
        else if (pressCount >= 3) baudRate = 4800;

        BlinkLedSelect(pressCount);

        ApplyBaud();
      }
    }
    pressTime = 0;
  }
  // Led nhay cham khi dang trong che do cau hinh
  if(configMode) {
    digitalWrite(LED, HIGH);
    delay(200);
    digitalWrite(LED, LOW);
    delay(200);
  } 
}
