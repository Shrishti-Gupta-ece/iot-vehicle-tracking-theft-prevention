# IoT Vehicle Tracking & Theft Prevention System

GPS -> ESP32 -> MQTT -> Node-RED dashboard -> LOCK/UNLOCK -> ESP32 -> Relay

## Run it (no hardware)
1. VS Code: install **PlatformIO IDE** and **Wokwi Simulator** (get the free licence via F1 > Wokwi: Request a New License).
2. Open this folder. Change `TOPIC` and `CMD_TOKEN` in `include/config.h`.
3. Build with PlatformIO (tick icon), then F1 > **Wokwi: Start Simulator**.
4. Install Node.js, then:

       npm install -g --unsafe-perm node-red
       cd ~/.node-red
       npm install node-red-dashboard node-red-contrib-web-worldmap
       node-red

5. Open http://localhost:1880, Menu > Import > `node-red/flows.json`.
6. In the flow, replace the topic (3 MQTT in, 1 MQTT out) and the token (LOCK/UNLOCK buttons) with your values. Deploy.
7. Dashboard: http://localhost:1880/ui

node-red-dashboard is the older dashboard package (deprecated); it still suits this demo.

## Test cases
| Action | Expected |
|---|---|
| Ctrl+click DRIVE (holds it), click again to release | Marker moves, speed 36 |
| LOCK while stopped | After 5 s: red LED on, green "engine" LED off |
| Drive while locked | Buzzer + popup alert |
| Drive past 200 m while locked | Second popup: vehicle moved outside zone |
| LOCK while driving | Pending; engine cuts only after 5 s stopped |
| UNLOCK | Engine LED on, buzzer off |
| Restart while locked (real board) | Lock is restored |

The simulator moves straight north, about 22 m per second.

## Real hardware
Set `SIMULATE_GPS 0` and your Wi-Fi details.

| Part | Pin |
|---|---|
| NEO-6M TX / RX | GPIO16 / GPIO17 (VCC per your module's label) |
| Relay IN | GPIO25 (5 V VCC, common GND) |
| Buzzer / LED | GPIO26 / GPIO27 (LED with 220 ohm) |

Power: vehicle 12 V > 1 A fuse > LM2596 buck set to 5 V, with automotive surge protection.
Some relay modules are active-LOW: test on the bench first and invert `setRelay` if needed.

## Deliberate changes from the guide
- **No engine cut while moving.** Cutting power at speed can cause a crash.
- **Relay uses COM + NC** (guide: NO), so a dead tracker does not stop the vehicle. The trade-off: cutting the tracker's power defeats the lock.
- Geofence is in metres around the parking spot, not in degrees around a fixed point.
- Commands carry a token and reconnection is non-blocking.

## Limits
The public broker is unencrypted, so anyone who sniffs the token can control the device. A product needs a private broker with TLS and logins.
Use a relay on an LED or bench motor. A real vehicle installation (starter circuit, rated automotive relay) needs a qualified auto electrician.

## Not included (extensions)
SIM800L SMS fallback, Twilio, ignition sensing, InfluxDB/Grafana (route history is saved to `route_history.csv`).
