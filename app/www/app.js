"use strict";
// q.pot mobile app: intro -> list of pots -> one pot -> chart of one reading.
// ---------- Device pixel font (include/ui_icons.h, PIX_FONT 5x7) ----------
const PF = {'0':[5,[14, 17, 19, 21, 25, 17, 14]],'1':[3,[8, 24, 8, 8, 8, 8, 28]],'2':[5,[14, 17, 1, 2, 4, 8, 31]],'3':[5,[31, 2, 4, 2, 1, 17, 14]],'4':[5,[2, 6, 10, 18, 31, 2, 2]],'5':[5,[31, 16, 30, 1, 1, 17, 14]],'6':[5,[6, 8, 16, 30, 17, 17, 14]],'7':[5,[31, 1, 2, 4, 8, 8, 8]],'8':[5,[14, 17, 17, 14, 17, 17, 14]],'9':[5,[14, 17, 17, 15, 1, 2, 12]],':':[1,[0, 16, 0, 0, 0, 16, 0]],'.':[1,[0, 0, 0, 0, 0, 0, 16]],'-':[3,[0, 0, 0, 28, 0, 0, 0]],'~':[4,[0, 0, 0, 30, 0, 0, 0]],'%':[5,[25, 25, 2, 4, 8, 19, 19]],'^':[4,[12, 18, 18, 12, 0, 0, 0]],'/':[5,[1, 2, 2, 4, 8, 8, 16]],'!':[1,[16, 16, 16, 16, 16, 0, 16]],'_':[4,[0, 0, 0, 0, 0, 0, 30]],'+':[3,[0, 0, 8, 28, 8, 0, 0]],'A':[5,[14, 17, 17, 31, 17, 17, 17]],'B':[5,[30, 17, 17, 30, 17, 17, 30]],'C':[5,[14, 17, 16, 16, 16, 17, 14]],'D':[5,[30, 17, 17, 17, 17, 17, 30]],'E':[5,[31, 16, 16, 30, 16, 16, 31]],'F':[5,[31, 16, 16, 30, 16, 16, 16]],'G':[5,[14, 17, 16, 23, 17, 17, 15]],'H':[5,[17, 17, 17, 31, 17, 17, 17]],'I':[3,[28, 8, 8, 8, 8, 8, 28]],'J':[5,[7, 2, 2, 2, 2, 18, 12]],'K':[5,[17, 18, 20, 24, 20, 18, 17]],'L':[5,[16, 16, 16, 16, 16, 16, 31]],'M':[5,[17, 27, 21, 21, 17, 17, 17]],'N':[5,[17, 17, 25, 21, 19, 17, 17]],'O':[5,[14, 17, 17, 17, 17, 17, 14]],'P':[5,[30, 17, 17, 30, 16, 16, 16]],'Q':[5,[14, 17, 17, 17, 21, 18, 13]],'R':[5,[30, 17, 17, 30, 20, 18, 17]],'S':[5,[15, 16, 16, 14, 1, 1, 30]],'T':[5,[31, 4, 4, 4, 4, 4, 4]],'U':[5,[17, 17, 17, 17, 17, 17, 14]],'V':[5,[17, 17, 17, 17, 17, 10, 4]],'W':[5,[17, 17, 17, 21, 21, 21, 10]],'X':[5,[17, 17, 10, 4, 10, 17, 17]],'Y':[5,[17, 17, 10, 4, 4, 4, 4]],'Z':[5,[31, 1, 2, 4, 8, 16, 31]]};
function pix(s, k = 4) {
  let x = 0, d = "";
  for (const ch of String(s).toUpperCase()) {
    const g = PF[ch];
    if (g) g[1].forEach((row, r) => {
      let b = (row << 3) & 255; b |= b >> 1;
      for (let c = 0; c <= g[0]; c++) if (b & (0x80 >> c)) d += `M${x + c} ${r}h1v1h-1z`;
    });
    x += (g ? g[0] + 1 : 3) + 1;
  }
  const w = Math.max(1, x - 1);
  return `<svg class="px" viewBox="0 0 ${w} 7" width="${w * k}" height="${7 * k}" aria-label="${s}"><path d="${d}"/></svg>`;
}

