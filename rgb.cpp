#include "rgb.h"
#include "config.h"
#include <Adafruit_NeoPixel.h>

static Adafruit_NeoPixel strip(NEOPIXEL_COUNT, PIN_NEOPIXEL, NEO_GRB + NEO_KHZ800);

void initRgb() {
  strip.begin();
  strip.setBrightness(50);
  strip.clear();
  strip.show();
}

void setRgbColor(RgbColor color, uint8_t brightness) {
  strip.setBrightness(brightness);
  uint32_t c = 0;
  switch (color) {
    case RGB_WHITE:  c = strip.Color(255, 255, 255); break;
    case RGB_GREEN:  c = strip.Color(0,   255,   0); break;
    case RGB_YELLOW: c = strip.Color(255, 200,   0); break;
    case RGB_ORANGE: c = strip.Color(255,  80,   0); break;
    case RGB_RED:    c = strip.Color(255,   0,   0); break;
    case RGB_BLUE:   c = strip.Color(0,     0, 255); break;
    case RGB_PURPLE: c = strip.Color(128,   0, 255); break;
    case RGB_CYAN:   c = strip.Color(0,   255, 200); break;
    default:         c = 0; break;
  }
  strip.setPixelColor(0, c);
  strip.show();
}

void rgbBootAnimation() {
  const RgbColor seq[] = {
    RGB_RED, RGB_GREEN, RGB_BLUE, RGB_YELLOW,
    RGB_ORANGE, RGB_PURPLE, RGB_CYAN, RGB_WHITE, RGB_OFF
  };
  for (int i = 0; i < 9; i++) {
    setRgbColor(seq[i], 80);
    delay(150);
  }
}
