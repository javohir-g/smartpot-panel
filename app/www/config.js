// Default broker settings. They can be changed in the app: Settings.
// The Android app connects like the pot (mqtt://, port 2890). A browser can only use WebSocket (wss://).
window.POT_CONFIG = {
  url: "mqtt://turin.iotserver.uz:2890",   // Android app: plain MQTT, like the pot. Browser: needs wss://host:port/path
  user: "userTTPU",
  pass: "mqttpass",
  topic: "ttpu/iot/smartpot",   // suggested topic for the first pot
  maxSeconds: 20                // longest watering the app will ask for
};
