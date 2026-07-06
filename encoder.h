#ifndef ENCODER_H
#define ENCODER_H

#include <Arduino.h>

#define FAULT_COUNT 11

extern const char* FAULT_NAMES[FAULT_COUNT];

void initEncoder();
void updateEncoder();
int  getEncoderFaultIndex();
bool wasEncoderPressed();
void injectSelectedFault();

#endif // ENCODER_H
