// q.pot server.
//
// The pots keep using MQTT (the course broker). This server is the only MQTT client
// on the app side: it subscribes to each pot's topic, keeps its latest status, state,
// sensor readings and history in memory, and gives them to the app over plain HTTP.
// Watering commands come from the app already signed with the pot's key (HMAC);
// the server only passes them on, the pot checks the signature itself.
//
// HTTP API (JSON, CORS open):
//   GET  /                          -> {ok, broker}               health check
//   GET  /api/pots?t=<topic>&t=...  -> {<topic>: {online, sensor, state, history, updated}}
//   POST /api/cmd  {topic, cmd}     -> publishes cmd to <topic>/cmd
//
// Web page (same look as the Android app, but real MQTT):
//   GET  /app/...                   -> files of app/www; /app/config.js is made here
//   WS   /mqtt                      -> MQTT over WebSocket, piped byte for byte to the
//                                      broker's TCP port (browsers can't open TCP).

const http = require("http");
const net = require("net");
const fs = require("fs");
const path = require("path");
const mqtt = require("mqtt");
const {WebSocketServer} = require("ws");

const PORT = +process.env.PORT || 3000;
const MQTT_URL = process.env.MQTT_URL || "mqtt://turin.iotserver.uz:2890";
const MQTT_USER = process.env.MQTT_USER || "userTTPU";
const MQTT_PASS = process.env.MQTT_PASS || "";
const TOPIC_PREFIX = process.env.TOPIC_PREFIX || "ttpu/iot/";   // only pots under this prefix
const MAX_POTS = +process.env.MAX_POTS || 200;
const MAX_BRIDGES = +process.env.MAX_BRIDGES || 50;               // open browser MQTT connections
const WEB_DIR = path.resolve(process.env.WEB_DIR || path.join(__dirname, "../app/www"));
const FORGET_AFTER = 24 * 3600e3;                                 // drop a pot nobody asked about for a day

// ---------- MQTT side ----------
const pots = new Map();   // topic -> {online, sensor, state, history, updated, asked}
let brokerUp = false;
let brokerError = "connecting…";   // last reason the broker link is down, shown in the API

const client = mqtt.connect(MQTT_URL, {
  username: MQTT_USER, password: MQTT_PASS,
  clientId: "qpot-server-" + Math.random().toString(16).slice(2, 8),
  reconnectPeriod: 5000, connectTimeout: 10000, clean: true
});
client.on("connect", () => {
  brokerUp = true; brokerError = "";
  console.log("MQTT connected:", MQTT_URL);
  for (const t of pots.keys()) client.subscribe(t + "/#");   // after a reconnect
});
client.on("close", () => {
  if (brokerUp) console.log("MQTT disconnected");
  else if (brokerError === "connecting…") brokerError = "no answer from the broker (timeout: port closed or host unreachable)";
  brokerUp = false;
});
client.on("error", e => { brokerError = e.message; console.log("MQTT error:", e.message); });
client.on("offline", () => { if (!brokerError) brokerError = "no connection to " + MQTT_URL; });
client.on("message", (topic, buf) => {
  const i = topic.lastIndexOf("/"), base = topic.slice(0, i), leaf = topic.slice(i + 1);
  const p = pots.get(base);
  if (!p) return;
  const s = buf.toString();
  if (leaf === "status") p.online = s === "online";
  else if (leaf === "sensor" || leaf === "state" || leaf === "history") {
    try { p[leaf] = JSON.parse(s); } catch { return; }
  } else return;
  p.updated = Date.now();
});

const validTopic = t => typeof t === "string" && t.length <= 100 && t.startsWith(TOPIC_PREFIX)
  && /^[\w\-\/.]+$/.test(t) && !t.endsWith("/");

function watch(topic) {
  let p = pots.get(topic);
  if (!p) {
    if (pots.size >= MAX_POTS) return null;
    p = {online: null, sensor: null, state: null, history: null, updated: 0, asked: 0};
    pots.set(topic, p);
    if (brokerUp) client.subscribe(topic + "/#");   // retained messages arrive right away
  }
  p.asked = Date.now();
  return p;
}
setInterval(() => {
  const old = Date.now() - FORGET_AFTER;
  for (const [t, p] of pots) if (p.asked < old) { pots.delete(t); if (brokerUp) client.unsubscribe(t + "/#"); }
}, 3600e3).unref();

// ---------- HTTP side ----------
function send(res, code, obj) {
  res.writeHead(code, {
    "Content-Type": "application/json", "Cache-Control": "no-store",
    "Access-Control-Allow-Origin": "*", "Access-Control-Allow-Headers": "Content-Type",
    "Access-Control-Allow-Methods": "GET, POST, OPTIONS"
  });
  res.end(JSON.stringify(obj));
}
function readBody(req) {
  return new Promise((ok, fail) => {
    let b = "";
    req.on("data", c => { b += c; if (b.length > 4096) { fail(new Error("too big")); req.destroy(); } });
    req.on("end", () => { try { ok(JSON.parse(b || "{}")); } catch (e) { fail(e); } });
  });
}
// a command must look exactly like the ones the pot accepts
function validCmd(c) {
  if (!c || typeof c !== "object" || typeof c.ts !== "number" || !/^[0-9a-f]{64}$/.test(c.sig || "")) return false;
  if (c.action === "water") return Number.isInteger(c.seconds) && c.seconds > 0 && c.seconds <= 60;
  if (c.action === "auto") return typeof c.on === "boolean";
  if (c.action === "face") return typeof c.mood === "string" && /^[A-Z_]{2,12}$/.test(c.mood);
  if (c.action === "page") return Number.isInteger(c.page) && c.page >= 0 && c.page < 6;
  return c.action === "stop";
}

