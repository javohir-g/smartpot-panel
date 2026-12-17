# q·pot: presentation script and Q&A

Script for the 15-slide deck (about 8–9 minutes), then likely teacher questions with short answers.
Numbers here match the firmware (`include/config.h`, `src/mqtt_link.cpp`) and the server code.

**Before the defence**
- In `include/config.h` set `HAS_PUMP 1` (and `HAS_BATTERY 1` if the battery is connected), then flash. Right now both are `0`, so the pump won't run.
- Charge the phone, open the app, check the pot shows **Online**.
- If you show the web page: open the server address once a minute before (free Render server sleeps and needs 30–60 s to wake up).

---

## Part 1. Script

### 1. Cover: q·pot (~30 s)
Hi everyone. Our project is q·pot, a smart plant pot built on an ESP32-C3.
It checks the soil and the air, waters the plant by itself, shows how the plant feels on a little screen, and talks to your phone.

### 2. Problem (~30 s)
Most house plants don't die from disease. They die because we forget about them.
First the soil is too dry, then we remember and pour in too much water, and when we go away for a weekend nobody waters at all.
So the idea was simple: let the pot remember for us. And at the same time build a full IoT chain, from a sensor in the soil to an app on a phone.

### 3. Meet q·pot (~30 s)
q·pot does three things.
It feels the soil: a soil moisture sensor and an air sensor.
It waters itself: a small pump.
And it tells you how it is: a face on the screen, and a phone app.
Everything runs on one small board, the ESP32-C3 Super Mini.

### 4. Moods (~40 s)
The pot has fifteen moods. If the face is sad, the plant wants water. If it's too hot, too cold or the air is dry, you see that too.
The moods have priorities: a sensor error comes first, then watering, then too wet or thirsty, then temperature and air, and only then happy.
The screen has several pages: sensors, weather, watering, battery and Wi-Fi. You tap the touch button on the pot to flip through them.

### 5. Hardware (~40 s)
The parts are cheap: the ESP32-C3 board, a 1.9-inch ST7789 screen, a capacitive soil sensor, a DHT11 for air temperature and humidity, a TTP223 touch button, and an MX1508 driver with a small pump.
We chose a capacitive soil sensor on purpose: the cheap resistive ones rust in wet soil within weeks.
The soil sensor is on an ADC1 pin, because ADC2 can't be used while Wi-Fi is on.

### 6. Design (~30 s)
The body is designed for 3D printing. It has five parts: the body, the planter insert, a shelf for the electronics, the base plate and the pump.
All the wires are hidden inside, and the screen looks out through a window on the front.

### 7. Power (~30 s)
The pot is powered from USB, 5 volts, so any phone charger works.
There is also an 18650 battery as a backup, and its charge is shown on the screen.
Wi-Fi and the screen are always on, so this version is meant for a wall socket.
The pump starts softly, over 300 milliseconds, so the board doesn't reset when the motor starts.

### 8. How it talks (~50 s)
The most important idea: the pot thinks for itself. All decisions, like when to water, are made on the ESP32 itself. This is edge computing.
The pot sends its data to the course MQTT broker. Our small server listens to the broker and keeps the latest data of every pot. The phone app asks the server and shows all your pots.
And if the internet goes down, the pot keeps working: it still measures, still waters and still shows its face. Only the app stops updating.

### 9. MQTT (~50 s)
We use MQTT, a publish/subscribe protocol. Nobody talks to anybody directly, everyone just uses topic names.
The pot publishes to `status`, `state`, `sensor` and `history`, and listens on `cmd` for commands.
Sensor data goes with QoS 0: a new reading comes every 5 seconds, so if one is lost the next one replaces it.
Commands go with QoS 1, because "water" must arrive.
We use retained messages, so a new app immediately gets the last data, and a last will: if the pot loses power, the broker publishes "offline" in about 20 seconds.

### 10. App (~40 s)
The app is for Android. One app shows all your pots, each with its own card, face and numbers.
On first launch there is a short intro. To add a pot you hold the pot's button, a QR code appears on its screen, and you scan it with the app. The QR holds the pot's name, its topic and its secret key.

