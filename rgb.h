#ifndef RGB_H
#define RGB_H

#include <Arduino.h>

enum RgbColor {
  RGB_OFF,
  RGB_WHITE,    // Boot sequence
  RGB_GREEN,    // System healthy
  RGB_YELLOW,   // Warning
  RGB_ORANGE,   // Overload
  RGB_RED,      // Critical / Emergency
  RGB_BLUE,     // Mesh recovery
  RGB_PURPLE,   // Communication failure
  RGB_CYAN      // Sensor mode
};

void initRgb();
void setRgbColor(RgbColor color, uint8_t brightness = 50);
void rgbBootAnimation();

#endif // RGB_H
