#include <WiFi.h>
#include "DHT.h"
#include <HTTPClient.h>
#include <WiFiClient.h>

// Cấu hình (thay bằng thông tin của bạn)

const char* ssid = "Xperia_2525";        
const char* password = "123412345"; 
String apiKey = "GE4PNV1WZFKL1NYY";

const char* thingspeakServer = "http://api.thingspeak.com/update";

// DHT
#define DHTPIN 4       
#define DHTTYPE DHT11  
DHT dht(DHTPIN, DHTTYPE);

// Hàm phụ
//////////////////////////////////
void connectWiFi() {
  if (WiFi.status() == WL_CONNECTED) return;

  Serial.printf("Connecting to WiFi SSID: %s\n", ssid);
  WiFi.mode(WIFI_STA);
  WiFi.begin(ssid, password);

  unsigned long start = millis();
  const unsigned long timeout = 20000; // 20s timeout
  while (WiFi.status() != WL_CONNECTED && (millis() - start) < timeout) {
    Serial.print(".");
    delay(500);
  }
  if (WiFi.status() == WL_CONNECTED) {
    Serial.println("\n WiFi connected!");
    Serial.print("IP: ");
    Serial.println(WiFi.localIP());
  } else {
    Serial.println("\n WiFi connect failed (timeout).");
    Serial.printf("WiFi.status() = %d\n", WiFi.status());
  }
}

bool sendToThingSpeak(float tempC, float hum) {
  if (WiFi.status() != WL_CONNECTED) {
    Serial.println("No WiFi. Skipping ThingSpeak send.");
    return false;
  }

  HTTPClient http;
  String url = String(thingspeakServer) + "?api_key=" + apiKey +
               "&field1=" + String(tempC, 2) +
               "&field2=" + String(hum, 2);

  http.begin(url);
  int httpCode = http.GET();
  if (httpCode > 0) {
    Serial.printf("ThingSpeak HTTP code: %d\n", httpCode);
    http.end();
    return (httpCode == 200);
  } else {
    Serial.printf("HTTP request failed, error: %s\n", http.errorToString(httpCode).c_str());
    http.end();
    return false;
  }
}


// Setup & Loop

void setup() {
  Serial.begin(115200);
  delay(100);

  Serial.println("=== ESP32 DHT11 -> ThingSpeak (via hotspot) ===");

  dht.begin();

  connectWiFi();
}

void loop() {
  // 
  if (WiFi.status() != WL_CONNECTED) {
    connectWiFi();
    
    if (WiFi.status() != WL_CONNECTED) {
      delay(10000);
      return;
    }
  }

  // đọc cảm biến
  float h = dht.readHumidity();
  float t = dht.readTemperature(); // °C

  if (isnan(h) || isnan(t)) {
    Serial.println(" Failed to read from DHT sensor!");
    delay(2000);
    return;
  }

  Serial.printf("Read: Temp = %.2f °C, Humidity = %.2f %%\n", t, h);

  // gửi lên ThingSpeak
  bool ok = sendToThingSpeak(t, h);
  if (ok) {
    Serial.println("Sent to ThingSpeak successfully.");
  } else {
    Serial.println(" Failed to send to ThingSpeak.");
  }

  delay(20000);
}