// ---------- web page ----------
const TYPES = {".html": "text/html; charset=utf-8", ".js": "text/javascript; charset=utf-8",
  ".css": "text/css; charset=utf-8", ".png": "image/png", ".svg": "image/svg+xml",
  ".json": "application/json", ".webmanifest": "application/manifest+json", ".ico": "image/x-icon"};

function webConfig() {
  // credentials come from the server's environment, not from the repo
  return "window.POT_CONFIG = " + JSON.stringify({
    transport: "mqtt", mqttUrl: "", user: MQTT_USER, pass: MQTT_PASS,
    server: "", topic: "ttpu/iot/smartpot", maxSeconds: 20
  }, null, 2) + ";\n";
}
function serveWeb(req, res, rel) {
  if (rel === "" || rel === "/") rel = "/index.html";
  if (rel === "/config.js") {
    res.writeHead(200, {"Content-Type": TYPES[".js"], "Cache-Control": "no-store"});
    return res.end(webConfig());
  }
  const file = path.join(WEB_DIR, path.normalize(decodeURIComponent(rel)).replace(/^([\\/]*\.\.)+/, ""));
  if (!file.startsWith(WEB_DIR + path.sep)) return send(res, 404, {error: "not found"});
  fs.readFile(file, (err, data) => {
    if (err) return send(res, 404, {error: "not found"});
    res.writeHead(200, {"Content-Type": TYPES[path.extname(file)] || "application/octet-stream",
      "Cache-Control": "no-cache"});
    res.end(data);
  });
}

const server = http.createServer(async (req, res) => {
  const url = new URL(req.url, "http://x");
  try {
    if (req.method === "OPTIONS") return send(res, 204, {});
    if (req.method === "GET" && url.pathname === "/app") { res.writeHead(302, {Location: "/app/"}); return res.end(); }
    if (req.method === "GET" && url.pathname.startsWith("/app/")) return serveWeb(req, res, url.pathname.slice(4));
    if (req.method === "GET" && url.pathname === "/" && /text\/html/.test(req.headers.accept || "")) {
      res.writeHead(302, {Location: "/app/"}); return res.end();   // a person in a browser: show the page
    }
    if (req.method === "GET" && url.pathname === "/") return send(res, 200, {ok: true, broker: brokerUp, brokerError: brokerUp ? undefined : brokerError, pots: pots.size});

    if (req.method === "GET" && url.pathname === "/api/pots") {
      const topics = url.searchParams.getAll("t").slice(0, 20);
      if (!topics.length || !topics.every(validTopic)) return send(res, 400, {error: `topics must start with ${TOPIC_PREFIX}`});
      const fresh = topics.filter(t => !pots.has(t));
      topics.forEach(watch);
      if (fresh.length && brokerUp) await new Promise(r => setTimeout(r, 1200));   // let retained data arrive
      const out = {};
      for (const t of topics) {
        const p = pots.get(t);
        out[t] = p ? {online: p.online, sensor: p.sensor, state: p.state, history: p.history, updated: p.updated} : null;
      }
      return send(res, 200, {broker: brokerUp, brokerError: brokerUp ? undefined : brokerError, now: Date.now(), pots: out});
    }

    if (req.method === "POST" && url.pathname === "/api/cmd") {
      const {topic, cmd} = await readBody(req);
      if (!validTopic(topic) || !validCmd(cmd)) return send(res, 400, {error: "bad command"});
      if (!brokerUp) return send(res, 503, {error: "broker offline"});
      client.publish(topic + "/cmd", JSON.stringify(cmd), {qos: 1});
      return send(res, 200, {ok: true});
    }
    send(res, 404, {error: "not found"});
  } catch (e) {
    send(res, 400, {error: "bad request"});
  }
});
// ---------- MQTT over WebSocket -> TCP bridge ----------
const brokerAddr = new URL(MQTT_URL);
const wss = new WebSocketServer({noServer: true, maxPayload: 256 * 1024,
  handleProtocols: protos => protos.has("mqtt") ? "mqtt" : (protos.has("mqttv3.1") ? "mqttv3.1" : false)});
let bridges = 0;

server.on("upgrade", (req, sock, head) => {
  const pathname = new URL(req.url, "http://x").pathname;
  if (pathname !== "/mqtt" || bridges >= MAX_BRIDGES) { sock.destroy(); return; }
  wss.handleUpgrade(req, sock, head, ws => {
    bridges++;
    const tcp = net.connect(+brokerAddr.port || 1883, brokerAddr.hostname);
    const pending = [];
    let open = false, done = false;
    const close = () => {
      if (done) return; done = true; bridges--;
      tcp.destroy(); try { ws.close(); } catch {}
    };
    tcp.on("connect", () => { open = true; pending.forEach(b => tcp.write(b)); pending.length = 0; });
    tcp.on("data", b => { if (ws.readyState === 1) ws.send(b); });
    tcp.on("error", close); tcp.on("close", close);
    ws.on("message", b => { if (open) tcp.write(b); else pending.push(b); });
    ws.on("error", close); ws.on("close", close);
  });
});

server.listen(PORT, () => console.log(`q.pot server on :${PORT}, broker ${MQTT_URL}, prefix ${TOPIC_PREFIX}`));
module.exports = server;
