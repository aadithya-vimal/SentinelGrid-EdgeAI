#ifndef UTILS_H
#define UTILS_H

#include <Arduino.h>

// Returns a formatted uptime string: "DDd HHh MMm SSs"
String getUptimeString(unsigned long ms);

// Generates an ASCII bar representing a percentage value (e.g. "[████░░░░░░]")
String getProgressBar(float percentage, int width = 10);

// Generates smooth random noise using a simple low-pass filter approach or random walk
float generateNoise(float currentValue, float minVal, float maxVal, float maxStep);

#endif // UTILS_H
