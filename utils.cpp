#include "utils.h"

String getUptimeString(unsigned long ms) {
  unsigned long seconds = ms / 1000;
  unsigned long minutes = seconds / 60;
  seconds %= 60;
  unsigned long hours = minutes / 60;
  minutes %= 60;
  unsigned long days = hours / 24;
  hours %= 24;

  char buffer[32];
  snprintf(buffer, sizeof(buffer), "%02ud %02uh %02um %02us", (unsigned int)days, (unsigned int)hours, (unsigned int)minutes, (unsigned int)seconds);
  return String(buffer);
}

String getProgressBar(float percentage, int width) {
  if (percentage < 0) percentage = 0;
  if (percentage > 100) percentage = 100;
  
  int filledChars = (int)((percentage / 100.0) * width);
  String bar = "";
  for (int i = 0; i < width; i++) {
    if (i < filledChars) {
      bar += "█"; // UTF-8 Full Block character
    } else {
      bar += "░"; // UTF-8 Light Shade character
    }
  }
  return bar;
}

float generateNoise(float currentValue, float minVal, float maxVal, float maxStep) {
  float step = random(-100, 101) / 100.0f * maxStep;
  float nextVal = currentValue + step;
  return constrain(nextVal, minVal, maxVal);
}