### 11. Why a server (~40 s)
Why do we need a server at all? The pot speaks MQTT over plain TCP, but a phone app or a browser can't open plain TCP connections, and the course broker has no WebSocket port.
So our small Node.js server sits in the middle. It keeps the latest numbers for the app and passes "water" commands back to the pot. It runs for free on Render.
For the web version the server also works as a bridge: the browser speaks MQTT over WebSocket to the server, and the server forwards it to the broker unchanged.

### 12. Safety (~50 s)
The broker password is public: every student in the course uses the same one. So anyone could publish to our topic.
That's why every command is signed with HMAC-SHA256 and a secret key that only the pot and the owner's phone know. No key, no water.
Every command also has a timestamp. The pot rejects commands older than about two minutes, and commands that aren't newer than the last one, so a recorded command can't be replayed.
What's still to fix: there is no TLS yet, the local web panel has no PIN, and all devices share one broker login.

### 13. In numbers (~40 s)
Automatic watering starts when soil moisture drops below 35 percent.
One watering lasts at most 20 seconds, always: a command asking for more is rejected. After watering the pot waits 30 minutes so the water can soak in, so it never floods the plant.
It reports every 5 seconds and keeps 24 hours of history: 288 points, one every 5 minutes.

### 14. Results (~40 s)
So far everything works on a real board: the faces, the sensors, automatic watering, MQTT, the phone app, QR pairing and the server.
Next we want to add a water level sensor for the tank, TLS, and over-the-air updates.
And it scales: each pot has its own topic and key, so adding one more pot is just one more QR scan.
*(If possible, show it live now: the face on the pot and the same pot in the app.)*

### 15. Thanks (~10 s)
Thank you! Questions? The pot is listening.

---

## Part 2. Questions and answers

### Architecture and IoT

**1. Where is the "intelligence": on the device or in the cloud?**
On the device. The ESP32 reads the sensors and decides when to water. The broker and the server only carry and store messages. This is edge computing: the pot works even without the internet.

**2. What happens if Wi-Fi or the internet goes down?**
The pot keeps measuring, keeps watering automatically and keeps showing its face. It reconnects to Wi-Fi and to the broker by itself. The app shows the pot as offline (thanks to the last will message) until it comes back.

**3. Why ESP32-C3?**
It's cheap, small, has Wi-Fi built in, and has enough pins and memory for the screen, sensors and MQTT.

**4. Why MQTT and not HTTP between the pot and the server?**
MQTT keeps one connection open and pushes data instantly in both directions. The pot doesn't need to run a server or poll. It's light for a microcontroller, and it gives us QoS, retained messages and last will for free.

**5. What is a broker?**
A server that receives messages on topics and delivers them to everyone subscribed to those topics. Publishers and subscribers never talk directly and don't need to know about each other.

### MQTT details

**6. Which topics do you use?**
Base topic `ttpu/iot/smartpot`. The pot publishes `/status` (online/offline), `/sensor` (readings), `/state` (mood, settings), `/history` (24 h), and subscribes to `/cmd` for commands.

**7. Which QoS and why?**
QoS 0 for sensor data: a new reading comes every 5 s, so a lost one doesn't matter. QoS 1 for commands: they must arrive. QoS 2 isn't needed, because our timestamp check already ignores duplicates.

**8. What are retained messages for?**
The broker keeps the last message on a topic and gives it to every new subscriber at once. So when you open the app, you see the data immediately instead of waiting for the next reading.

**9. What is the last will?**
A message the pot registers when it connects. If the pot disappears without saying goodbye, the broker publishes it for the pot: `status = offline`. Keep-alive is 15 s, so it happens in about 20 s.

**10. How big are the messages?**
JSON. Sensor data is about 75 bytes, state about 140 bytes, every 5 s. The 24-hour history is about 5 KB, sent every 5 minutes, so we raised the MQTT buffer to 8 KB.

### App and server

