# IoT Vehicle Tracking & Theft Prevention System

An ESP32 based system that tracks a vehicle in real time, raises theft alerts and lets the owner lock or unlock the engine remotely. It is built in VS Code and tested in the Wokwi simulator, with a Node-RED dashboard.

![Project overview](screenshots/01_project_overview.png)

## Features
- Live location, speed and route on a map
- Trip data (distance, average speed, idle time) and CSV history
- Remote engine LOCK / UNLOCK with a command token
- Alert and siren on movement while locked
- Geofence alert beyond 200 m from the lock point
- Engine is never cut while the vehicle is moving
- Lock state is saved across restarts
- Optional Telegram alerts

## Tech stack
| Part | Used |
|---|---|
| Controller | ESP32 |
| GPS | Simulated (NEO-6M for real hardware) |
| Outputs | Relay, buzzer, green and red LEDs |
| Protocol | MQTT (broker.hivemq.com) |
| Dashboard | Node-RED |
| Tools | VS Code, PlatformIO, Wokwi |

## How it works
1. The ESP32 publishes location, speed and lock state as JSON every 2 seconds.
2. Node-RED shows the data on the dashboard.
3. The owner presses LOCK. The command goes back to the ESP32 over MQTT.
4. The ESP32 waits until the vehicle has been stopped for 5 seconds, then cuts the engine through the relay.
5. If the locked vehicle moves, the buzzer sounds and an alert appears.

## Project structure
```
vehicle-tracker/
├── src/            ESP32 firmware
├── include/        config.h (topic, token, settings)
├── node-red/       flows.json (dashboard)
├── screenshots/    test results
├── diagram.json    Wokwi circuit
├── wokwi.toml      Wokwi settings
└── platformio.ini  build settings
```

## Setup
**You need:** VS Code with the PlatformIO IDE and Wokwi Simulator extensions, a free Wokwi license, and Node.js LTS.

1. Clone the repository and open the folder in VS Code.
2. In `include/config.h`, set your own `TOPIC` and `CMD_TOKEN`.
3. Build the project, then press F1 and choose **Wokwi: Start Simulator**.
4. Install and start Node-RED:
   ```bash
   npm install -g node-red
   node-red
   ```
5. Stop it with Ctrl+C, install the dashboard packages in the `.node-red` folder of your home directory, and start it again:
   ```bash
   cd ~/.node-red
   npm install node-red-dashboard node-red-contrib-web-worldmap
   node-red
   ```
6. Open http://localhost:1880, import `node-red/flows.json`, set the same topic and token, and click **Deploy**.
7. Open the dashboard at http://localhost:1880/ui.

For Telegram alerts, set the `TG_TOKEN` and `TG_CHAT` environment variables before starting Node-RED.

## Using the simulator
Ctrl+click the **DRIVE** button to start moving. Click it once to stop.

| Indicator | Meaning |
|---|---|
| Green LED | Engine enabled |
| Red LED | Engine locked |
| Buzzer | Theft warning |

## Test results
### 1. Normal driving
![Normal driving](screenshots/02_normal_driving.png)

### 2. LOCK received while parked
![Lock received](screenshots/03_lock_received.png)

### 3. Engine locked
![Engine locked](screenshots/04_engine_locked.png)

### 4. Theft alert
![Theft alert](screenshots/05_theft_alert.png)

### 5. Geofence alert
![Geofence alert](screenshots/06_geofence_alert.png)

### 6. Engine unlocked
![Engine unlocked](screenshots/07_engine_unlocked.png)

### 7. Safety: LOCK while driving
![Safety lock](screenshots/08_safety_lock_while_driving.png)

## Limitations
- GPS and vehicle movement are simulated. It has not been tested on a real vehicle.
- The public MQTT broker is for demo only. Real use needs a private broker with TLS and authentication.
- SMS alerts and InfluxDB / Grafana are not included.

## Future scope
- Real NEO-6M GPS and GSM module
- Mobile app
- Secure private broker and database

> **Safety:** A relay on a real vehicle should be fitted only by a qualified auto electrician.
