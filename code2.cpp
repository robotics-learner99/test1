#include <Adafruit_NeoPixel.h>

#define LED_PIN 48

Adafruit_NeoPixel led(1, LED_PIN, NEO_GRB + NEO_KHZ800);

void setup()
{
  led.begin();
  led.setBrightness(50);
}

void loop()
{
  // LED ON
  led.setPixelColor(0, led.Color(255, 0, 0));
  led.show();
  delay(1000);

  // LED OFF
  led.clear();
  led.show();
  delay(1000);
}