**11. Why do you need your own server if you have a broker?**
Phones and browsers can't open a plain TCP connection to port 2890, and the course broker has no WebSocket port. The server connects to the broker over TCP and gives the app a simple HTTPS API: `GET /api/pots` for data and `POST /api/cmd` for commands.

**12. How does the web page work over MQTT then?**
The server has a WebSocket-to-TCP bridge at `/mqtt`. The browser speaks normal MQTT over WebSocket to our server, and the server forwards the bytes to the broker unchanged. For the broker the page is just another MQTT client.

**13. Can the server fake a watering command?**
No. Commands are signed in the app with the pot's secret key. The server only passes them on and doesn't know the key. The pot checks the signature itself.

**14. How is a pot added to the app?**
Long press on the pot's button shows a QR code with a link `qpot://add?n=<name>&t=<topic>&k=<key>`. The app scans it and saves the pot. Pots are stored only on the phone.

**15. How many pots can the system handle?**
Each pot has its own topic and key, and the firmware doesn't change. The broker scales by topics. Our server keeps up to 200 pots in memory. A real product would add a device registry, automatic key issuing and over-the-air updates.

### Security

**16. The broker password is public. How is that safe?**
Anyone can read our data, but nobody can control the pot. Every command is signed with HMAC-SHA256 using a secret `DEVICE_TOKEN`. Without the key the signature is wrong and the pot ignores the command.

**17. What stops someone from recording a command and sending it again?**
Each command contains a timestamp inside the signed text. The pot accepts it only if it's within about ±2 minutes and newer than the last accepted one. The last timestamp is saved in flash, so a reboot doesn't help an attacker.

**18. Could someone change "water 4 seconds" to "water 60 seconds"?**
No. The seconds are part of the signed text (`water:4:<timestamp>`), so changing them breaks the signature. And the pot rejects any command over 20 s anyway.

**19. Where is the secret key stored?**
In `secrets.h` on the device, which is in `.gitignore`, so it's not in the repository. In the app it's stored only on the phone.

**20. What are the weak points?**
No TLS yet: traffic on port 2890 can be read on the network (fix: TLS on port 8883). The local web panel has no PIN (fix: add one). All course devices share one broker account (fix: a separate account and access rules per device).

### Hardware and power

**21. Why a capacitive soil sensor?**
Resistive sensors pass current through the soil and their contacts corrode quickly. A capacitive one is covered with a coating and doesn't touch the water directly, so it lasts.

**22. How do you convert the soil reading to percent?**
The raw ADC value is mapped between two calibration points: about 3000 in dry soil (0 %) and about 1300 in water (100 %). These can be recalibrated for a specific sensor.

**23. Why is the soil sensor on GPIO1?**
GPIO1 is on ADC1. ADC2 can't be used while Wi-Fi is on.

**24. Why doesn't the board reset when the pump starts?**
The pump starts softly: PWM ramps up to 80 % over 300 ms, and a 470 µF capacitor smooths the voltage. We also replaced the L298N with an MX1508, which is smaller and has almost no voltage drop. A 10 kΩ pull-down keeps the pump off during boot.

**25. How long does it work on the battery?**
Battery life ≈ battery capacity (mAh) ÷ average current (mA). Wi-Fi and the screen are always on, so this version is designed for USB power. A battery version would need deep sleep and turning the screen off between readings.

### Logic and data

**26. How does automatic watering decide?**
If auto mode is on and soil moisture is below 35 %, it waters for 4 seconds (default), then waits 30 minutes before it can water again, so the water has time to soak in.

**27. What protects the plant from flooding?**
Three things: a hard limit of 20 s per watering, the 30-minute cooldown, and the 35 % threshold: if the soil is wetter than that, automatic watering simply doesn't start.

**28. How is the history stored?**
In RAM: 288 points, one every 5 minutes, which is 24 hours. It's lost on reboot. Next step: save it to flash or to a database on the server.

**29. How often are sensors read and data sent?**
Sensors are read every 2 seconds, and data is published every 5 seconds.

**30. What would you improve first?**
A water level sensor for the tank, TLS, a DHT22 instead of DHT11 for better accuracy, and over-the-air firmware updates.
