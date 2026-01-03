// IMPORT IF ESP32
#include <WiFi.h>
// IMPORT IF ESP8266
// #include <ESP8266WiFi.h>

#include <PubSubClient.h>
#include <ArduinoJson.h>

WiFiClient espClient;
PubSubClient client(espClient);

/* ====== CONFIG ====== */
const char* device_name = "esp32_10123037";

const char* ssid = "Thanh Binh";
const char* password = "89898989";

// IP Home Assistant
const char* mqtt_server = "192.168.0.101";
const int mqtt_port = 8883; // 8883 (Bao mat)

const char* mqtt_user = "binh";
const char* mqtt_pass = "Ptb11112k5@";

const char* student_id = "10123037";
const char* mqtt_topic = "iot/lab1/10123037/sensor";

/* ==================== */

void setup_wifi() {
  delay(10);
  WiFi.begin(ssid, password);
  while (WiFi.status() != WL_CONNECTED) {
    delay(500);
  }
}

void reconnect() {
  while (!client.connected()) {
    String clientId = device_name;
    clientId += student_id;

    if (client.connect(clientId.c_str(), mqtt_user, mqtt_pass)) {
      Serial.println("MQTT connected");
    } else {
      Serial.print("MQTT failed, rc=");
      Serial.println(client.state());
      delay(2000);
    }
  }
}

void setup() {
  Serial.begin(115200);
  setup_wifi();
  client.setServer(mqtt_server, mqtt_port);
}

void loop() {
  if (!client.connected()) {
    reconnect();
  }
  client.loop();
  StaticJsonDocument<200> doc;
  doc["temp"] = random(250, 350) / 10.0;
  doc["hum"] = random(400, 800) / 10.0;
  char payload[128];
  serializeJson(doc, payload);
  client.publish(mqtt_topic, payload);

  long start = millis();
  if (client.connect("ESP_Client")) {
      long end = millis();
      Serial.print("Thoi gian ket noi: ");
      Serial.println(end - start);
  }

  delay(5000);
}