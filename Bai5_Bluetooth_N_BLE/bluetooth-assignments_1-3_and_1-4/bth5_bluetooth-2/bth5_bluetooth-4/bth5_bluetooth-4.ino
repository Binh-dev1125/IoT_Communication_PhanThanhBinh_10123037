#include "DHT.h"

#define DHTPIN 2     
#define DHTTYPE DHT11

DHT dht(DHTPIN, DHTTYPE);

void setup() {
  Serial.begin(9600);
  dht.begin();
}

void loop() {
  delay(2000); // DHT11 cần ít nhất 2s để đọc dữ liệu mới

  float h = dht.readHumidity();
  float t = dht.readTemperature();

  if (isnan(h) || isnan(t)) {//neu khong nhan ve du lieu dang so thi khong tai du lieu len server
    return;
  }

  // Gửi định dạng: nhiệt độ,độ ẩm  (28.5,60)
  Serial.print(t);
  Serial.print(",");
  Serial.println(h);
}