#include <Arduino.h>
#include <WiFi.h>

#define WIFI_SSID "MUSTANG_WIFI2"
#define WIFI_SENHA "@FlakE2028@#$"

void setup() {
  Serial.begin(115200);
  delay(2000);
  Serial.println("Teste isolado Wi-Fi XIAO ESP32-C5");
  WiFi.mode(WIFI_STA);
  WiFi.begin(WIFI_SSID, WIFI_SENHA);
  unsigned long inicio = millis();
  Serial.print("Conectando ao Wi-Fi");
  while (WiFi.status() != WL_CONNECTED && millis() - inicio < 15000UL) {
    delay(500);
    Serial.print(".");
  }
  Serial.println();
  if (WiFi.status() == WL_CONNECTED) {
    Serial.print("Wi-Fi conectado! IP: ");
    Serial.println(WiFi.localIP());
    Serial.printf("Tempo: %lu ms | RSSI: %d dBm\n", (unsigned long)(millis() - inicio), (int)WiFi.RSSI());
  } else {
    Serial.printf("Falha Wi-Fi: status=%d\n", (int)WiFi.status());
  }
}
void loop() {
  delay(1000);
}
