// Default broker settings. They can be changed in the app: Settings.
// The browser and the app need the broker's WebSocket (wss) address, not the 1883 port the ESP32 uses.
window.POT_CONFIG = {
  url: "wss://turin.iotserver.uz:PORT/mqtt",
  user: "userTTPU",
  pass: "mqttpass",
  topic: "ttpu/iot/smartpot",   // suggested topic for the first pot
  maxSeconds: 20                // longest watering the app will ask for
};
