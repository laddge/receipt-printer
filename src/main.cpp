#include <Arduino.h>
#include <LittleFS.h>
#include <WiFi.h>
#include <FastLED.h>
#include <ESPAsyncWebServer.h>

#define PGPIN 7
#define LEDPIN 8
#define SW1PIN 9
#define SW2PIN 10

CRGB leds[2];
static AsyncWebServer server(80);

void setup() {
  Serial.begin(115200);
  Serial0.begin(115200);
  Serial0.setHwFlowCtrlMode(UART_HW_FLOWCTRL_CTS, 64);
  Serial0.setPins(20, 21, 3, -1);

  pinMode(PGPIN, INPUT_PULLUP);

  FastLED.addLeds<WS2812, LEDPIN, GRB>(leds, 2);

  LittleFS.begin(true);

  WiFi.mode(WIFI_AP);
  WiFi.softAP("Receipt Printer");

  server.on("/print", HTTP_POST, [](AsyncWebServerRequest *request){
    request->send(200, "text/plain", "ok");
  }, NULL, [](AsyncWebServerRequest *request, uint8_t *data, size_t len, size_t index, size_t total){
    Serial0.write(data, len);
  });

  server.on("/save", HTTP_POST, [](AsyncWebServerRequest *request){
    request->send(200, "text/plain", "ok");
  }, NULL, [](AsyncWebServerRequest *request, uint8_t *data, size_t len, size_t index, size_t total){
    if (!request->hasParam("n")) return;

    String filename = "/" + request->getParam("n")->value() + ".bin";
    File file;

    if (index == 0) {
      file = LittleFS.open(filename, "w");
    } else {
      file = LittleFS.open(filename, "a");
    }

    if (file) {
      file.write(data, len);
      file.close();
    }
  });

  server.serveStatic("/", LittleFS, "/").setDefaultFile("index.html");

  server.begin();
}

void loop() {
  leds[0] = CRGB(0, 0, 0);
  leds[1] = CRGB(0, 0, 0);
  if (Serial.available()) {
    leds[0] = CRGB(10, 10, 10);
    Serial1.write(Serial.read());
  }
  leds[1] = CRGB(10, digitalRead(PGPIN) ? 5 : 0, 0);
  FastLED.show();
  delay(1);
}
