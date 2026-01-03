#include <NTPClient.h>
#include <WiFiUdp.h>
#include <ArduinoJson.h>

#include <WiFi.h>
#include <PubSubClient.h>

const char* ssid = "Thanh Binh";
const char* password = "89898989";
const char* mqtt_server = "test.mosquitto.org";

WiFiClient espClient;
PubSubClient client(espClient);
WiFiUDP ntpUDP;
NTPClient timeClient(ntpUDP, "pool.ntp.org", 7 * 3600); // Múi giờ VN là +7
#define LED_BUILTIN 2

void setup() {
    Serial.begin(115200);
    pinMode(LED_BUILTIN, OUTPUT);
    digitalWrite(LED_BUILTIN, LOW); // Tắt LED lúc đầu

    // 1. Kết nối WiFi
    Serial.print("Dang ket noi WiFi...");
    WiFi.begin(ssid, password);
    while (WiFi.status() != WL_CONNECTED) {
        delay(500);
        Serial.print(".");
    }
    Serial.println("\nWiFi da ket noi!");

    // 2. Cấu hình MQTT
    client.setServer(mqtt_server, 1883);
    client.setCallback(callback); // Gọi hàm callback khi có tin nhắn đến

    // 3. Khởi động NTP để lấy giờ thực
    timeClient.begin();
}

void callback(char* topic, byte* payload, unsigned int length) {
    StaticJsonDocument<200> doc;
    DeserializationError error = deserializeJson(doc, payload, length);

    if (error) {
        Serial.print("JSON Parsing failed!");
        return;
    }

    long sentTime = doc["time"];           // Thời gian gửi từ tin nhắn
    timeClient.update();
    long currentTime = timeClient.getEpochTime(); // Thời gian thực hiện tại

    // KIỂM TRA TIMESTAMP
    if (abs(currentTime - sentTime) < 10) { 
        if (String(doc["cmd"]) == "OPEN") {
            digitalWrite(LED_BUILTIN, HIGH);
            Serial.println("Lệnh hợp lệ. Đang mở cửa...");
        }
    } else {
        // Nếu lệnh được gửi từ 10 giây trước, đây là Replay Attack
        Serial.print("Cảnh báo: Phát hiện Replay Attack! Lệch: ");
        Serial.print(abs(currentTime - sentTime));
        Serial.println(" giây.");
    }
}

void loop() {
    // 1. Kiểm tra và duy trì kết nối MQTT
    if (!client.connected()) {
        reconnect();
    }
    client.loop(); // Xử lý các sự kiện MQTT

    // 2. Cập nhật thời gian từ Internet định kỳ
    timeClient.update(); 
}

// Hàm bổ sung để tự động kết nối lại khi mất mạng
void reconnect() {
    while (!client.connected()) {
        Serial.print("Dang ket noi MQTT...");
        if (client.connect("ESP_Secure_Client")) {
            Serial.println("da ket noi!");
            client.subscribe("home/door/control"); // Đăng ký lại topic
        } else {
            Serial.print("Loi, rc=");
            Serial.print(client.state());
            Serial.println(" Thu lai sau 5 giay");
            delay(5000);
        }
    }
}

