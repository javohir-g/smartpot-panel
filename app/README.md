# q.pot mobile app

One app for all your smart pots. Built from the web panel in `docs/`.

**Screens:** intro (first launch, again from Settings) → **My pots** (cards for every pot, "+" to add more) → one pot (face, sensors, watering) → chart of one reading.

Each pot is a separate MQTT topic, the same as `MQTT_BASE_TOPIC` in that pot's `secrets.h`
(for example `ttpu/iot/smartpot`, `ttpu/iot/smartpot2`, ...). Pots and keys are stored only on the phone.

## Broker
The app connects over MQTT WebSocket (`wss://host:port/mqtt`). Set the port in **Settings**
(or in `www/config.js` before building). The ESP32 uses plain port 1883; the phone cannot.

## Run in a browser
```
cd app && npm run serve      # http://localhost:8080
```
Served over https (for example GitHub Pages), it can be installed from the browser menu: "Add to Home screen".

## Android APK
- **GitHub:** every push that changes `app/` runs the *Android app* workflow; download `qpot-debug-apk` from the run.
- **Own PC** (Android Studio, JDK 21): `cd app && npm install && npx cap sync android && npx cap open android`.

After changing files in `www/`, run `npx cap sync android` again.
