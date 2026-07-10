#ifndef NODE_H
#define NODE_H

#include <Arduino.h>
#include "config.h"

struct TransformerNode {
  int id;

  // Sensor parameters
  float voltage;
  float current;
  float temperature;
  float humidity;

  // Battery simulation
  float batteryLevel;      // 0 - 100%
  float batteryHealth;     // 0 - 100%
  bool batteryCharging;    // True if recharging (solar/grid active)
  int batteryCycles;       // Cumulative charging cycles

  // Signal & Network Simulation
  float signalRssi;        // dBm (e.g. -115 to -50)
  float packetLoss;        // 0 - 100%
  int routeViaNodeId;      // Self-healing: ID of the next-hop node in the mesh (id itself if direct)
  bool comsActive;         // False if node is completely offline/comms failed

  // Transformer Health State
  float healthIndex;       // 0 - 100%
  char maintenanceAlert[48]; // Diagnostic suggestion

  // AI & Threat Assessment
  float aiScore;           // 0.0 to 1.0 anomaly index
  float confidence;        // AI Confidence level %
  bool tamper;             // Physical tamper flag (cabinet door open)
  char status[24];         // NORMAL, WARNING, CRITICAL, EMERGENCY, OFFLINE
  
  // Explainable AI & Recommendation
  char aiReason[64];         // XAI: explanation of the detected threat
  char aiRecommendation[64]; // Recommended actions
};

extern TransformerNode nodes[TOTAL_NODES];

// Initialize all nodes
void initializeNodes();

// Read physical sensors for Node 1, and simulate behavior for software nodes
void updateNodes();

// Generate the self-healing mesh routing topology
void computeMeshRouting();

extern unsigned long lastPotTuneTime;

#endif // NODE_H