#include "ai.h"
#include "node.h"
#include "config.h"
#include <math.h>

void runAI() {
  const float W_VOLTAGE = 3.2f;
  const float W_CURRENT = 4.5f;
  const float W_TEMP = 2.8f;
  const float W_HUMIDITY = 0.6f;
  const float W_BATTERY = 1.5f;
  const float W_SIGNAL = 1.2f;
  const float W_TAMPER = 8.5f;
  const float BIAS = -5.0f;

  for (int i = 0; i < TOTAL_NODES; i++) {
    float voltDev = abs(nodes[i].voltage - 230.0f) / 50.0f;
    voltDev = constrain(voltDev, 0.0f, 1.0f);

    float currVal = nodes[i].current / 10.0f;
    currVal = constrain(currVal, 0.0f, 1.0f);

    float tempDev = (nodes[i].temperature - 20.0f) / 45.0f;
    tempDev = constrain(tempDev, 0.0f, 1.0f);

    float humDev = (nodes[i].humidity - 20.0f) / 70.0f;
    humDev = constrain(humDev, 0.0f, 1.0f);

    float battDev = (100.0f - nodes[i].batteryLevel) / 100.0f;
    battDev = constrain(battDev, 0.0f, 1.0f);

    float sigDev = (-50.0f - nodes[i].signalRssi) / 70.0f;
    sigDev = constrain(sigDev, 0.0f, 1.0f);

    float tamperVal = nodes[i].tamper ? 1.0f : 0.0f;

    float z = (voltDev * W_VOLTAGE) + 
              (currVal * W_CURRENT) + 
              (tempDev * W_TEMP) + 
              (humDev * W_HUMIDITY) + 
              (battDev * W_BATTERY) + 
              (sigDev * W_SIGNAL) + 
              (tamperVal * W_TAMPER) + 
              BIAS;

    float anomalyScore = 1.0f / (1.0f + exp(-z));
    nodes[i].aiScore = anomalyScore;
    nodes[i].confidence = anomalyScore * 100.0f;

    // String copies to POD arrays
    if (!nodes[i].comsActive) {
      strncpy(nodes[i].status, "OFFLINE", sizeof(nodes[i].status));
      nodes[i].confidence = 100.0f;
      strncpy(nodes[i].aiReason, "Link loss. Mesh peer unreachable.", sizeof(nodes[i].aiReason));
      strncpy(nodes[i].aiRecommendation, "Inspect mesh transceiver module.", sizeof(nodes[i].aiRecommendation));
    } else if (nodes[i].tamper) {
      strncpy(nodes[i].status, "CABINET TAMPER", sizeof(nodes[i].status));
      nodes[i].confidence = 99.8f;
      strncpy(nodes[i].aiReason, "Cabinet door switch transition detected.", sizeof(nodes[i].aiReason));
      strncpy(nodes[i].aiRecommendation, "Dispatch security patrol. Tamper alert.", sizeof(nodes[i].aiRecommendation));
    } else if (nodes[i].voltage < 215.0f && nodes[i].current > 7.0f) {
      strncpy(nodes[i].status, "POWER THEFT", sizeof(nodes[i].status));
      nodes[i].confidence = 96.5f;
      strncpy(nodes[i].aiReason, "Voltage dip under load spike (Illegal Tap).", sizeof(nodes[i].aiReason));
      strncpy(nodes[i].aiRecommendation, "Verify billing. Schedule site tap audit.", sizeof(nodes[i].aiRecommendation));
    } else if (nodes[i].current > OVERLOAD_CURRENT_THRESHOLD) {
      strncpy(nodes[i].status, "OVERLOAD", sizeof(nodes[i].status));
      nodes[i].confidence = 88.0f + (nodes[i].current - OVERLOAD_CURRENT_THRESHOLD) * 2.0f;
      strncpy(nodes[i].aiReason, "Load exceeds safety rating limits.", sizeof(nodes[i].aiReason));
      strncpy(nodes[i].aiRecommendation, "Shed load. Balance phases.", sizeof(nodes[i].aiRecommendation));
    } else if (nodes[i].temperature > CRITICAL_TEMP_THRESHOLD) {
      strncpy(nodes[i].status, "OVERHEAT", sizeof(nodes[i].status));
      nodes[i].confidence = 85.0f;
      strncpy(nodes[i].aiReason, "Core thermal dissipation limits breached.", sizeof(nodes[i].aiReason));
      strncpy(nodes[i].aiRecommendation, "Cool core. Inspect thermal insulation.", sizeof(nodes[i].aiRecommendation));
    } else if (nodes[i].batteryLevel < 12.0f) {
      strncpy(nodes[i].status, "BATTERY FAILURE", sizeof(nodes[i].status));
      nodes[i].confidence = 90.0f;
      strncpy(nodes[i].aiReason, "Backup cells critically discharged.", sizeof(nodes[i].aiReason));
      strncpy(nodes[i].aiRecommendation, "Replace rechargeable battery module.", sizeof(nodes[i].aiRecommendation));
    } else if (nodes[i].signalRssi < -105.0f) {
      strncpy(nodes[i].status, "COMM FAILURE", sizeof(nodes[i].status));
      nodes[i].confidence = 92.0f;
      strncpy(nodes[i].aiReason, "Severe fading or mesh interference.", sizeof(nodes[i].aiReason));
      strncpy(nodes[i].aiRecommendation, "Relocate nodes. Check antenna connection.", sizeof(nodes[i].aiRecommendation));
    } else {
      strncpy(nodes[i].status, "NORMAL", sizeof(nodes[i].status));
      strncpy(nodes[i].aiReason, "Telemetry conforms to nominal values.", sizeof(nodes[i].aiReason));
      strncpy(nodes[i].aiRecommendation, "Continue telemetry polling.", sizeof(nodes[i].aiRecommendation));
    }

    nodes[i].confidence = constrain(nodes[i].confidence, 0.0f, 100.0f);
  }
}