#ifndef DISPLAY_H
#define DISPLAY_H

#include <Arduino.h>

void setupDisplay();
void showOledBootSequence();
void updateOledDisplay();
void nextOledPage();
int  getCurrentOledPage();

#endif // DISPLAY_H
