#pragma once
#define SIMULATE_GPS 1                 // 1 = Wokwi (fake GPS), 0 = real NEO-6M

#define WIFI_SSID   "Wokwi-GUEST"
#define WIFI_PASS   ""
#define MQTT_HOST   "broker.hivemq.com"  // public broker: demo only
#define MQTT_PORT   1883

// Change both, and use the same values in Node-RED
#define TOPIC       "vt-myproject-48213"
#define CMD_TOKEN   "mySecret987"

#define PIN_RX2     16
#define PIN_TX2     17
#define PIN_RELAY   25   // HIGH = energised = engine cut (wired through NC)
#define PIN_BUZZER  26
#define PIN_LED     27   // immobilised indicator
#define PIN_DRIVE   4    // simulation only: hold to "drive"

#define GEOFENCE_M      200.0
#define THEFT_SPEED     5.0      // km/h
#define SAFE_STOP_MS    5000     // must be stopped this long before engine cut
