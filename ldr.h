#ifndef LDR_H
#define LDR_H

#include <Arduino.h>

enum DayNightMode {
  MODE_DAY,
  MODE_DUSK,
  MODE_NIGHT
};

void       initLdr();
void       updateLdr();
DayNightMode getDayNightMode();
int        getLdrRaw();
float      getLdrPercent();

#endif // LDR_H
