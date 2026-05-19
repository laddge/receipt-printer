#include <Arduino.h>
#include <FastLED.h>

#define PGPIN 7
#define LEDPIN 8
#define SW1PIN 9
#define SW2PIN 10

CRGB leds[2];

void setup() {
  Serial.begin(115200);
  Serial1.setPins(20, 21, 3, -1);
  Serial1.begin(115200);
  pinMode(PGPIN, INPUT_PULLUP);
  FastLED.addLeds<WS2812, LEDPIN, GRB>(leds, 2);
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
