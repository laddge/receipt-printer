#include <Arduino.h>
#include <LittleFS.h>
#include <WiFi.h>
#include <FastLED.h>
#include <ESPAsyncWebServer.h>

#define PGPIN 7
#define LEDPIN 8
#define SW1PIN 9
#define SW2PIN 10

HardwareSerial PrinterSerial(1);
CRGB leds[2];
static AsyncWebServer server(80);
uint8_t memoryColor = 0;
bool memoryPrinting = false;

void printMemoryTask(void *pv) {
  while (1) {
    if (memoryPrinting) {
      String fn = "";
      if (memoryColor == 0) {
        fn = "r";
      } else if (memoryColor == 1) {
        fn = "y";
      } else if (memoryColor == 2) {
        fn = "g";
      } else if (memoryColor == 3) {
        fn = "c";
      } else if (memoryColor == 4) {
        fn = "b";
      } else if (memoryColor == 5) {
        fn = "m";
      }
      File file = LittleFS.open("/" + fn + ".bin", "r");
      while (file.available()) {
        PrinterSerial.write(file.read());
      }
      file.close();
      memoryPrinting = false;
    }
    delay(1);
  }
}

void swTask(void *pv) {
  uint8_t state = 0;

  while (1) {
    if (!digitalRead(SW1PIN)) {
      if (!(state & 1)) {
        state |= 1;
        memoryColor = (memoryColor + 1) % 6;
      }
    } else {
      state &= ~1;
    }
    if (!digitalRead(SW2PIN)) {
      if (!(state & 2)) {
        state |= 2;
        memoryPrinting = true;
      }
    } else {
      state &= ~2;
    }
    delay(50);
  }
}

void setup() {
  Serial.begin(115200);
  PrinterSerial.begin(115200, SERIAL_8N1, 20, 21);
  PrinterSerial.setHwFlowCtrlMode(UART_HW_FLOWCTRL_CTS, 64);
  PrinterSerial.setPins(20, 21, 3, -1);

  pinMode(PGPIN, INPUT_PULLUP);
  pinMode(SW1PIN, INPUT_PULLUP);
  pinMode(SW2PIN, INPUT_PULLUP);

  FastLED.addLeds<WS2812, LEDPIN, GRB>(leds, 2);

  LittleFS.begin(true);

  WiFi.mode(WIFI_AP);
  WiFi.softAP("Receipt Printer");

  server.on("/print", HTTP_POST, [](AsyncWebServerRequest *request){
    request->send(200, "text/plain", "ok");
  }, NULL, [](AsyncWebServerRequest *request, uint8_t *data, size_t len, size_t index, size_t total){
    PrinterSerial.write(data, len);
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

  xTaskCreate(&printMemoryTask, "printMemoryTask", 4096, NULL, 1, NULL);
  xTaskCreate(&swTask, "swTask", 4096, NULL, 1, NULL);
}

void loop() {
  leds[0] = CRGB(
      memoryColor <= 1 || memoryColor == 5 ? 10 : 0,
      memoryColor >= 1 && memoryColor <= 3 ? 10 : 0,
      memoryColor >= 3 ? 10 : 0);
  leds[1] = CRGB(0, 0, 0);
  while (Serial.available()) {
    leds[0] = CRGB(10, 10, 10);
    PrinterSerial.write(Serial.read());
  }
  leds[1] = CRGB(10, digitalRead(PGPIN) ? 5 : 0, 0);
  FastLED.show();
  delay(1);
}
