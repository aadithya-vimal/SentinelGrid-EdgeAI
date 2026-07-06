#ifndef DASHBOARD_H
#define DASHBOARD_H

#include <Arduino.h>

// Displays the industrial startup test sequence
void showBootSequence();

// Renders the full system dashboard layout to Serial
void updateDashboard();

#endif // DASHBOARD_H
