#include "ldr.h"
#include "config.h"

static int        ldrRaw     = 3000;
static DayNightMode dayNight = MODE_DAY;

void initLdr() {
  pinMode(PIN_LDR, INPUT);
  ldrRaw = analogRead(PIN_LDR);
}

void updateLdr() {
  // Average two samples for stability
  ldrRaw = (analogRead(PIN_LDR) + analogRead(PIN_LDR)) / 2;

  if (ldrRaw < (int)(LDR_NIGHT_THRESHOLD * 0.5f)) {
    dayNight = MODE_NIGHT;
  } else if (ldrRaw < LDR_NIGHT_THRESHOLD) {
    dayNight = MODE_DUSK;
  } else {
    dayNight = MODE_DAY;
  }
}

DayNightMode getDayNightMode() { return dayNight; }
int          getLdrRaw()       { return ldrRaw; }
float        getLdrPercent()   { return constrain((float)ldrRaw / 4095.0f * 100.0f, 0.0f, 100.0f); }