const $ = id => document.getElementById(id);
const esc = s => String(s).replace(/[&<>"]/g, c => ({"&": "&amp;", "<": "&lt;", ">": "&gt;", '"': "&quot;"}[c]));
// localStorage can be missing (private mode); then nothing is saved
const LS = (() => { try { localStorage.getItem("x"); return localStorage; } catch { return {}; } })();
const readJSON = (k, def) => { try { const v = JSON.parse(LS[k] || "null"); return v == null ? def : v; } catch { return def; } };

// ---------- Settings: the q.pot server ----------
// The app talks only to the q.pot server (server/ folder) over HTTPS.
// The server is the one that talks MQTT to the pots.
const C = window.POT_CONFIG;
const cleanUrl = u => String(u || "").trim().replace(/\/+$/, "");
const okUrl = u => /^https?:\/\/[^\s\/]+/i.test(u);
let serverUrl = cleanUrl(LS.server || C.server);
if (!okUrl(serverUrl)) serverUrl = cleanUrl(C.server);
// Web page served by the q.pot server: talk real MQTT (over its /mqtt WebSocket bridge).
const MQTT_MODE = C.transport === "mqtt";
const serverReady = () => MQTT_MODE || okUrl(serverUrl);
let brokerUp = true;      // the server's own link to the pots

// ---------- Pots: any number, each on its own MQTT topic ----------
let pots = readJSON("pots", []);
if (!Array.isArray(pots)) pots = [];
pots = pots.filter(p => p && p.topic);
let potI = -1;                                  // open pot, -1 = home
const savePots = () => { LS.pots = JSON.stringify(pots); };
const data = {};                                // id -> {st, sensor, online, hist}
const D = p => data[p.id] || (data[p.id] = {st: {}, sensor: {}, online: null, hist: null});
const pot = () => pots[potI];
let st = {}, sensor = {}, online = null, hist = null, connected = false, pending = null;
let cur = null, hours = 6;
function sync() { const d = pot() ? D(pot()) : {st: {}, sensor: {}, online: null, hist: null}; st = d.st; sensor = d.sensor; online = d.online; hist = d.hist; }

const MOOD_EN = {HAPPY:"Happy", LOVE:"Loved", NEUTRAL:"Okay", THIRSTY:"Thirsty", DRINKING:"Drinking", TOO_WET:"Too wet",
  HOT:"Too hot", COLD:"Too cold", DARK:"Too dark", TOO_BRIGHT:"Too bright", DRY_AIR:"Dry air", TANK_EMPTY:"Tank empty",
  SLEEP:"Sleeping", ERROR:"Sensor error", HELLO:"Hello!"};
const statusOf = d => !connected ? (MQTT_MODE ? "No broker" : serverReady() ? "No server" : "Set up server") : !brokerUp ? "Server offline" : d.online === false ? "Offline"
  : d.online ? (MOOD_EN[d.st.mood] || "Online") : "Waiting…";
const isLive = d => connected && d.online === true;

// ---------- Screens and the back button (Android back = browser history) ----------
function show(view) {
  $("home").hidden = view !== "home";
  $("pot").hidden = view !== "pot";
  $("detail").hidden = view !== "detail";
  window.scrollTo(0, 0);
}
function route(s) {
  s = s || {};
  const i = pots.findIndex(p => p.id === s.pot);
  if (i < 0) { potI = -1; cur = null; sync(); show("home"); renderHome(); return; }
  if (i !== potI) { clearTimeout(pending); pending = null; note(""); }
  potI = i; sync();
  cur = META[s.k] ? s.k : null;
  if (cur) { show("detail"); unscrub(); drawDetail(); } else { show("pot"); render(); }
}
const go = s => { history.pushState(s, ""); route(s); };
window.addEventListener("popstate", e => { if (scanStream) stopScan(); route(e.state); });

// ---------- Intro ----------
const SLIDES = document.querySelectorAll(".slide").length;
let slideI = 0;
function showIntro() {
  $("intro").hidden = false; slideI = 0; $("slides").scrollLeft = 0; introUI();
  $("iSoil").innerHTML = pix("61%", 3); $("iTemp").innerHTML = pix("24^", 3);
}
function introUI() {
  $("idots").innerHTML = Array.from({length: SLIDES}, (_, i) => `<i class="${i === slideI ? "on" : ""}"></i>`).join("");
  $("introNext").textContent = slideI === SLIDES - 1 ? "Get started" : "Next";
  $("introSkip").style.visibility = slideI === SLIDES - 1 ? "hidden" : "";
}
$("slides").addEventListener("scroll", () => {
  const i = Math.round($("slides").scrollLeft / $("slides").clientWidth);
  if (i !== slideI) { slideI = i; introUI(); }
}, {passive: true});
function endIntro() {
  LS.introDone = "1"; $("intro").hidden = true;
}
$("introNext").onclick = () => slideI < SLIDES - 1
  ? $("slides").scrollTo({left: (slideI + 1) * $("slides").clientWidth, behavior: "smooth"}) : endIntro();
$("introSkip").onclick = endIntro;

// ---------- Home: cards of all pots ----------
const PLUS = '<svg viewBox="0 0 24 24"><path d="M12 5v14M5 12h14"/></svg>';
function renderHome() {
  $("count").textContent = pots.length ? pots.length + (pots.length === 1 ? " pot" : " pots") : "";
  $("empty").hidden = pots.length > 0;
  $("grid").hidden = !pots.length;
  const warn = !serverReady() ? "Set the q.pot server address in Settings."
    : !pots.length ? ""
    : !connected ? (lastPollErr || (MQTT_MODE ? "Connecting to the MQTT broker…" : "Can't reach the q.pot server. Check the internet or Settings."))
    : !brokerUp ? "The server can't reach the pots right now." : "";
  $("brokerWarn").hidden = !warn; $("brokerWarnT").textContent = warn;
  // build cards once per pot, then only update text, so the face canvases keep running
  const ids = pots.map(p => p.id).join(",");
  if ($("grid").dataset.ids !== ids) {
    $("grid").dataset.ids = ids;
    $("grid").innerHTML = pots.map((p, i) => `<button class="card" data-i="${i}">
      <span class="scrn"><canvas width="170" height="170" data-face="${p.id}"></canvas><span class="dt"></span></span>
      <b></b><span class="mo"></span><span class="rd"><span></span><span class="lav"></span><span class="lav"></span></span></button>`).join("")
      + `<button class="card add" id="addCard"><i>${PLUS}</i>Add pot</button>`;
    $("addCard").onclick = () => editPot(-1);
  }
  pots.forEach((p, i) => {
    const c = $("grid").children[i], d = D(p), live = isLive(d);
    c.querySelector(".dt").className = "dt" + (live ? " ok" : connected && d.online === false ? " bad" : "");
    c.querySelector("b").textContent = p.name;
    c.querySelector(".mo").textContent = statusOf(d);
    const s = d.sensor, r = c.querySelectorAll(".rd span");
    const v = (x, u, n = 0) => live && x != null ? pix(Number(x).toFixed(n) + u, 2) : "—";
    r[0].innerHTML = v(s.soil, "%"); r[1].innerHTML = v(s.temperature, "^"); r[2].innerHTML = v(s.humidity, "%");
  });
}
$("grid").onclick = e => { const c = e.target.closest(".card[data-i]"); if (c) go({pot: pots[+c.dataset.i].id}); };
$("addTop").onclick = $("addFirst").onclick = () => editPot(-1);
$("brokerWarn").onclick = () => openSettings();

// ---------- One pot ----------
const num = (v, unit, d = 0) => v == null ? "—" : pix(Number(v).toFixed(d) + unit, 4);
function render() {
  if (potI < 0) { renderHome(); return; }
  const d = D(pot()), live = isLive(d);
  $("dot").className = live ? "ok" : connected && online === false ? "bad" : "";
  $("stTxt").textContent = !connected ? (MQTT_MODE ? "No broker" : "No server") : online === false ? "Offline" : online ? "Online" : "Waiting…";
  $("potName").textContent = pot().name;
  $("dots").innerHTML = pots.length > 1 ? pots.map((_, i) => `<i class="${i === potI ? "on" : ""}"></i>`).join("") : "";
  $("soil").innerHTML = num(sensor.soil, "%");
  $("temp").innerHTML = num(sensor.temperature, "^", 1);
  $("hum").innerHTML = num(sensor.humidity, "%");
  const low = sensor.soil != null && st.threshold != null && sensor.soil < st.threshold;
  $("tSoil").classList.toggle("low", low);
  $("soilL").textContent = low ? "Needs water!" : "Now";
  sparks();
  if (cur) drawDetail();
  const TANK = "Refill the water tank!";
  if (st.mood === "TANK_EMPTY" && !pending && !$("note").dataset.t) note(TANK);
  else if (st.mood !== "TANK_EMPTY" && $("note").dataset.t === TANK) note("");
  $("water").disabled = !(live && st.pumpAvailable);
  $("water").textContent = st.pumping ? "Stop" : "Water now";
  $("water").classList.toggle("stop", !!st.pumping);
  $("wSub").textContent = st.pumping ? "Watering…"
    : live && st.pumpAvailable === false ? "No pump"
    : st.pumpSeconds ? st.pumpSeconds + " seconds" : "—";
  $("heroMood").textContent = live && st.mood ? (MOOD_EN[st.mood] || st.mood) : statusOf(d);
  renderCtl(live);
  $("auto").disabled = !live;
  $("auto").setAttribute("aria-checked", st.auto ? "true" : "false");
  $("aSub").textContent = st.threshold != null ? `When soil drops below ${st.threshold}%` : "When the soil gets dry";
}
const ICO = {warn:'<path d="M10 1.7 19.2 18H.8zM9 7v5h2V7zm0 6.5v2h2v-2z"/>',ok:'<path d="M10 1a9 9 0 1 0 0 18 9 9 0 0 0 0-18zm-1.2 13L4.6 9.8l1.4-1.4 2.8 2.8 5.2-5.2 1.4 1.4z"/>'};
$("note").onclick = () => $("note").classList.contains("err") && askKey().then(() => note(""));
function note(t, err, ok) {
  $("note").innerHTML = t ? `<svg viewBox="0 0 20 20" aria-hidden="true">${ok ? ICO.ok : ICO.warn}</svg><span></span>` : "";
  if (t) $("note").lastChild.textContent = t;
  $("note").dataset.t = t;
  $("note").className = "banner" + (t ? " show" : "") + (err ? " err" : "") + (ok ? " ok" : "");
}
$("potBack").onclick = () => history.state && history.state.pot ? history.back() : route(null);
$("potEdit").onclick = () => editPot(potI);

// ---------- Data from the q.pot server (polling every few seconds) ----------
const POLL_MS = 4000;
let pollTimer = 0, polling = false, lastPollErr = "";
async function api(path, opts) {
  const ctl = new AbortController(), t = setTimeout(() => ctl.abort(), 15000);   // free servers wake up slowly
  try {
    const r = await fetch(serverUrl + path, {...opts, signal: ctl.signal, cache: "no-store"});
    const j = await r.json().catch(() => ({}));
    if (!r.ok) throw new Error(j.error || "HTTP " + r.status);
    return j;
  } finally { clearTimeout(t); }
}
async function poll() {
  if (MQTT_MODE) return mqttSub();
  clearTimeout(pollTimer);
  if (polling) return;
  if (!serverReady() || !pots.length || document.hidden) { if (!serverReady()) connected = false; render(); pollTimer = setTimeout(poll, POLL_MS); return; }
  polling = true;
  try {
    const q = [...new Set(pots.map(p => p.topic))].map(t => "t=" + encodeURIComponent(t)).join("&");
    const j = await api("/api/pots?" + q);
    connected = true; lastPollErr = ""; brokerUp = j.broker !== false;
    pots.forEach(p => {
      const r = j.pots && j.pots[p.topic]; if (!r) return;
      const d = D(p), before = JSON.stringify(d.st);
      d.online = r.online;
      if (r.sensor) d.sensor = r.sensor;
      if (r.state) d.st = r.state;
      if (r.history) { try { d.hist = toHist(r.history); } catch {} }
      if (p === pot() && pending && JSON.stringify(d.st) !== before) {
        clearTimeout(pending); pending = null; note("Done", false, true); setTimeout(() => !pending && note(""), 2000);
      }
    });
  } catch (e) {
    connected = false;
    lastPollErr = /topics must start/.test(e.message) ? "The server doesn't accept this pot's topic: " + e.message : "";
  }
  polling = false;
  sync(); render();
  pollTimer = setTimeout(poll, POLL_MS);
}
function restartPoll() { connected = false; lastPollErr = ""; render(); poll(); }
const subAll = () => poll();                      // a pot was added or changed: ask right away
document.addEventListener("visibilitychange", () => { if (!document.hidden && !MQTT_MODE) poll(); });

// ---------- Real MQTT (web page mode): one connection for all pots ----------
let mq = null, mqSubbed = new Set();
function mqttStart() {
  const url = C.mqttUrl || (location.protocol === "https:" ? "wss://" : "ws://") + location.host + "/mqtt";
  mq = mqtt.connect(url, {
    username: C.user || undefined, password: C.pass || undefined,
    clientId: "qpot-web-" + Math.random().toString(16).slice(2, 10),
    reconnectPeriod: 3000, connectTimeout: 10000, clean: true, keepalive: 30
  });
  mq.on("connect", () => { connected = true; mqSubbed = new Set(); mqttSub(); render(); });
  mq.on("close", () => { if (connected) { connected = false; render(); } });
  mq.on("offline", () => { connected = false; render(); });
  mq.on("error", e => console.warn("MQTT:", e.message));
  mq.on("message", onMessage);
}
function mqttSub() {                              // follow exactly the topics of the saved pots
  if (!mq) return mqttStart();
  if (!mq.connected) return render();
  const want = new Set(pots.map(p => p.topic));
  for (const t of mqSubbed) if (!want.has(t)) { mq.unsubscribe(t + "/#"); mqSubbed.delete(t); }
  for (const t of want) if (!mqSubbed.has(t)) { mq.subscribe(t + "/#", {qos: 0}); mqSubbed.add(t); }
  render();
}
function onMessage(topic, buf) {
  const s = buf.toString(), i = topic.lastIndexOf("/"), base = topic.slice(0, i), leaf = topic.slice(i + 1);
  pots.filter(p => p.topic === base).forEach(p => {
    const d = D(p);
    if (leaf === "status") d.online = s === "online";
    else if (leaf === "sensor") { try { d.sensor = JSON.parse(s); } catch {} }
    else if (leaf === "history") { try { d.hist = toHist(JSON.parse(s)); } catch {} }
    else if (leaf === "state") {
      try { d.st = JSON.parse(s); } catch {}
      if (p === pot() && pending) { clearTimeout(pending); pending = null; note("Done", false, true); setTimeout(() => !pending && note(""), 2000); }
    }
  });
  sync(); render();
}

// ---------- Signed commands (same HMAC-SHA256 as the firmware) ----------
const enc = new TextEncoder();
async function sign(msg) {
  const key = await crypto.subtle.importKey("raw", enc.encode(pot().key), {name: "HMAC", hash: "SHA-256"}, false, ["sign"]);
  const sig = await crypto.subtle.sign("HMAC", key, enc.encode(msg));
  return [...new Uint8Array(sig)].map(b => b.toString(16).padStart(2, "0")).join("");
}
async function send(cmd, text) {
  if (!pot().key && !(await askKey())) return;
  const ts = Date.now();
  const str = cmd.action === "water" ? `water:${cmd.seconds}:${ts}` : cmd.action === "auto" ? `auto:${cmd.on ? 1 : 0}:${ts}`
    : cmd.action === "face" ? `face:${cmd.mood}:${ts}` : cmd.action === "page" ? `page:${cmd.page}:${ts}` : `stop:${ts}`;
  try {
    const full = {...cmd, ts, sig: await sign(str)};
    if (MQTT_MODE) {
      if (!mq || !mq.connected) throw new Error("no connection to the broker");
      mq.publish(pot().topic + "/cmd", JSON.stringify(full), {qos: 1});
    } else await api("/api/cmd", {method: "POST", headers: {"Content-Type": "application/json"},
      body: JSON.stringify({topic: pot().topic, cmd: full})});
  } catch (e) { note("Couldn't send: " + e.message, true); return; }
  note(text);
  if (!MQTT_MODE) setTimeout(poll, 1500);
  clearTimeout(pending);
  pending = setTimeout(() => { pending = null; note("The pot didn’t respond. Tap to check the control key.", true); }, 6000);
}
function askKey() {
  return new Promise(res => {
    $("keyIn").value = pot().key || "";
    $("keyP").textContent = `Enter the DEVICE_TOKEN of ${pot().name}. It is stored only on this device.`;
    $("dlg").onclose = () => {
      const v = $("keyIn").value.trim();
      if ($("dlg").returnValue === "ok" && v) { pot().key = v; savePots(); res(true); } else res(false);
    };
    $("dlg").returnValue = "";
    $("dlg").showModal();
  });
}
$("water").onclick = () => st.pumping ? send({action: "stop"}, "Stopping…")
  : send({action: "water", seconds: Math.min(st.pumpSeconds || 4, C.maxSeconds || 20)}, "Watering started…");
// ---------- Buttons for the pot screen: a face for 15 s, or which widget it shows ----------
const FACE_BTNS = [["HAPPY", "😊"], ["LOVE", "🥰"], ["NEUTRAL", "😐"], ["THIRSTY", "🥺"], ["HOT", "🥵"],
  ["COLD", "🥶"], ["SLEEP", "😴"], ["HELLO", "👋"]];
const PAGE_BTNS = ["Sensors", "Clock", "Weather", "Plant", "Battery", "Wi-Fi"];   // same order as Page in the firmware
FACE_BTNS.forEach(([m, e]) => {
  const b = document.createElement("button");
  b.className = "cb emo"; b.textContent = e; b.dataset.mood = m; b.setAttribute("aria-label", MOOD_EN[m] || m);
  b.onclick = () => send({action: "face", mood: m}, `Showing ${e} for 15 seconds…`);
  $("faceBtns").appendChild(b);
});
PAGE_BTNS.forEach((n, i) => {
  const b = document.createElement("button");
  b.className = "cb"; b.textContent = n; b.dataset.page = i;
  b.onclick = () => send({action: "page", page: i}, `Switching to ${n}…`);
  $("pageBtns").appendChild(b);
});
function renderCtl(live) {
  document.querySelectorAll("#faceBtns .cb").forEach(b => { b.disabled = !live; b.setAttribute("aria-pressed", live && st.mood === b.dataset.mood ? "true" : "false"); });
  document.querySelectorAll("#pageBtns .cb").forEach(b => { b.disabled = !live; b.setAttribute("aria-pressed", live && st.page === +b.dataset.page ? "true" : "false"); });
}
$("auto").onclick = () => send({action: "auto", on: !st.auto}, st.auto ? "Turning auto-watering off…" : "Turning auto-watering on…");

// ---------- History and charts ----------
const META = {
  soil: {name: "Soil moisture", unit: "%", d: 0, color: "--c-soil", live: () => sensor.soil},
  temp: {name: "Temperature", unit: "°C", d: 1, color: "--c-temp", live: () => sensor.temperature},
  hum:  {name: "Air humidity", unit: "%", d: 0, color: "--c-hum", live: () => sensor.humidity}};
const css = v => getComputedStyle(document.documentElement).getPropertyValue(v).trim();
const PU = u => u === "°C" ? "^C" : u;
const fmt = (v, k) => v == null ? "—" : Number(v).toFixed(META[k].d);
const hhmm = t => new Date(t).toLocaleTimeString("en-GB", {hour: "2-digit", minute: "2-digit", hour12: false});
function toHist(j) {
  const base = j.now ? j.now * 1000 : Date.now();
  return {t: j.ago.map(a => base - a * 1000), soil: j.soil, temp: j.temp, hum: j.hum};
}
function series(k, h) {
  const from = Date.now() - h * 3600e3, pts = [];
  if (hist) hist.t.forEach((t, i) => { const v = hist[k][i]; if (t >= from && v != null) pts.push([t, v]); });
  const lv = META[k].live();
  if (lv != null && connected && online) pts.push([Date.now(), lv]);
  return pts;
}
function pathOf(pts, x, y) { return pts.map((p, i) => (i ? "L" : "M") + x(p[0]).toFixed(1) + " " + y(p[1]).toFixed(1)).join(""); }
function range(pts, pad) {
  let lo = Math.min(...pts.map(p => p[1])), hi = Math.max(...pts.map(p => p[1]));
  if (hi - lo < pad) { const m = (hi + lo) / 2; lo = m - pad / 2; hi = m + pad / 2; }
  return [lo, hi];
}
function sparks() {
  [["soil", "spSoil"], ["temp", "spTemp"], ["hum", "spHum"]].forEach(([k, id]) => {
    const pts = series(k, 6), el = $(id);
    if (pts.length < 2) { el.innerHTML = ""; return; }
    const t0 = pts[0][0], t1 = pts[pts.length - 1][0], [lo, hi] = range(pts, k === "temp" ? 2 : 6);
    el.innerHTML = `<path stroke="#141414" d="${pathOf(pts, t => (t - t0) / (t1 - t0 || 1) * 64, v => 22 - (v - lo) / (hi - lo) * 20)}"/>`;
  });
}
const W = 340, H = 220, L = 30, R = 8, TOP = 34, B = 22;
let geom = null;
function drawDetail() {
  const k = cur, m = META[k], pts = series(k, hours), col = css(m.color), svg = $("chart");
  $("dTitle").textContent = `${m.name} · ${pot().name}`;
  const lv = m.live();
  $("dNow").innerHTML = lv == null ? "—" : pix(fmt(lv, k) + PU(m.unit), 6);
  $("dNowL").textContent = k === "soil" && st.threshold != null && lv != null && lv < st.threshold ? "needs water" : "now";
  const vals = pts.map(p => p[1]);
  $("dMin").innerHTML = vals.length ? pix(fmt(Math.min(...vals), k) + PU(m.unit), 2.5) : "—";
  $("dMax").innerHTML = vals.length ? pix(fmt(Math.max(...vals), k) + PU(m.unit), 2.5) : "—";
  $("dAvg").innerHTML = vals.length ? pix(fmt(vals.reduce((a, b) => a + b, 0) / vals.length, k) + PU(m.unit), 2.5) : "—";
  if (pts.length < 2) {
    geom = null;
    svg.innerHTML = `<text class="empty" x="${W / 2}" y="${H / 2}" text-anchor="middle">${hist ? "No data for this period" : "History hasn’t arrived yet"}</text>`;
    return;
  }
  const t1 = Date.now(), t0 = t1 - hours * 3600e3;
  let [lo, hi] = range(pts, k === "temp" ? 4 : 10);
  if (k === "soil" && st.threshold != null) { lo = Math.min(lo, st.threshold - 5); hi = Math.max(hi, st.threshold + 5); }
  const span = hi - lo, step = Math.pow(10, Math.floor(Math.log10(span / 3)));
  const tick = [1, 2, 5, 10].map(s => s * step).find(s => span / s <= 4);
  lo = Math.floor(lo / tick) * tick; hi = Math.ceil(hi / tick) * tick;
  const x = t => L + (t - t0) / (t1 - t0) * (W - L - R), y = v => H - B - (v - lo) / (hi - lo) * (H - B - TOP);
  let g = "";
  for (let v = lo; v <= hi + 1e-9; v += tick) g += `<line class="grid" x1="${L}" x2="${W - R}" y1="${y(v)}" y2="${y(v)}"/><text x="${L - 6}" y="${y(v) + 4}" text-anchor="end">${+v.toFixed(1)}</text>`;
  const n = hours === 6 ? 4 : 5;
  for (let i = 0; i < n; i++) { const t = t0 + (t1 - t0) * i / (n - 1); g += `<text x="${x(t)}" y="${H - 4}" text-anchor="${i ? i === n - 1 ? "end" : "middle" : "start"}">${i === n - 1 ? "Now" : hhmm(t)}</text>`; }
  if (k === "soil" && st.threshold != null) g += `<line class="thr" x1="${L}" x2="${W - R}" y1="${y(st.threshold)}" y2="${y(st.threshold)}"/>`;
  const d = pathOf(pts, x, y), last = pts[pts.length - 1];
  svg.innerHTML = `<defs><linearGradient id="fill" x1="0" y1="0" x2="0" y2="1"><stop offset="0" stop-color="${col}" stop-opacity=".28"/><stop offset="1" stop-color="${col}" stop-opacity="0"/></linearGradient></defs>${g}
    <path d="${d}L${x(last[0])} ${H - B}L${x(pts[0][0])} ${H - B}Z" fill="url(#fill)"/>
    <path d="${d}" fill="none" stroke="${col}" stroke-width="2.2" stroke-linejoin="round" stroke-linecap="round"/>
    <circle cx="${x(last[0])}" cy="${y(last[1])}" r="4" fill="${col}" stroke="${css("--cell")}" stroke-width="2"/>
    <g id="cur" style="display:none"><line id="curL" y1="${TOP - 8}" y2="${H - B}" stroke="${css("--label2")}" stroke-width="1"/><circle id="curC" r="5" fill="${col}" stroke="${css("--cell")}" stroke-width="2"/></g>`;
  geom = {pts, x, y};
}
function scrub(e) {
  if (!geom) return;
  const r = $("chart").getBoundingClientRect(), sx = (e.clientX - r.left) / r.width * W;
  let best = geom.pts[0];
  for (const p of geom.pts) if (Math.abs(geom.x(p[0]) - sx) < Math.abs(geom.x(best[0]) - sx)) best = p;
  const px = geom.x(best[0]);
  $("cur").style.display = ""; $("curL").setAttribute("x1", px); $("curL").setAttribute("x2", px);
  $("curC").setAttribute("cx", px); $("curC").setAttribute("cy", geom.y(best[1]));
  const tip = $("tip"); tip.hidden = false;
  tip.innerHTML = `<b>${fmt(best[1], cur)} ${META[cur].unit}</b><br>${hhmm(best[0])}`;
  tip.style.left = Math.min(Math.max(px / W * r.width + 8, 50), r.width - 34) + "px";
}
function unscrub() { $("tip").hidden = true; if ($("cur")) $("cur").style.display = "none"; }
$("chart").addEventListener("pointerdown", e => { scrub(e); $("chart").setPointerCapture(e.pointerId); });
$("chart").addEventListener("pointermove", e => (e.buttons || e.pointerType === "mouse") && scrub(e));
$("chart").addEventListener("pointerup", unscrub);
$("chart").addEventListener("pointerleave", unscrub);
document.querySelectorAll(".metric").forEach(b => b.onclick = () => go({pot: pot().id, k: b.dataset.k}));
$("heroGo").onclick = () => go({pot: pot().id, k: "soil"});
$("back").onclick = () => history.state && history.state.k ? history.back() : route({pot: pot().id});
document.querySelectorAll(".seg button").forEach(b => b.onclick = () => {
  hours = +b.dataset.h;
  document.querySelectorAll(".seg button").forEach(o => o.setAttribute("aria-selected", o === b));
  unscrub(); drawDetail();
});
setInterval(() => { if (potI >= 0) sparks(); if (cur) drawDetail(); }, 60000);

// ---------- Swipe the face card: next / previous pot ----------
let sx0 = null, sy0 = 0;
const heroEl = document.querySelector(".hero");
heroEl.addEventListener("pointerdown", e => { if (!e.target.closest("button")) { sx0 = e.clientX; sy0 = e.clientY; } });
heroEl.addEventListener("pointerup", e => {
  if (sx0 == null) return;
  const dx = e.clientX - sx0, dy = e.clientY - sy0; sx0 = null;
  if (Math.abs(dx) < 40 || Math.abs(dx) < Math.abs(dy)) return;
  const j = potI + (dx < 0 ? 1 : -1);
  if (j < 0 || j >= pots.length) return;
  heroEl.style.setProperty("--dx", (dx < 0 ? -40 : 40) + "px"); heroEl.classList.add("sw");
  history.replaceState({pot: pots[j].id}, ""); route({pot: pots[j].id});
  requestAnimationFrame(() => requestAnimationFrame(() => { heroEl.style.setProperty("--dx", "0px"); heroEl.classList.remove("sw"); }));
});
heroEl.addEventListener("pointercancel", () => sx0 = null);

// ---------- Add / edit / remove a pot ----------
function editPot(i) {
  const p = pots[i] || {name: "", topic: "", key: ""};
  $("pdTitle").textContent = i < 0 ? (pots.length ? "Add another pot" : "Add your first pot") : "Edit pot";
  $("pdName").value = p.name; $("pdKey").value = p.key || "";
  $("pdTopic").value = p.topic || (pots.some(o => o.topic === C.topic) ? "" : C.topic);
  $("pdTopic").placeholder = pots.length ? C.topic + (pots.length + 1) : C.topic;
  $("pdDel").hidden = i < 0;
  $("pdErr").hidden = true;
  $("potDlg").onclose = () => {
    const rv = $("potDlg").returnValue;
    if (rv === "del") {
      if (!confirm(`Remove ${p.name} from this app? The pot itself is not affected.`)) return;
      pots.splice(i, 1); delete data[p.id];
      savePots(); subAll();
      history.replaceState(null, ""); route(null);
      return;
    }
    if (rv !== "ok") return;
    const topic = $("pdTopic").value.trim().replace(/\/+$/, "").replace(/[#+]/g, "");
    const err = !topic ? "Enter the pot's MQTT topic."
      : pots.some((o, j) => j !== i && o.topic === topic) ? "Another pot already uses this topic." : "";
    if (err) { $("pdErr").textContent = err; $("pdErr").hidden = false; $("potDlg").returnValue = ""; $("potDlg").showModal(); return; }
    const name = $("pdName").value.trim() || "Pot " + (i < 0 ? pots.length + 1 : i + 1);
    const np = {id: p.id || "p" + Date.now().toString(36), name, topic, key: $("pdKey").value.trim()};
    if (i >= 0 && p.topic !== topic) delete data[p.id];
    if (i < 0) pots.push(np); else pots[i] = np;
    savePots(); subAll(); sync();
    potI < 0 ? renderHome() : render();
  };
  $("potDlg").returnValue = "";
  $("potDlg").showModal();
}

// ---------- Add a pot from the QR code on its screen ----------
// The pot shows: qpot://add?n=<name>&t=<topic>&k=<key>[&s=<q.pot server address>]
function parsePairLink(text) {
  const m = /^qpot:\/\/add\?(.*)$/i.exec(String(text).trim());
  if (!m) return null;
  const q = new URLSearchParams(m[1]);
  const topic = (q.get("t") || "").trim().replace(/\/+$/, "").replace(/[#+]/g, "");
  if (!topic) return null;
  return {name: (q.get("n") || "").trim().slice(0, 24), topic, key: (q.get("k") || "").trim(), server: cleanUrl(q.get("s"))};
}
function addFromLink(text) {
  const info = parsePairLink(text);
  if (!info) return false;
  if ($("potDlg").open) { $("potDlg").onclose = null; $("potDlg").close(); }
  let p = pots.find(o => o.topic === info.topic);
  if (p) {                                         // known pot: refresh its key
    if (info.key) p.key = info.key;
  } else {
    p = {id: "p" + Date.now().toString(36), name: info.name || "Pot " + (pots.length + 1), topic: info.topic, key: info.key};
    pots.push(p);
  }
  savePots();
  if (okUrl(info.server) && info.server !== serverUrl) { serverUrl = info.server; LS.server = serverUrl; restartPoll(); }
  else subAll();
  if (!$("intro").hidden) { LS.introDone = "1"; $("intro").hidden = true; }
  go({pot: p.id});
  note(`${p.name} added`, false, true); setTimeout(() => note(""), 2500);
  return true;
}

let scanStream = null, scanTimer = 0, scanFromSheet = false;
const scanCanvas = document.createElement("canvas");
async function startScan() {
  if (!navigator.mediaDevices || !navigator.mediaDevices.getUserMedia) {
    alert("This phone can't open the camera here. Fill in the pot by hand."); return;
  }
  try {
    scanStream = await navigator.mediaDevices.getUserMedia({video: {facingMode: "environment"}, audio: false});
  } catch (e) {
    alert("No access to the camera. Allow it in the phone settings, or fill in the pot by hand."); return;
  }
  scanFromSheet = $("potDlg").open;
  if (scanFromSheet) { $("potDlg").onclose = null; $("potDlg").close(); }
  $("scanT").textContent = "Point the camera at the QR code on the pot";
  $("scan").hidden = false;
  const v = $("scanV"); v.srcObject = scanStream; await v.play().catch(() => {});
  const g = scanCanvas.getContext("2d", {willReadFrequently: true});
  scanTimer = setInterval(() => {
    if (!v.videoWidth) return;
    const k = Math.min(1, 640 / Math.max(v.videoWidth, v.videoHeight));
    scanCanvas.width = v.videoWidth * k; scanCanvas.height = v.videoHeight * k;
    g.drawImage(v, 0, 0, scanCanvas.width, scanCanvas.height);
    const img = g.getImageData(0, 0, scanCanvas.width, scanCanvas.height);
    const code = jsQR(img.data, img.width, img.height, {inversionAttempts: "dontInvert"});
    if (!code) return;
    if (parsePairLink(code.data)) { stopScan(); addFromLink(code.data); }
    else $("scanT").textContent = "This QR is not from a q.pot. Hold the pot's button for 2 s.";
  }, 200);
}
function stopScan() {
  clearInterval(scanTimer);
  if (scanStream) scanStream.getTracks().forEach(t => t.stop());
  scanStream = null; $("scanV").srcObject = null; $("scan").hidden = true;
}
$("scanBtn").onclick = $("scanTop").onclick = $("scanFirst").onclick = startScan;
$("scanClose").onclick = () => { stopScan(); if (scanFromSheet) editPot(-1); };

// Android: the phone's own camera app can open qpot:// links straight in this app
const CapApp = window.Capacitor && Capacitor.Plugins && Capacitor.Plugins.App;
if (CapApp) {
  CapApp.addListener("backButton", () => scanStream ? stopScan() : history.state ? history.back() : CapApp.exitApp());
  CapApp.addListener("appUrlOpen", e => addFromLink(e.url));
  CapApp.getLaunchUrl().then(r => r && r.url && setTimeout(() => addFromLink(r.url), 300)).catch(() => {});
}

// ---------- Settings ----------
function openSettings() {
  $("ver").textContent = "q.pot app " + (window.APP_BUILD || "dev");
  $("sUrl").value = serverUrl;
  $("sUrlBox").hidden = MQTT_MODE;
  $("sMqtt").hidden = !MQTT_MODE;
  $("sMqtt").textContent = "Connected straight to the pots over MQTT" + (connected ? "." : " (connecting…).");
  $("setDlg").onclose = () => {
    const rv = $("setDlg").returnValue;
    if (rv === "intro") { showIntro(); return; }
    if (rv !== "ok") return;
    const u = cleanUrl($("sUrl").value);
    if (u && !okUrl(u)) { alert("The address must start with https://"); return; }
    serverUrl = u || cleanUrl(C.server); LS.server = serverUrl;
    restartPoll();
  };
  $("setDlg").returnValue = "";
  $("setDlg").showModal();
}
$("openSet").onclick = openSettings;
document.querySelectorAll("dialog.sheet").forEach(d => d.addEventListener("click", e => { if (e.target === d) d.close(); }));

// ---------- Apple-style continuous corners ----------
function squirclePath(w, h, r, s = 1) {
  r = Math.min(r, w / 2, h / 2);
  let p = (1 + s) * r; const maxP = Math.min(w, h) / 2;
  if (p > maxP) { s = Math.max(0, Math.min(maxP / r - 1, s)); p = maxP; }
  const rad = a => a * Math.PI / 180, arc = 90 * (1 - s);
  const Ln = Math.sin(rad(arc / 2)) * r * Math.SQRT2, alpha = (90 - arc) / 2;
  const p34 = r * Math.tan(rad(alpha / 2)), beta = 45 * s;
  const c = p34 * Math.cos(rad(beta)), d = c * Math.tan(rad(beta));
  const b = (p - Ln - c - d) / 3, a = 2 * b, f = n => +n.toFixed(2);
  const [A, , Cc, Dd, Lr, Rr] = [a, b, c, d, Ln, r].map(f), ABC = f(a + b + c), BC = f(b + c), AB = f(a + b);
  return `M${f(w - p)} 0c${A} 0 ${AB} 0 ${ABC} ${Dd}a${Rr} ${Rr} 0 0 1 ${Lr} ${Lr}c${Dd} ${Cc} ${Dd} ${BC} ${Dd} ${ABC}` +
    `L${w} ${f(h - p)}c0 ${A} 0 ${AB} ${-Dd} ${ABC}a${Rr} ${Rr} 0 0 1 ${-Lr} ${Lr}c${-Cc} ${Dd} ${-BC} ${Dd} ${-ABC} ${Dd}` +
    `L${f(p)} ${h}c${-A} 0 ${-AB} 0 ${-ABC} ${-Dd}a${Rr} ${Rr} 0 0 1 ${-Lr} ${-Lr}c${-Dd} ${-Cc} ${-Dd} ${-BC} ${-Dd} ${-ABC}` +
    `L0 ${f(p)}c0 ${-A} 0 ${-AB} ${Dd} ${-ABC}a${Rr} ${Rr} 0 0 1 ${Lr} ${-Lr}c${Cc} ${-Dd} ${BC} ${-Dd} ${ABC} ${-Dd}Z`;
}
const SQ = ".hero,.banner,.pill,.metric,.water,.btn,.back,.nowc,.seg,.seg button,.chart,.trio,dialog,dialog input,.dl button,.del,.card:not(.add),.card .scrn,.art,.cta,.empty,.warn,.sline";
const sqRO = new ResizeObserver(es => es.forEach(e => {
  const el = e.target, w = el.offsetWidth, hh = el.offsetHeight, r = parseFloat(getComputedStyle(el).borderTopLeftRadius) || 0;
  if (w && hh && r) el.style.clipPath = `path("${squirclePath(w, hh, r * 1.3)}")`;
}));
const sqWatch = () => document.querySelectorAll(SQ).forEach(el => { if (!el.dataset.sq) { el.dataset.sq = 1; sqRO.observe(el); } });
new MutationObserver(sqWatch).observe(document.body, {childList: true, subtree: true});
sqWatch();

// ---------- Faces: the same LED renderer as the pot screen ----------
const ctxOf = new WeakMap();
const ctx = c => ctxOf.get(c) || (ctxOf.set(c, c.getContext("2d")), ctxOf.get(c));
const moodIdx = d => { const i = FaceVec.MOODS.indexOf(isLive(d) && d.st.mood ? d.st.mood : "SLEEP"); return i < 0 ? 0 : i; };
(function faceLoop() {
  if (!document.hidden) {
    const t = performance.now() / 1000;
    if (!$("intro").hidden) FaceVec.draw(ctx($("introFace")), FaceVec.MOODS.indexOf("HAPPY"), t, null);
    else if (!$("home").hidden) document.querySelectorAll("[data-face]").forEach(c => {
      const p = pots.find(o => o.id === c.dataset.face); if (p) FaceVec.draw(ctx(c), moodIdx(D(p)), t, null);
    });
    else if (!$("pot").hidden && pot()) FaceVec.draw(ctx($("face")), moodIdx(D(pot())), t, null);
  }
  requestAnimationFrame(faceLoop);
})();

// ---------- Start ----------
if (MQTT_MODE) {                                  // load the MQTT library only on the web page
  const sc = document.createElement("script");
  sc.src = "vendor/mqtt.min.js";
  sc.onload = () => mqttStart();
  sc.onerror = () => console.warn("mqtt.min.js didn't load");
  document.head.appendChild(sc);
}
if ("serviceWorker" in navigator && location.protocol === "https:" && location.hostname !== "localhost")
  navigator.serviceWorker.register("sw.js").catch(() => {});
if (!MQTT_MODE) poll();
history.replaceState(null, "");
route(null);
if (!LS.introDone) showIntro();
