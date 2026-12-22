#include <Arduino.h>
#include <WiFi.h>
#include <PubSubClient.h>
#include <TinyGPSPlus.h>
#include <Preferences.h>
#include "config.h"

WiFiClient net;
PubSubClient mqtt(net);
TinyGPSPlus gps;
HardwareSerial gpsSerial(2);
Preferences prefs;

bool lockRequested = false;   // owner pressed LOCK
bool engineCut = false;       // relay actually energised
bool hasBase = false;
double baseLat = 0, baseLon = 0;
unsigned long stoppedSince = 0, lastPublish = 0, lastRetry = 0;

void publishStatus(const char* text) {
  Serial.println(text);
  mqtt.publish(TOPIC "/status", text, true);
}

void setRelay(bool cut) {
  engineCut = cut;
  digitalWrite(PIN_RELAY, cut ? HIGH : LOW);
  digitalWrite(PIN_LED, cut ? HIGH : LOW);
  prefs.putBool("cut", cut);
}

bool gpsFresh() {
  return gps.location.isValid() && gps.location.age() < 3000 &&
         gps.speed.isValid() && gps.speed.age() < 3000;
}

void onMessage(char* topic, byte* payload, unsigned int len) {
  String msg;
  for (unsigned int i = 0; i < len; i++) msg += (char)payload[i];

  if (msg == String("LOCK:") + CMD_TOKEN) {
    lockRequested = true;
    prefs.putBool("lock", true);
    if (gpsFresh()) {
      baseLat = gps.location.lat();
      baseLon = gps.location.lng();
      hasBase = true;
      prefs.putDouble("lat", baseLat);
      prefs.putDouble("lon", baseLon);
    }
    stoppedSince = 0;
    publishStatus("LOCK received: waiting for vehicle to be stopped");
  } else if (msg == String("UNLOCK:") + CMD_TOKEN) {
    lockRequested = false;
    hasBase = false;
    prefs.putBool("lock", false);
    setRelay(false);
    noTone(PIN_BUZZER);
    publishStatus("Engine Unlocked");
  }
}

// Non-blocking, so GPS and theft logic keep running while offline
void keepConnected() {
  if (mqtt.connected() || millis() - lastRetry < 3000) return;
  lastRetry = millis();
  if (WiFi.status() != WL_CONNECTED) return;
  String id = "vt-" + String((uint32_t)ESP.getEfuseMac(), HEX);
  if (mqtt.connect(id.c_str())) {
    mqtt.subscribe(TOPIC "/control");
    publishStatus(engineCut ? "Online: Engine Locked" : "Online: Engine Unlocked");
  }
}

#if SIMULATE_GPS
// Builds a real NMEA RMC sentence so the normal parser is exercised
void simulateGps() {
  static unsigned long last = 0;
  static double lat = 12.9716, lon = 77.5946;
  if (millis() - last < 1000) return;
  last = millis();
  bool driving = digitalRead(PIN_DRIVE) == LOW;
  double kmh = driving ? 36.0 : 0.0;
  if (driving) lat += 0.0002;   // about 22 m per second (exaggerated)

  double latM = (int)lat * 100 + (lat - (int)lat) * 60;
  double lonM = (int)lon * 100 + (lon - (int)lon) * 60;
  char body[100], line[110];
  snprintf(body, sizeof(body),
           "GPRMC,120000.00,A,%09.4f,N,%010.4f,E,%.1f,0.0,221226,,,A",
           latM, lonM, kmh / 1.852);
  uint8_t sum = 0;
  for (char* p = body; *p; p++) sum ^= *p;
  snprintf(line, sizeof(line), "$%s*%02X\r\n", body, sum);
  for (char* p = line; *p; p++) gps.encode(*p);
}
#endif

void securityLogic() {
  static int lastAlert = 0;   // 0 none, 1 movement, 2 outside zone
  if (!lockRequested) { lastAlert = 0; return; }
  if (!gpsFresh()) { stoppedSince = 0; return; }   // never cut without known speed

  double speed = gps.speed.kmph();

  // Safety: only cut the engine once the vehicle has been stationary
  if (!engineCut) {
    if (speed < THEFT_SPEED) {
      if (!stoppedSince) stoppedSince = millis();
      if (millis() - stoppedSince >= SAFE_STOP_MS) {
        setRelay(true);
        publishStatus("Engine Locked");
      }
    } else stoppedSince = 0;
  }

  bool outside = hasBase && TinyGPSPlus::distanceBetween(
      gps.location.lat(), gps.location.lng(), baseLat, baseLon) > GEOFENCE_M;
  bool alert = speed > THEFT_SPEED || outside;

  if (alert) tone(PIN_BUZZER, 2000); else noTone(PIN_BUZZER);
  int level = outside ? 2 : (alert ? 1 : 0);
  if (level > lastAlert)
    mqtt.publish(TOPIC "/alert", level == 2 ? "Vehicle moved outside zone"
                                            : "Movement detected while locked");
  lastAlert = level;
}

void publishData() {
  if (millis() - lastPublish < 2000 || !gpsFresh()) return;
  lastPublish = millis();
  char payload[200];
  snprintf(payload, sizeof(payload),
           "{\"lat\":%.6f,\"lon\":%.6f,\"speed\":%.1f,\"locked\":%s,\"pending\":%s}",
           gps.location.lat(), gps.location.lng(), gps.speed.kmph(),
           engineCut ? "true" : "false",
           (lockRequested && !engineCut) ? "true" : "false");
  Serial.println(payload);
  mqtt.publish(TOPIC "/data", payload);
}

void setup() {
  Serial.begin(115200);
  pinMode(PIN_RELAY, OUTPUT);
  pinMode(PIN_LED, OUTPUT);
  pinMode(PIN_BUZZER, OUTPUT);
  pinMode(PIN_DRIVE, INPUT_PULLUP);

  // Restore lock state after a power cut
  prefs.begin("vehicle", false);
  lockRequested = prefs.getBool("lock", false);
  setRelay(prefs.getBool("cut", false));
  baseLat = prefs.getDouble("lat", 0);
  baseLon = prefs.getDouble("lon", 0);
  hasBase = lockRequested && baseLat != 0;

  gpsSerial.begin(9600, SERIAL_8N1, PIN_RX2, PIN_TX2);
  WiFi.begin(WIFI_SSID, WIFI_PASS);
  mqtt.setServer(MQTT_HOST, MQTT_PORT);
  mqtt.setCallback(onMessage);
}

void loop() {
  keepConnected();
  mqtt.loop();
#if SIMULATE_GPS
  simulateGps();
#else
  while (gpsSerial.available()) gps.encode(gpsSerial.read());
#endif
  securityLogic();
  publishData();
}
