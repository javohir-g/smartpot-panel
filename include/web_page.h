#pragma once
#include <pgmspace.h>
static const char PANEL_HTML[] PROGMEM = R"PAGE(<!DOCTYPE html>
<html lang="ru">
<head>
<meta charset="utf-8">
<meta name="viewport" content="width=device-width, initial-scale=1">
<title>Умный горшок</title>
<style>
  :root {
    --bg: #0b0f0b; --card: #121812; --line: #1f2a1f; --grid: #1a231a;
    --text: #e3eadf; --muted: #8b9a86; --led: #5fb83a; --led-dim: #2c4a20; --led-off: #142010;
    --warn: #e0a33a; --bad: #e5654f; --ok: #5fb83a;
    font-family: system-ui, -apple-system, "Segoe UI", Roboto, sans-serif;
  }
  * { box-sizing: border-box; }
  [hidden] { display: none !important; }
  body { margin: 0; background: var(--bg); color: var(--text); }
  main { max-width: 980px; margin: 0 auto; padding: 16px; display: grid; gap: 14px; }
  header { display: flex; align-items: center; justify-content: space-between; gap: 12px; flex-wrap: wrap; }
  h1 { font-size: 20px; margin: 0; letter-spacing: .2px; }
  h2 { font-size: 13px; font-weight: 600; color: var(--muted); text-transform: uppercase; letter-spacing: .6px; margin: 0 0 10px; }
  .card { background: var(--card); border: 1px solid var(--line); border-radius: 12px; padding: 14px; }
  .chip { display: inline-flex; align-items: center; gap: 6px; font-size: 12px; color: var(--muted);
          border: 1px solid var(--line); border-radius: 999px; padding: 4px 10px; }
  .dot { width: 8px; height: 8px; border-radius: 50%; background: var(--muted); }
  .dot.ok { background: var(--ok); } .dot.bad { background: var(--bad); }

  .hero { display: grid; grid-template-columns: minmax(0, 220px) 1fr; gap: 16px; align-items: center; }
  @media (max-width: 640px) { .hero { grid-template-columns: 1fr; } }
  #face { width: 100%; max-width: 240px; margin: 0 auto; aspect-ratio: 1 / 1; background: #000; border-radius: 8px; display: block; }
  .mood-title { font-size: 26px; font-weight: 700; margin: 0 0 4px; }
  .mood-why { color: var(--muted); margin: 0 0 10px; }
  .banner { font-size: 13px; color: var(--warn); border: 1px solid #4a3a1a; background: #1c170c;
            border-radius: 8px; padding: 8px 10px; }

  .tiles { display: grid; grid-template-columns: repeat(auto-fit, minmax(170px, 1fr)); gap: 10px; }
  .tile .label { font-size: 13px; color: var(--muted); }
  .tile .value { font-size: 30px; font-weight: 700; margin: 4px 0 2px; font-variant-numeric: tabular-nums; }
  .tile .value small { font-size: 15px; font-weight: 500; color: var(--muted); margin-left: 3px; }
  .tile .value.na { font-size: 16px; font-weight: 500; color: var(--muted); margin: 12px 0 8px; }
  .tile .note { font-size: 12px; color: var(--muted); min-height: 16px; }
  .status { font-size: 12px; display: inline-flex; gap: 5px; align-items: center; }
  .status.ok { color: var(--ok); } .status.warn { color: var(--warn); } .status.bad { color: var(--bad); }

  .row { display: flex; gap: 10px; flex-wrap: wrap; align-items: center; }
  button, select, input { font: inherit; color: var(--text); }
  button { background: #1b261b; border: 1px solid #2c3d2c; border-radius: 8px; padding: 8px 14px; cursor: pointer; }
  button:hover { border-color: var(--led); }
  button.primary { background: var(--led); color: #0b140a; border-color: var(--led); font-weight: 600; }
  button:disabled { opacity: .45; cursor: not-allowed; }
  input[type=number] { width: 84px; background: #0e140e; border: 1px solid #2c3d2c; border-radius: 8px; padding: 7px 8px; }
  .two { display: grid; grid-template-columns: 1fr 1fr; gap: 14px; }
  @media (max-width: 720px) { .two { grid-template-columns: 1fr; } }
  .kv { display: grid; grid-template-columns: auto 1fr; gap: 6px 14px; font-size: 14px; }
  .kv span:nth-child(odd) { color: var(--muted); }

  .charts { display: grid; grid-template-columns: repeat(auto-fit, minmax(280px, 1fr)); gap: 10px; }
  .chart { position: relative; }
  .chart .head { display: flex; justify-content: space-between; align-items: baseline; margin-bottom: 4px; }
  .chart .name { font-size: 14px; font-weight: 600; }
  .chart .cur { font-size: 13px; color: var(--muted); font-variant-numeric: tabular-nums; }
  .chart svg { width: 100%; height: 130px; display: block; overflow: visible; }
  .chart .empty { height: 130px; display: grid; place-items: center; color: var(--muted); font-size: 13px; }
  .tip { position: absolute; pointer-events: none; background: #050805; border: 1px solid #2c3d2c; border-radius: 6px;
         padding: 4px 8px; font-size: 12px; white-space: nowrap; transform: translate(-50%, -100%); display: none; }

  .moods { display: grid; grid-template-columns: repeat(auto-fill, minmax(120px, 1fr)); gap: 6px; }
  .moods button { font-size: 13px; padding: 7px 8px; text-align: left; }
  .moods button.cur { border-color: var(--led); color: var(--led); }

  form.settings { display: grid; grid-template-columns: 1fr auto; gap: 8px 12px; align-items: center; font-size: 14px; }
  form.settings label { color: var(--muted); }
  .switch { display: inline-flex; gap: 8px; align-items: center; cursor: pointer; }

  .pages { display: grid; grid-template-columns: repeat(3, 1fr); gap: 8px; margin-bottom: 12px; }
  @media (max-width: 420px) { .pages { grid-template-columns: repeat(2, 1fr); } }
  .page { display: grid; gap: 6px; }
  .page button { padding: 10px 6px; }
  .page button.cur { border-color: var(--led); color: var(--led); }
  .page label { font-size: 12px; color: var(--muted); display: flex; gap: 5px; align-items: center; justify-content: center; cursor: pointer; }
  select { background: #0e140e; border: 1px solid #2c3d2c; border-radius: 8px; padding: 7px 8px; }
  input[type=range] { width: 100%; accent-color: var(--led); }
  input[type=checkbox] { accent-color: var(--led); }
  .sim { display: grid; grid-template-columns: auto 1fr 70px; gap: 8px 10px; align-items: center; font-size: 14px; }
  .sim > label { color: var(--muted); display: flex; gap: 6px; align-items: center; cursor: pointer; white-space: nowrap; }
  .sim output { text-align: right; font-variant-numeric: tabular-nums; }
  .sim .sub { grid-column: 1 / -1; font-size: 12px; color: var(--muted); text-transform: uppercase; letter-spacing: .6px; margin-top: 6px; }
  .sim.off > :not(.keep) { opacity: .45; }
  .hint { font-size: 12px; color: var(--muted); margin: 10px 0 0; }

  .wx { display: grid; grid-template-columns: 1fr 1fr; gap: 14px; }
  @media (max-width: 720px) { .wx { grid-template-columns: 1fr; } }
  input[type=search] { flex: 1; min-width: 160px; background: #0e140e; border: 1px solid #2c3d2c; border-radius: 8px; padding: 8px 10px; }
  ul.found { list-style: none; margin: 10px 0 0; padding: 0; display: grid; gap: 6px; }
  ul.found button { width: 100%; text-align: left; }
  ul.found small { color: var(--muted); margin-left: 6px; }

  .nets { list-style: none; margin: 10px 0 0; padding: 0; display: grid; gap: 6px; max-height: 260px; overflow: auto; }
  .nets button { width: 100%; display: flex; justify-content: space-between; gap: 10px; text-align: left; }
  .nets button.cur { border-color: var(--led); }
  .nets small { color: var(--muted); white-space: nowrap; }
  .bars { display: inline-flex; gap: 2px; align-items: flex-end; height: 12px; margin-right: 6px; vertical-align: -1px; }
  .bars i { width: 3px; background: #2c3d2c; display: block; }
  .bars i.on { background: var(--led); }
  input[type=password], input[type=text] { flex: 1; min-width: 160px; background: #0e140e; border: 1px solid #2c3d2c; border-radius: 8px; padding: 8px 10px; }
  .warnbox { font-size: 13px; color: var(--warn); margin: 10px 0 0; }

  ul.events { list-style: none; margin: 0; padding: 0; font-size: 13px; max-height: 220px; overflow: auto; }
  ul.events li { display: flex; gap: 10px; padding: 5px 0; border-bottom: 1px solid var(--line); }
  ul.events time { color: var(--muted); min-width: 90px; font-variant-numeric: tabular-nums; }
  footer { color: var(--muted); font-size: 12px; text-align: center; padding: 4px 0 16px; }
  #toast { position: fixed; left: 50%; bottom: 18px; transform: translateX(-50%); background: #050805; border: 1px solid #2c3d2c;
           border-radius: 8px; padding: 8px 14px; font-size: 14px; display: none; }
</style>
</head>
<body>
<main>
  <header>
    <h1>Умный горшок</h1>
    <span class="chip"><span class="dot" id="linkDot"></span><span id="linkText">подключение…</span></span>
  </header>

  <section class="card hero">
    <canvas id="face" width="340" height="340" aria-label="Лицо на экране горшка"></canvas>
    <div>
      <p class="mood-title" id="moodTitle">—</p>
      <p class="mood-why" id="moodWhy"></p>
      <div class="banner" id="demoBanner" hidden>Датчики не подключены: экран показывает эмоции по кругу.
        Подключите датчики и включите их в <code>config.h</code> (HAS_SOIL, HAS_DHT…).</div>
    </div>
  </section>

  <section class="tiles" id="tiles"></section>

  <section class="two">
    <div class="card">
      <h2>Полив</h2>
      <div class="kv" style="margin-bottom:12px">
        <span>Насос</span><span id="pumpState">—</span>
        <span>Последний полив</span><span id="pumpLast">—</span>
        <span>Поливов с включения</span><span id="pumpCount">—</span>
        <span>Автополив</span><span id="pumpAuto">—</span>
      </div>
      <div class="row">
        <button class="primary" id="btnWater">Полить</button>
        <input type="number" id="waterSec" min="1" max="20" value="4" aria-label="Секунд полива"> <span style="color:var(--muted)">с</span>
        <button id="btnStop">Стоп</button>
      </div>
    </div>
    <div class="card">
      <h2>Показать эмоцию на экране (30 с)</h2>
      <div class="moods" id="moods"></div>
      <h2 style="margin-top:14px">Анимации</h2>
      <div class="moods" id="gags"></div>
      <p class="hint">Горшок сам показывает их случайно раз в 15–40 с, когда у него спокойное настроение.</p>
    </div>
  </section>

  <section class="two">
    <div class="card">
      <h2>Экран горшка</h2>
      <div class="pages" id="pages"></div>
      <div class="row" style="font-size:14px">
        <label for="rot" style="color:var(--muted)">Листать сам</label>
        <select id="rot">
          <option value="0">не листать</option><option value="5">каждые 5 с</option><option value="10">каждые 10 с</option>
          <option value="20">каждые 20 с</option><option value="30">каждые 30 с</option><option value="60">каждую минуту</option>
        </select>
      </div>
      <p class="hint">Нажмите на виджет — он сразу появится на экране. Галочка «листать» — показывать его при перелистывании
        (кнопкой BOOT и по таймеру). Во время полива на экране всегда виджет полива.
        Аккумулятор без подключённой батареи при перелистывании пропускается.</p>
      <p class="hint" id="weatherHint" hidden>Город для погоды не выбран, поэтому при перелистывании погода пропускается.
        Выберите город ниже или включите имитацию погоды.</p>
    </div>
    <div class="card">
      <h2>Имитация датчиков</h2>
      <label class="switch" style="margin-bottom:12px"><input type="checkbox" id="simOn"> подставлять эти значения вместо датчиков</label>
      <div class="sim off" id="simBox">
        <label><input type="checkbox" id="has_soil" checked> Почва</label><input type="range" id="v_soil" min="0" max="100" step="1"><output id="o_soil"></output>
        <label><input type="checkbox" id="has_temp" checked> Температура</label><input type="range" id="v_temp" min="-10" max="45" step="0.5"><output id="o_temp"></output>
        <label><input type="checkbox" id="has_hum" checked> Влажность</label><input type="range" id="v_hum" min="0" max="100" step="1"><output id="o_hum"></output>
        <label><input type="checkbox" id="has_bat" checked> Аккумулятор</label><input type="range" id="v_bat" min="0" max="100" step="1"><output id="o_bat"></output>
        <div class="sub keep">Погода</div>
        <label class="keep"><input type="checkbox" id="wOn"> Имитировать</label>
        <select id="wc" class="keep">
          <option value="0">Ясно</option><option value="2">Переменная облачность</option><option value="3">Пасмурно</option>
          <option value="45">Туман</option><option value="61">Дождь</option><option value="71">Снег</option><option value="95">Гроза</option>
        </select>
        <label class="keep" style="justify-content:flex-end"><input type="checkbox" id="wd" checked> день</label>
        <label class="keep">Температура</label><input type="range" id="wt" class="keep" min="-20" max="45" step="1"><output id="o_wt" class="keep"></output>
      </div>
      <p class="hint">Пока имитация включена, насос по-настоящему не включается: «Полить» только показывает полив
        на экране и поднимает влажность почвы. Без галочки датчик считается не подключённым.
        После перезагрузки горшка имитация выключается.</p>
    </div>
  </section>

  <section class="card">
    <h2>Погода и время</h2>
    <div class="wx">
      <div>
        <div class="kv" style="margin-bottom:12px">
          <span>Город</span><span id="wxCity">—</span>
          <span>Сейчас</span><span id="wxNow">—</span>
        </div>
        <form class="row" id="citySearch">
          <input type="search" id="cityQ" placeholder="Город, например Ташкент" aria-label="Поиск города" autocomplete="off">
          <button class="primary" type="submit" id="cityGo">Найти</button>
          <button type="button" id="cityClear" hidden>Убрать</button>
        </form>
        <ul class="found" id="cityFound"></ul>
      </div>
      <div>
        <div class="kv" style="margin-bottom:12px">
          <span>Время на горшке</span><span id="tzTime">—</span>
          <span>Часовой пояс</span><span id="tzName">—</span>
        </div>
        <div class="row">
          <select id="tzSel" aria-label="Часовой пояс"></select>
          <button type="button" id="tzBrowser">Как на этом устройстве</button>
        </div>
      </div>
    </div>
  </section>

  <section class="card">
    <h2>Wi-Fi</h2>
    <div class="wx">
      <div>
        <div class="kv" style="margin-bottom:12px">
          <span>Сеть</span><span id="wfSsid">—</span>
          <span>Сигнал</span><span id="wfSig">—</span>
          <span>Адрес панели</span><span id="wfIp">—</span>
        </div>
        <div class="row">
          <button type="button" id="wfScan">Найти сети</button>
          <button type="button" id="forget">Забыть сеть…</button>
        </div>
        <p class="warnbox" id="wfFail" hidden></p>
      </div>
      <div>
        <ul class="nets" id="wfList"></ul>
        <form id="wfForm" hidden style="margin-top:10px">
          <div class="row">
            <input type="text" id="wfName" placeholder="Название сети" aria-label="Название сети" autocomplete="off">
          </div>
          <div class="row" style="margin-top:8px">
            <input type="password" id="wfPass" placeholder="Пароль" aria-label="Пароль сети" autocomplete="off">
            <button class="primary" type="submit">Подключиться</button>
          </div>
          <p class="hint">Если сеть другая, у панели будет новый адрес — горшок покажет его на экране
            (или откройте smartpot.local). Не подключится за 20 с — вернётся к текущей сети.</p>
        </form>
        <p class="hint" id="wfHint">Нажмите «Найти сети», чтобы подключить горшок к другой сети.
          Название скрытой сети можно ввести вручную: <a href="#" id="wfManual" style="color:var(--led)">ввести</a>.</p>
      </div>
    </div>
  </section>

  <section class="card">
    <h2>За сутки</h2>
    <div class="charts" id="charts"></div>
  </section>

  <section class="two">
    <div class="card">
      <h2>Настройки</h2>
      <form class="settings" id="settings">
        <label for="s_thr">Поливать, если почва ниже, %</label><input type="number" id="s_thr" name="thr" min="1" max="95">
        <label for="s_sec">Длительность полива, с</label><input type="number" id="s_sec" name="sec" min="1" max="20">
        <label for="s_cool">Пауза между автополивами, мин</label><input type="number" id="s_cool" name="cool" min="0" max="1440">
        <label for="s_dry">Датчик почвы: «сухо» (АЦП)</label><input type="number" id="s_dry" name="dry" min="0" max="4095">
        <label for="s_wet">Датчик почвы: «мокро» (АЦП)</label><input type="number" id="s_wet" name="wet" min="0" max="4095">
        <label for="s_auto">Автополив</label><label class="switch"><input type="checkbox" id="s_auto"> вкл.</label>
        <span></span><div class="row" style="justify-content:flex-end"><button class="primary" type="submit">Сохранить</button></div>
      </form>
      <div class="row" style="margin-top:12px; font-size:13px; color:var(--muted)">
        Калибровка: <button id="calDry" type="button">Сейчас сухо</button><button id="calWet" type="button">Сейчас в воде</button>
      </div>
    </div>
    <div class="card">
      <h2>События</h2>
      <ul class="events" id="events"></ul>
    </div>
  </section>

  <footer id="footer"></footer>
</main>
<div id="toast" role="status"></div>

<script>






const FACE_D = 60, FACE_COLS = 56, FACE_FISHEYE_K = 0.500, FACE_FISH_SRC = 1.150;
const FACE_OPS = [];
const FACE_PIXEL = 1, FACE_PITCH = 3, FACE_LED = 3;
const FACE_FRAMES = [["0","0","0","0","0","0","0","0","0","0","3f8000fe000","ffe003ff800","ffe003ff800","80600300800","0","0","1f00007c000","7f8000fe000","7fc001ff000","fc6003f1800","fc6003f1800","fc6003f1800","ffe003ff800","ffe003ff800","ffe003ff800","ffe003ff800","ffe003ff800","ffe003ff800","ffe003ff800","ffe003ff800","ffc003ff000","7fc001ff000","3f8000fe000","0","0","0","0","0","3000060000","78000f0000","3c001e0000","1fc1fc0000","ffff80000","1ffc00000","0","0","0","0","0","0","0","0","0","0","0","0"],["0","0","0","0","0","0","0","0","0","0","3f8000fe000","ffe003ff800","ffe003ff800","80600300800","0","0","0","0","0","0","0","0","0","0","0","ffc003ff000","ffe003ff800","ffe003ff800","0","0","0","0","0","0","0","0","0","0","3000060000","78000f0000","3c001e0000","1fc1fc0000","ffff80000","1ffc00000","0","0","0","0","0","0","0","0","0","0","0","0"],["0","0","0","0","0","0","0","0","0","0","0","0","0","1fe003fc000","7ff80fff000","fffc1fff800","1fffe3fffc00","3ff1e3c7fe00","3fc03601fe00","7f001c007f00","7f0008007f00","7e0008003f00","7e01e3c03f00","7e03f7e03f00","7c03ffe01f00","7e07fff03f00","7e07fff03f00","3e03ffe03e00","3f01ffc07e00","1f80ff80fc00","fc07f01f800","7e03e07f000","1f01c07c000","f8080f8000","7c001f0000","3e003e0000","1f007c0000","f80f80000","7c1f00000","3e3e00000","1f7c00000","ff800000","7f000000","7e000000","3e000000","1c000000","0","0","0","0","0","0","0","0","0","0"],["0","0","0","0","0","0","0","ffc000000000","ffc000000000","ffc000000000","ffc000000000","ffc000000000","3f0000000000","1e0000000000","c0000000000","0","0","0","0","0","0","0","1f00007c000","7fc001ff000","ffe003ff800","e0e00383800","1c0700701c00","1c0700701c00","180300600c00","0","0","0","0","3e000000","7c000000","70000000","e0000000","e0000000","7c000000","7e000000","7c000000","f0000000","e0000000","e0000000","7c000000","7e000000","1c000000","0","0","0","0","0","0","0","0","0"],["0","0","0","0","0","0","0","0","1f000000000","7fc00000000","ffe00000000","e0e007ffc00","c06007ffc00","0","0","3c0000f0000","ff0003fc000","1f10007e4000","1f18007c6000","3f1800fc6000","3f1800fe6000","3ff800ffe000","3ff800ffe000","3ff800ffe000","3ff800ffe000","3ff800ffe000","3bff800ffe000","7fff800ffe000","3fff8007fe000","39ff8007fe000","1ff0007fc000","fe0003f8000","718000060000","700000000000","700000000000","0","0","0","60200000000","407e0000000","3fe000000","ff000000","f000000","0","0","0","0","0","0","0","0","0","0","0","0","0"],["0","0","0","0","0","0","0","0","1f000000000","7fc00000000","ffe00000000","e0e007ffc00","c06007ffc00","0","0","0","0","0","0","0","0","0","0","0","0","3ffc00fff000","3bffc00fff000","7dff8007fe000","3c00000000000","3800000000000","0","0","700000000000","700000000000","700000000000","0","0","0","60200000000","407e0000000","3fe000000","ff000000","f000000","0","0","0","0","0","0","0","0","0","0","0","0","0"],["0","0","0","0","0","0","0","0","0","0","600700000","3f007e0000","1fe003fc000","7f00007f000","1f800000fc00","1e0000001c00","0","0","e000038000","3f8000fe000","7fc001ff000","fc4003f1000","fc6003f1800","fc6003f1800","ffe003ff800","ffe003ff800","ffe003ff800","ffe003ff800","ffe003ff800","ffe003ff800","ffe003ff800","7fc001ff000","7fc001ff000","3f00007c000","40000000000","e0000000000","e0000000000","e0000000000","400ff800000","3ffe00000","ffff80000","1f007c0000","1c001c0000","0","0","0","0","0","0","0","0","0","0","0","0","0"],["0","0","0","0","0","0","0","0","0","0","600700000","3f007e0000","1fe003fc000","7f00007f000","1f800000fc00","1e0000001c00","0","0","0","0","0","0","0","0","0","0","0","ffe003ff800","ffe003ff800","ffe003ff800","0","0","0","0","0","0","0","0","ff800000","3ffe00000","ffff80000","1f007c0000","1c001c0000","0","0","0","0","0","0","0","0","0","0","0","0","0"],["0","0","0","0","0","0","0","0","0","0","0","0","0","0","0","0","0","0","0","0","c000018000","3f8000fe000","7fc001ff000","f1e003c7800","1c0700701c00","1c0700701c00","180300600c00","0","0","0","0","0","0","0","0","0","ffff80000","1ffffc0000","c00180000","c00180000","c1c180000","67f300000","7fff00000","3ffe00000","ff800000","7f000000","0","0","0","0","0","0","0","0","0","0"],["0","0","0","0","0","0","0","0","0","0","0","1fff007ffc00","1fff007ffc00","0","0","0","1f00007c000","87f8000fe000","87fc001ff000","1cfc6003f1800","1cfc6003f1800","3efc6003f1800","1cffe003ff800","ffe003ff800","ffe003ff800","ffe003ff800","ffe003ff800","ffe003ff800","ffe003ff800","ffe003ff800","ffc003ff000","7fc001ff000","3f8000fe000","0","0","0","0","0","1c78e00000","1ffff80000","ffffc0000","38f1c0000","0","0","0","0","0","0","0","0","0","0","0","0","0","0"],["0","0","0","0","0","0","0","0","0","0","0","1fff007ffc00","1fff007ffc00","0","0","0","0","800000000000","800000000000","1c00000000000","1c00000000000","3e00000000000","1c00000000000","0","0","ffc003ff000","ffe003ff800","ffe003ff800","0","0","0","0","0","0","0","0","0","0","1c78e00000","1ffff80000","ffffc0000","38f1c0000","0","0","0","0","0","0","0","0","0","0","0","0","0","0"],["0","0","0","0","0","0","0","0","0","0","0","0","0","0","0","0","c0000001800","1f0000007c00","fc00001f800","3f00007c000","47e003f1000","f1f007c1800","fc600331800","fc0000f1800","ffe003ff800","ffe003ff800","ffe003ff800","ffe003ff800","ffe003ff800","ffe003ff800","ffe003ff800","ffe003ff800","7fc001ff000","3f8000fe000","e000038000","0","0","0","0","1ffc00000","3ffe00000","322600000","322600000","3ffe00000","3ffe00000","0","0","0","0","0","0","0","0","0","0","0"],["0","0","0","0","0","0","0","0","0","0","0","0","0","0","0","0","c0000001800","1f0000007c00","fc00001f800","3f00007c000","7e003f0000","1f007c0000","600300000","0","0","0","0","ffe003ff800","ffe003ff800","ffe003ff800","0","0","0","0","0","0","0","0","0","1ffc00000","3ffe00000","322600000","322600000","3ffe00000","3ffe00000","0","0","0","0","0","0","0","0","0","0","0"],["0","0","0","0","0","0","0","0","0","0","0","0","0","0","0","0","0","0","0","800180000","1c001c0000","7c001f0000","f000078000","3e00003e000","7800000f000","3c00001e000","1f00007c000","78000f0000","3c001e0000","1c00180000","0","0","0","0","0","0","0","0","3ffe00000","7fff00000","649300000","7fff00000","66b300000","7fff00000","7fff00000","0","0","0","0","0","0","0","0","0","0","0"],["0","0","0","0","0","0","0","0","0","0","0","0","0","0","0","0","0","0","0","1000300000","3800380000","f8003e0000","1e0000f0000","7c00007c000","f000001e000","7800003c000","3e0000f8000","f0001e0000","78003c0000","3800300000","0","0","0","0","0","0","0","0","7ffc00000","fffe00000","c92600000","fffe00000","cd6600000","fffe00000","fffe00000","0","0","0","0","0","0","0","0","0","0","0"],["0","0","0","0","0","0","0","0","0","0","0","0","0","0","0","0","0","0","0","0","0","0","0","0","1ffe007ffc00","1fff007ffc00","1fff007ffc00","ffe003ff800","ffe003ff800","ffe003ff800","ffe003ff800","7fc001ff000","3f8000fe000","1e00007c000","0","0","1800000000","1c00000000","1e00000000","f03000000","7ff800000","3ff000000","7c000000","0","0","0","0","0","0","0","0","0","0","0","0","0"],["0","0","0","0","0","0","0","0","0","0","0","0","0","0","0","0","0","0","0","0","0","0","0","0","1ffe007ffc00","1fff007ffc00","1fff007ffc00","ffe003ff800","ffe003ff800","ffe003ff800","0","0","0","0","0","0","1800000000","1c00000000","1e00000000","f03000000","7ff800000","3ff000000","7c000000","0","0","0","0","0","0","0","0","0","0","0","0","0"],["0","0","0","0","0","0","0","0","0","0","0","0","0","0","0","0","0","3ffffffffffe0","7ffffffffffe0","3ffe3ffff8fe0","3fff80fffe00","3fff00fffe00","3fff007ffc00","1fff007ffc00","1fff007ffc00","1ffe007ff800","ffe003ff800","7fc001ff000","3f8000fe000","0","0","0","0","0","0","0","0","0","0","0","3ffe00000","3ffe00000","0","0","0","0","0","0","0","0","0","0","0","0","0","0"],["0","0","0","0","0","0","0","0","1f000000000","7fc00000000","ffe00000000","1e0e00000000","c0600000000","0","0","0","0","3ffffffffffe0","7ffffffffffe0","3ffe3ffff8fe0","3fff80fffe00","3fff00fffe00","3fff007ffc00","1fff007ffc00","1fff007ffc00","1ffe007ff800","ffe003ff800","7fc001ff000","3f8000fe000","0","0","0","0","0","0","0","0","0","300600000","3c1e00000","3ffe00000","ff800000","3e000000","0","0","0","0","0","0","0","0","0","0","0","0","0"],["0","0","0","0","0","0","0","0","0","0","0","1fff007ffc00","1fff007ffc00","0","0","0","1f00007c000","7f8000fe000","7fc001ff000","fc6003f1800","fc6003f1800","fc6003f1800","ffe003ff800","ffe003ff800","ffe003ff800","ffe003ff800","ffe003ff800","ffe003ff800","ffe003ff800","ffe003ff800","ffc003ff000","7fc001ff000","3f8000fe000","0","0","0","0","0","0","0","7fff00000","7fff00000","0","0","0","0","0","0","0","0","0","0","0","0","0","0"],["0","0","0","0","0","0","0","0","0","0","0","1fff007ffc00","1fff007ffc00","0","0","0","0","0","0","0","0","0","0","0","0","ffc003ff000","ffe003ff800","ffe003ff800","0","0","0","0","0","0","0","0","0","0","0","0","7fff00000","7fff00000","0","0","0","0","0","0","0","0","0","0","0","0","0","0"],["0","0","0","0","0","0","0","0","1f00007c000","7fc001ff000","ffe003ff800","e0e00383800","c0600301800","0","0","0","0","0","4000010000","3f0000fe000","7f8001ff000","71c001c7000","e0e00383800","e0e00383800","ce600339800","ce600339800","ce600339800","e0e00383800","e0e00383800","71c001c7000","7fc001ff000","3f0000fe000","4000010000","0","0","0","0","1c000000","3e000000","77000000","77000000","63000000","63000000","77000000","7f000000","3e000000","1c000000","0","0","0","0","0","0","0","0","0"],["0","0","0","0","0","0","0","0","1f00007c000","7fc001ff000","ffe003ff800","e0e00383800","c0600301800","0","0","0","0","0","0","0","0","0","0","0","0","7fc001ff000","ffc003ff000","7fc001ff000","0","0","0","0","0","0","0","0","0","1c000000","3e000000","77000000","77000000","63000000","63000000","77000000","7f000000","3e000000","1c000000","0","0","0","0","0","0","0","0","0"],["0","0","0","7fc0000000000","7000000000000","3800000000000","1c00000000000","e00000000000","300000000000","1c0000000000","7fc0000000000","7fc0000000000","1fc00000000","1e000000000","7000000000","3800000000","fc00000000","1fc00000000","0","0","0","0","0","0","1c0700701c00","1c0700701c00","fbe003ef800","7fc001ff000","3f8000fe000","0","0","0","0","0","0","0","0","1c000000","7f000000","7f000000","7f000000","7f000000","3e000000","0","0","0","0","0","0","0","0","0","0","0","0","0"],["0","0","0","7f80000000000","7000000000000","1c00000000000","e00000000000","700000000000","180000000000","7fc0000000000","7fff800000000","3f800000000","1c000000000","7000000000","3800000000","3f800000000","1f800000000","0","0","0","0","0","0","0","1c0700701c00","1c0700701c00","fbe003ef800","7fc001ff000","3f8000fe000","0","0","0","0","0","0","0","0","1c000000","7f000000","7f000000","7f000000","7f000000","3e000000","0","0","0","0","0","0","0","0","0","0","0","0","0"],["0","0","0","0","0","0","0","0","0","0","0","0","0","0","0","0","0","0","0","0","60c00183000","71c001c7000","7b8001ee000","3f00007c000","1e00007c000","1f00007c000","3f8000fe000","73c001c7000","e1c00383000","40c00101000","0","0","0","0","0","0","0","0","0","0","7fff00000","7fff00000","1f0000000","1e0000000","e0000000","0","0","0","0","0","0","0","0","0","0","0"],["0","0","0","0","0","0","0","0","0","0","0","0","0","0","0","0","0","0","0","0","0","0","1f00007c000","7fc001ff000","ffe003ff800","e0e00383800","1c0700701c00","1c0700701c00","180300600c00","0","0","0","0","0","0","0","0","200200000","780f00000","3e3e00000","1ffc00000","ff800000","0","0","0","0","0","0","0","0","0","0","0","0","0","0"],["0","0","0","0","0","0","0","0","0","0","3f8000fe000","ffe003ff800","ffe003ff800","80600300800","0","0","1f000000000","7f800000000","7fc00000000","ffe00000000","ffe00000000","ffe00000000","ffe0007c000","ffe001ff000","ffe003ff800","ffe00383800","ffe00701c00","ffe00701c00","ffe00600c00","ffe00000000","ffc00000000","7fc00000000","3f800000000","0","0","0","0","0","7fff00000","7fff00000","7fff00000","3e3e00000","39ce00000","1bec00000","ff800000","3e000000","0","0","0","0","0","0","0","0","0","0"],["0","0","0","0","0","0","0","0","0","0","3f8000fe000","ffe003ff800","ffe003ff800","80600300800","0","0","1f00007c00","7f8001fe00","ffc003ff00","fc4003e300","fc4003e380","fc6003e380","ffe003ff80","ffe003ff80","ffe003ff80","ffe003ff80","ffe003ff80","ffe003ff80","ffe003ff80","ffc003ff00","ffc003ff00","7f8001fe00","3f0000fc00","0","0","0","0","400100000","e00380000","780f00000","7fff00000","1ffc00000","3e000000","0","0","0","0","0","0","0","0","0","0","0","0","0"],["0","0","0","0","0","0","0","0","0","0","3f8000fe000","ffe003ff800","ffe003ff800","80600300800","0","0","1f00007c0000","3fc000ff0000","7fe001ff8000","7c6001f98000","fc6003f98000","fc6003f98000","ffe003ff8000","ffe003ff8000","ffe003ff8000","ffe003ff8000","ffe003ff8000","ffe003ff8000","ffe003ff8000","ffe001ff8000","7fe001ff8000","7fc000ff0000","3f80007e0000","0","0","0","0","400100000","e00380000","780f00000","7fff00000","1ffc00000","3e000000","0","0","0","0","0","0","0","0","0","0","0","0","0"],["0","0","0","0","0","0","0","0","0","7fc001ff000","ffe003ff800","f1e003c7800","0","0","0","0","0","0","0","0","0","0","0","0","0","80200200800","1c0700701c00","1e0f00783c00","ffe003ff800","7fc001ff000","1f00007c000","0","0","0","0","0","0","1c000000","3e000000","77000000","63000000","63000000","63000000","63000000","7f000000","3e000000","0","0","0","0","0","0","0","0","0","0"],["0","0","0","0","0","0","0","0","0","7fc001ff000","ffe003ff800","f1e003c7800","0","0","0","0","0","0","0","0","0","0","0","0","0","80200200800","1c0700701c00","1e0f00783c00","ffe003ff800","7fc001ff000","1f00007c000","0","0","0","0","3e000000","7f000000","e3800000","c1800000","1c1c00000","180c00000","180c00000","180c00000","180c00000","1c1800000","c1800000","f7800000","7f000000","1c000000","0","0","0","0","0","0","0"],["0","0","0","0","0","0","0","e000038000","7fc001ff000","ffe003ff800","e0e00383800","c0600301800","0","0","0","0","0","0","0","0","0","0","0","0","0","0","7fc001ff000","7fc001ff000","7fc001ff000","7f8001ff000","0","0","0","0","0","0","0","8000000","1c000000","3e000000","36000000","36000000","3e000000","1c000000","8000000","0","0","0","0","0","0","0","0","0","0","0"],["0","0","0","0","0","0","0","0","0","0","0","0","0","0","0","0","0","0","0","800180000","1c001c0000","7c001f0000","f000078000","3e00003e000","7800000f000","3c00001e000","1f00007c000","78000f0000","3c001e0000","1c00180000","0","0","0","0","0","0","0","0","10ffff84000","38ffff8e000","107fff04000","7fff00000","3ffe00000","c01ffc01800","ff800000","7f000000","0","8000000","1c000000","0","0","0","0","0","0","0"],["0","0","0","0","0","0","0","0","0","0","0","0","0","0","0","0","0","0","0","3f0000fc000","7f8001fe000","e1c00387000","1dec0077b000","1bf6006fd800","1bf6006fd800","1bfe006ff800","1b0c006c3000","1df80077e000","cf0003bc000","700001c0000","380000e0000","0","0","0","0","0","0","0","0","e1f000000","f3f980000","3f3f80000","1e0f00000","0","0","0","0","0","0","0","0","0","0","0","0","0"],["0","0","0","0","0","0","0","0","0","0","0","0","0","0","0","0","0","0","380000e000","1c00007000","1ee0003b800","3f6000fd800","73b001cec00","6db001b6c00","dfb0037ec00","dfb0037ec00","ff7003bfc00","66e00199800","3fc000ff000","1f80007e000","4000010000","0","0","0","0","0","0","0","0","e1f000000","f3f980000","3f3f80000","1e0f00000","0","0","0","0","0","0","0","0","0","0","0","0","0"],["0","0","0","0","0","30000000000","70000000000","f0000000000","1f0000000000","130000000000","30000000000","30000000000","3e000000000","3f000000000","3f800000000","1f800000000","f000000000","0","0","0","0","0","1f00007c000","7fc001ff000","ffe003ff800","e0e00383800","1c0700701c00","1c0700701c00","180300600c00","0","0","0","0","0","0","0","8000000","3e000000","36000000","77000000","77000000","36000000","3e000000","1c000000","0","0","0","0","0","0","0","0","0","0","0","0"],["0","0","0","0","0","0","4000","e000","1e000","7e000","6e000","e000","e000","e000","fc00","fe00","fe00","7e00","3c00","0","0","0","1f00007c000","7fc001ff000","ffe003ff800","e0e00383800","1c0700701c00","1c0700701c00","180300600c00","0","0","0","0","0","0","0","0","1c000000","3e000000","36000000","36000000","3e000000","1c000000","0","0","0","0","0","0","0","0","0","0","0","0","0"],["0","0","0","0","0","0","0","0","0","0","0","0","0","0","0","0","0","4000010000","4000010000","e000038000","e000038000","1f00007c000","3fff007ffe00","1fff007ffc00","7fc001ff000","3f8000fe000","3f8000fe000","3f8000fe000","7bc001ef000","61c001c3000","40400101000","0","0","0","0","0","0","0","7fff00000","7fff00000","7fff00000","3ffe00000","3ffe00000","1ffc00000","ff800000","3e000000","0","0","0","0","0","0","0","0","0","0"]];
const FACE_ANIMS = [{"id":"HAPPY","frames":[0],"ms":1000,"blink":1,"color":[255,255,255]},{"id":"LOVE","frames":[2,3],"ms":700,"blink":255,"color":[255,255,255]},{"id":"NEUTRAL","frames":[4],"ms":1000,"blink":5,"color":[255,255,255]},{"id":"THIRSTY","frames":[6],"ms":1000,"blink":7,"color":[255,255,255]},{"id":"DRINKING","frames":[8],"ms":1000,"blink":255,"color":[255,255,255]},{"id":"TOO_WET","frames":[9],"ms":1000,"blink":10,"color":[255,255,255]},{"id":"HOT","frames":[11],"ms":1000,"blink":12,"color":[255,255,255]},{"id":"COLD","frames":[13,14],"ms":120,"blink":255,"color":[255,255,255]},{"id":"DARK","frames":[15],"ms":1000,"blink":16,"color":[255,255,255]},{"id":"TOO_BRIGHT","frames":[17,18],"ms":1200,"blink":255,"color":[255,255,255]},{"id":"DRY_AIR","frames":[19],"ms":1000,"blink":20,"color":[255,255,255]},{"id":"TANK_EMPTY","frames":[21],"ms":1000,"blink":22,"color":[255,255,255]},{"id":"SLEEP","frames":[23,24],"ms":900,"blink":255,"color":[255,255,255]},{"id":"ERROR","frames":[25],"ms":1000,"blink":255,"color":[255,255,255]},{"id":"HELLO","frames":[26,27],"ms":600,"blink":255,"color":[255,255,255]}];
const FACE_GLOW_PX = 2.60, FACE_GLOW_MAX = 120;
const FACE_MOTION = [["sin",1.4,2600,"bounce",1.0,1300],["none",0,0,"bounce",1.0,700],["sin",2.0,5000,"none",0,0],["sin",0.8,4000,"nod",1.0,3000],["none",0,0,"nod",1.4,600],["sin",1.3,900,"none",0,0],["jitter",1.0,140,"none",0,0],["none",0,0,"jitter",1.0,110],["sin",1.4,3500,"none",0,0],["none",0,0,"nod",1.4,600],["none",0,0,"sin",0.8,3500],["none",0,0,"bounce",2.0,900],["none",0,0,"sin",1.0,3200],["jitter",1.0,260,"none",0,0],["sin",2.0,1200,"bounce",1.0,600]];
const FACE_GAGS = [{"id":"LOOK","steps":[[0,250,["none",0,0,"none",0,0]],[28,900,["none",0,0,"none",0,0]],[29,900,["none",0,0,"none",0,0]],[0,300,["none",0,0,"none",0,0]]]},{"id":"WINK","steps":[[27,900,["none",0,0,"bounce",1.0,450]]]},{"id":"YAWN","steps":[[30,350,["none",0,0,"none",0,0]],[31,1500,["none",0,0,"sin",0.6,3000]],[30,300,["none",0,0,"none",0,0]],[26,600,["none",0,0,"none",0,0]]]},{"id":"SNEEZE","steps":[[32,900,["none",0,0,"sin",0.7,1800]],[33,450,["jitter",1.0,70,"nod",1.5,450]],[26,700,["none",0,0,"none",0,0]]]},{"id":"DIZZY","steps":[[34,220,["sin",2.0,880,"none",0,0]],[35,220,["sin",2.0,880,"none",0,0]],[34,220,["sin",2.0,880,"none",0,0]],[35,220,["sin",2.0,880,"none",0,0]],[34,220,["sin",2.0,880,"none",0,0]],[35,220,["sin",2.0,880,"none",0,0]],[34,220,["sin",2.0,880,"none",0,0]],[35,220,["sin",2.0,880,"none",0,0]],[34,220,["sin",2.0,880,"none",0,0]],[35,220,["sin",2.0,880,"none",0,0]]]},{"id":"SING","steps":[[36,450,["sin",1.2,900,"bounce",0.8,450]],[37,450,["sin",1.2,900,"bounce",0.8,450]],[36,450,["sin",1.2,900,"bounce",0.8,450]],[37,450,["sin",1.2,900,"bounce",0.8,450]],[36,450,["sin",1.2,900,"bounce",0.8,450]],[37,450,["sin",1.2,900,"bounce",0.8,450]]]},{"id":"STARS","steps":[[38,1600,["none",0,0,"bounce",1.5,400]]]},{"id":"LAUGH","steps":[[8,1600,["none",0,0,"nod",1.2,280]]]},{"id":"KISS","steps":[[3,1400,["none",0,0,"bounce",1.0,700]]]},{"id":"SURPRISE","steps":[[21,900,["none",0,0,"bounce",2.0,900]],[0,250,["none",0,0,"none",0,0]]]}];

const FaceVec = (() => {
  const MOODS = FACE_ANIMS.map(a => a.id);
  const BLINK_EVERY_MS = 4000, BLINK_MS = 150;

  
  function frameFor(m, ms) {
    const a = FACE_ANIMS[m];
    if (a.blink !== 255 && ms % BLINK_EVERY_MS < BLINK_MS) return a.blink;
    return a.frames[Math.floor(ms / a.ms) % a.frames.length];
  }
  
  function wave(kind, amp, per, ms) {
    if (!per || kind === "none") return 0;
    const ph = (ms % per) / per;
    if (kind === "sin") return amp * Math.sin(ph * 2 * Math.PI);
    if (kind === "bounce") return -amp * Math.abs(Math.sin(ph * Math.PI));
    if (kind === "nod") return ph < 0.3 ? amp * Math.sin(ph / 0.3 * Math.PI) : 0;
    if (kind === "jitter") {
      let h = Math.imul(Math.floor(ms / per) + 1, 2654435761) >>> 0; h = (h ^ (h >>> 15)) >>> 0;
      return amp * (((h >>> 7) % 3) - 1);
    }
    return 0;
  }

  
  function paint(g, ops, k) {
    g.lineCap = "round"; g.lineJoin = "round";
    for (const op of ops) {
      g.fillStyle = g.strokeStyle = op[op.length - 1] ? "#fff" : "#000";
      g.beginPath();
      switch (op[0]) {
        case "r": {
          const [, x0, y0, x1, y1, r] = op, w = (x1 - x0) * k, h = (y1 - y0) * k;
          g.roundRect(x0 * k, y0 * k, w, h, Math.max(0, Math.min(r * k, w / 2, h / 2))); g.fill(); break;
        }
        case "o": g.ellipse(op[1] * k, op[2] * k, Math.max(0, op[3] * k), Math.max(0, op[4] * k), 0, 0, 2 * Math.PI); g.fill(); break;
        case "p": for (const [x, y] of op[1]) g.lineTo(x * k, y * k); g.closePath(); g.fill(); break;
        case "l": {
          const pts = op[1]; g.lineWidth = op[2] * k;
          if (pts.length === 1) { g.arc(pts[0][0] * k, pts[0][1] * k, op[2] * k / 2, 0, 2 * Math.PI); g.fill(); break; }
          for (const [x, y] of pts) g.lineTo(x * k, y * k); g.stroke(); break;
        }
        case "c": {                                   
          const [, x0, y0, x1, y1] = op;
          g.ellipse((x0 + x1) / 2 * k, (y0 + y1) / 2 * k, (x1 - x0) / 2 * k, (y1 - y0) / 2 * k, 0, 0, Math.PI);
          g.closePath(); g.fill(); break;
        }
      }
    }
  }

  
  const maps = new Map();
  function fishMap(S) {
    if (maps.has(S)) return maps.get(S);
    const K = FACE_FISHEYE_K, fwd = b => b * (1 + K) / (1 + K * b * b);
    const bMax = K > 0 ? Math.min(1 / Math.sqrt(K), 3) : 3, oMax = fwd(bMax), R = S / 2;
    const mx = new Float32Array(S * S), my = new Float32Array(S * S);
    for (let y = 0; y < S; y++) for (let x = 0; x < S; x++) {
      const i = y * S + x, ox = (x + 0.5 - R) / R, oy = (y + 0.5 - R) / R, o = Math.hypot(ox, oy);
      let inv = FACE_FISH_SRC;
      if (K > 0 && o > 1e-6) {
        if (o >= oMax) { mx[i] = -1e9; continue; }
        let lo = 0, hi = bMax;
        for (let n = 0; n < 30; n++) { const m = (lo + hi) / 2; if (fwd(m) < o) lo = m; else hi = m; }
        inv = (lo + hi) / 2 / o * FACE_FISH_SRC;
      } else if (K > 0) inv = FACE_FISH_SRC / (1 + K);
      mx[i] = R + ox * inv * R - 0.5; my[i] = R + oy * inv * R - 0.5;
    }
    const v = { mx, my }; maps.set(S, v); return v;
  }

  
  const pals = new Map();
  function palette(m) {
    if (pals.has(m)) return pals.get(m);
    const c = FACE_ANIMS[m].color, p = new Uint8Array(256 * 3);
    for (let i = 0; i < 256; i++) {
      const t = i / 255, wh = t > 0.75 ? (t - 0.75) / 0.25 * 0.3 : 0;
      for (let k = 0; k < 3; k++) { const v = c[k] * t; p[i * 3 + k] = Math.min(255, Math.round(v + (255 - v) * wh)); }
    }
    pals.set(m, p); return p;
  }

  let off = null, octx = null, blur = null, bctx = null;
  
  let cells = null;
  function ledCells() {
    if (cells) return cells;
    const W = 170, n = FACE_COLS, P = FACE_PITCH, K = FACE_FISHEYE_K;
    const x0 = (W - n * P) / 2, hw = n * P / 2;
    const m = (bx, by) => { const u = (bx - W / 2) / hw, v = (by - W / 2) / hw, g = (1 + K) / (1 + K * (u * u + v * v));
                            return [W / 2 + (bx - W / 2) * g, W / 2 + (by - W / 2) * g]; };
    const rnd = v => Math.floor(v + 0.5), b = i => x0 + i * P;
    cells = [];
    for (let r = 0; r < n; r++) for (let c = 0; c < n; c++) {
      const xl = rnd(m(b(c), b(r + 0.5))[0]), xr = rnd(m(b(c + 1), b(r + 0.5))[0]);
      const yt = rnd(m(b(c + 0.5), b(r))[1]), yb = rnd(m(b(c + 0.5), b(r + 1))[1]);
      const gap = FACE_PITCH - FACE_LED;
      cells.push([xl, yt, Math.max(1, xr - xl - gap), Math.max(1, yb - yt - gap)]);
    }
    return cells;
  }
  const lround = v => Math.sign(v) * Math.round(Math.abs(v));     
  
  function faceNow(m, ms, gag) {
    if (gag && FACE_GAGS[gag.id]) {
      const e = ms - Math.floor(gag.start * 1000);
      let acc = 0;
      if (e >= 0) for (const [fr, len, mo] of FACE_GAGS[gag.id].steps) {
        if (e < acc + len) return [fr, mo, e];
        acc += len;
      }
    }
    return [frameFor(m, ms), FACE_MOTION[m], ms];
  }
  function drawLed(ctx, m, ms, gag) {
    const c = ctx.canvas, S = Math.min(c.width, c.height), k = S / 170, n = FACE_COLS;
    const [fr, mo, mt] = faceNow(m, ms, gag);
    const rows = FACE_FRAMES[fr].map(h => BigInt("0x" + h));
    const [kx, ax, px, ky, ay, py] = mo;
    const dx = lround(wave(kx, ax, px, mt)), dy = lround(wave(ky, ay, py, mt));
    ctx.fillStyle = "#000"; ctx.fillRect(0, 0, c.width, c.height);
    const col = FACE_ANIMS[m].color, ox = (c.width - S) / 2, oy = (c.height - S) / 2, cl = ledCells();
    ctx.fillStyle = `rgb(${col.join(",")})`;
    for (let r = 0; r < n; r++) {
      const sr = r - dy; if (sr < 0 || sr >= n) continue;
      for (let cc = 0; cc < n; cc++) {
        const sc = cc - dx; if (sc < 0 || sc >= n || !((rows[sr] >> BigInt(sc)) & 1n)) continue;
        const [x, y, w, h] = cl[r * n + cc];
        ctx.fillRect(ox + x * k, oy + y * k, w * k, h * k);
      }
    }
  }

  function draw(ctx, mood, t, gag) {
    if (FACE_PIXEL) {
      const m = typeof mood === "number" ? mood : MOODS.indexOf(mood);
      return drawLed(ctx, m, Math.floor(t * 1000), gag);
    }
    const c = ctx.canvas, S = Math.min(c.width, c.height);
    if (!off || off.width !== S) {
      off = document.createElement("canvas"); off.width = off.height = S;
      octx = off.getContext("2d", { willReadFrequently: true });
      blur = document.createElement("canvas"); blur.width = blur.height = S;
      bctx = blur.getContext("2d", { willReadFrequently: true });
    }
    const m = typeof mood === "number" ? mood : MOODS.indexOf(mood), ms = Math.floor(t * 1000);
    const [fr, mo, mt] = faceNow(m, ms, gag);
    octx.fillStyle = "#000"; octx.fillRect(0, 0, S, S);
    paint(octx, FACE_OPS[fr], S / FACE_D);
    bctx.filter = "none"; bctx.fillStyle = "#000"; bctx.fillRect(0, 0, S, S);   
    bctx.filter = `blur(${(FACE_GLOW_PX * S / 170).toFixed(2)}px)`; bctx.drawImage(off, 0, 0);
    const [kx, ax, px, ky, ay, py] = mo, cell = S / FACE_COLS;
    const dx = wave(kx, ax, px, mt) * cell, dy = wave(ky, ay, py, mt) * cell;

    const src = octx.getImageData(0, 0, S, S).data, gsrc = bctx.getImageData(0, 0, S, S).data;
    const out = ctx.createImageData(S, S), d = out.data, pal = palette(m), GK = FACE_GLOW_MAX / 255 * 2.4;
    const { mx, my } = fishMap(S);
    for (let i = 0, j = 0; i < S * S; i++, j += 4) {
      let v = 0;
      const x = mx[i] - dx, y = my[i] - dy;
      if (x >= 0 && y >= 0 && x < S - 1 && y < S - 1) {          
        const ix = x | 0, iy = y | 0, fx = x - ix, fy = y - iy, p = (iy * S + ix) * 4;
        const bl = (q) => (q[p] + (q[p + 4] - q[p]) * fx) * (1 - fy) + (q[p + S * 4] + (q[p + S * 4 + 4] - q[p + S * 4]) * fx) * fy;
        v = Math.max(bl(src), Math.min(FACE_GLOW_MAX, bl(gsrc) * GK));   
      }
      const k = Math.round(v) * 3;
      d[j] = pal[k]; d[j + 1] = pal[k + 1]; d[j + 2] = pal[k + 2]; d[j + 3] = 255;
    }
    if (c.width !== S || c.height !== S) { ctx.fillStyle = "#000"; ctx.fillRect(0, 0, c.width, c.height); }
    ctx.putImageData(out, (c.width - S) >> 1, (c.height - S) >> 1);
  }
  const GAGS = FACE_GAGS.map(g => g.id);
  const gagLength = id => FACE_GAGS[id] ? FACE_GAGS[id].steps.reduce((a, s) => a + s[1], 0) / 1000 : 0;
  return { draw, MOODS, GAGS, gagLength };
})();
</script>
<script>
const MOODS = [
  ["Мне хорошо!", "Все показатели в норме"],
  ["Спасибо!", "Только что полили"],
  ["Скоро полей", "Почва подсыхает"],
  ["Хочу пить…", "Влажность почвы ниже порога"],
  ["Ням-ням!", "Работает насос"],
  ["Слишком мокро", "Влажность почвы ≥ 90 %"],
  ["Жарко!", "Температура ≥ 30 °C"],
  ["Холодно!", "Температура ≤ 12 °C"],
  ["Мне темно", "Включено вручную"],
  ["Слишком ярко", "Включено вручную"],
  ["Сухой воздух", "Влажность воздуха < 30 %"],
  ["Бак пуст!", "Включено вручную"],
  ["Сплю…", "Включено вручную"],
  ["Ошибка датчика", "Датчик не отвечает"],
  ["Привет!", "Горшок включился"],
];
const $ = id => document.getElementById(id);
let S = null, lastOk = 0, settingsFilled = false;

function toast(msg) { const t = $("toast"); t.textContent = msg; t.style.display = "block"; clearTimeout(toast.h); toast.h = setTimeout(() => t.style.display = "none", 3000); }
async function post(url, data) {
  try {
    const r = await fetch(url, { method: "POST", body: new URLSearchParams(data || {}) });
    const j = await r.json();
    if (!j.ok) toast("Не получилось: " + j.error); return j.ok;
  } catch (e) { toast("Горшок не отвечает"); return false; }
}
function ago(s) {
  if (s < 0) return "ещё не было";
  if (s < 60) return s + " с назад";
  if (s < 3600) return Math.floor(s / 60) + " мин назад";
  return Math.floor(s / 3600) + " ч " + Math.floor(s % 3600 / 60) + " мин назад";
}
function uptime(s) { return Math.floor(s / 3600) + " ч " + String(Math.floor(s % 3600 / 60)).padStart(2, "0") + " мин"; }
const fmt = (v, d = 0) => v.toLocaleString("ru-RU", { minimumFractionDigits: d, maximumFractionDigits: d });


let faceMood = 14, faceGag = null;
const nowS = () => performance.now() / 1000;
function drawFace(s) {
  faceMood = s.mood;
  
  const playing = faceGag && nowS() - faceGag.start < FaceVec.gagLength(faceGag.id);
  if (s.gag >= 0 && (!playing || faceGag.id !== s.gag)) faceGag = { id: s.gag, start: nowS() - s.gagT / 1000 };
}
(function faceLoop() {
  FaceVec.draw($("face").getContext("2d"), faceMood, nowS(), faceGag);
  requestAnimationFrame(faceLoop);
})();


function tile(label, value, unit, digits, note, status) {
  const v = value === null || value === undefined
    ? `<div class="value na">${note || "не подключён"}</div><div class="note"></div>`
    : `<div class="value">${fmt(value, digits)}<small>${unit}</small></div><div class="note">${status || ""}</div>`;
  return `<div class="card tile"><div class="label">${label}</div>${v}</div>`;
}
const st = (cls, icon, text) => `<span class="status ${cls}">${icon} ${text}</span>`;
function renderTiles(s) {
  const t = [];
  const soilStatus = s.soil === null ? "" : s.soil >= 90 ? st("warn", "▲", "слишком мокро")
    : s.soil < s.set.thr ? st("bad", "▼", `ниже порога ${s.set.thr} %`)
    : s.soil < s.set.thr + 10 ? st("warn", "●", "скоро полив") : st("ok", "✓", "в норме");
  t.push(tile("Влажность почвы", s.soil, " %", 0, s.has.soil ? "нет данных" : null, soilStatus));
  const tStatus = s.temp === null ? "" : s.temp >= 30 ? st("bad", "▲", "жарко") : s.temp <= 12 ? st("bad", "▼", "холодно") : st("ok", "✓", "в норме");
  t.push(tile("Температура", s.temp, " °C", 1, s.has.air ? "нет данных" : null, tStatus));
  const hStatus = s.hum === null ? "" : s.hum < 30 ? st("warn", "▼", "сухой воздух") : st("ok", "✓", "в норме");
  t.push(tile("Влажность воздуха", s.hum, " %", 0, s.has.air ? "нет данных" : null, hStatus));
  const bStatus = !s.bat ? "" : s.bat.pct < 20 ? st("bad", "▼", "пора зарядить") : s.bat.pct < 50 ? st("warn", "●", "наполовину") : st("ok", "✓", "заряжен");
  t.push(tile("Аккумулятор", s.bat ? s.bat.pct : null, " %", 0, null, bStatus + (s.bat ? ` <span style="color:var(--muted)">${fmt(s.bat.v, 2)} В</span>` : "")));
  $("tiles").innerHTML = t.join("");
}

function render(s) {
  drawFace(s);
  $("moodTitle").textContent = MOODS[s.mood][0];
  $("moodWhy").textContent = s.demo ? "Демо: эмоции меняются по кругу" : MOODS[s.mood][1] + (s.sim.on ? " (имитация)" : "");
  $("demoBanner").hidden = !s.demo;
  renderTiles(s);

  $("pumpState").innerHTML = !s.has.pump ? "не подключён"
    : s.pump.on ? st("ok", "●", `поливает, ещё ${Math.ceil(s.pump.left / 1000)} с`) : "выключен";
  $("pumpLast").textContent = ago(s.pump.last);
  $("pumpCount").textContent = s.pump.count;
  $("pumpAuto").textContent = s.set.auto ? `вкл., ниже ${s.set.thr} %, пауза ${s.set.cool} мин` : "выключен";
  $("btnWater").disabled = !s.has.pump || s.pump.on;
  $("btnStop").disabled = !s.pump.on;
  $("waterSec").max = s.set.maxSec;

  renderScreen(s); renderSim(s); renderWeather(s); renderWifi(s);
  document.querySelectorAll("#moods button").forEach((b, i) => b.classList.toggle("cur", i === s.mood));

  if (!settingsFilled) {
    settingsFilled = true;
    $("s_thr").value = s.set.thr; $("s_sec").value = s.set.sec; $("s_cool").value = s.set.cool;
    $("s_dry").value = s.set.dry; $("s_wet").value = s.set.wet; $("s_auto").checked = s.set.auto;
    $("waterSec").value = s.set.sec;
  }
  $("calDry").disabled = $("calWet").disabled = !s.has.soil;

  $("events").innerHTML = s.events.length ? s.events.map(([t, txt]) =>
    `<li><time>${ago(s.up - t)}</time><span>${txt.replace(/</g, "&lt;")}</span></li>`).join("")
    : `<li><span style="color:var(--muted)">Пока ничего</span></li>`;

  $("footer").textContent = (s.wifi.online ? `Wi-Fi «${s.wifi.ssid}» · ${s.wifi.ip} · сигнал ${s.wifi.rssi} дБм` : "Wi-Fi не подключён") +
    ` · работает ${uptime(s.up)} · свободно ${Math.round(s.heap / 1024)} КБ`;
}

async function poll() {
  try {
    const r = await fetch("/api/state", { cache: "no-store" });
    S = await r.json(); lastOk = Date.now(); render(S);
  } catch (e) {}
  const online = Date.now() - lastOk < 5000;
  $("linkDot").className = "dot " + (online ? "ok" : "bad");
  $("linkText").textContent = online ? "на связи" : "нет связи с горшком";
}


const CHARTS = [
  { key: "soil", name: "Влажность почвы", unit: " %", d: 0, has: "soil", min: 0, max: 100 },
  { key: "temp", name: "Температура", unit: " °C", d: 1, has: "air" },
  { key: "hum",  name: "Влажность воздуха", unit: " %", d: 0, has: "air", min: 0, max: 100 },
];
function niceRange(vals, cfg) {
  let lo = Math.min(...vals), hi = Math.max(...vals);
  if (cfg.min !== undefined) lo = Math.min(lo, cfg.min);
  if (cfg.max !== undefined) hi = Math.max(hi, cfg.max);
  if (hi - lo < 1e-6) { lo -= 1; hi += 1; }
  const pad = cfg.min === undefined ? (hi - lo) * 0.1 : 0;
  return [lo - pad, hi + pad];
}
function renderCharts(h) {
  lastHist = h;
  const box = $("charts"); box.innerHTML = "";
  const H = 130, L = 34, R = 6, T = 8, B = 18;
  CHARTS.forEach(cfg => {
    const el = document.createElement("div"); el.className = "chart";
    box.appendChild(el);
    const W = Math.max(200, el.clientWidth);         
    const pts = h.t.map((t, i) => [t, h[cfg.key][i]]).filter(p => p[1] !== null);
    const last = pts.length ? pts[pts.length - 1][1] : null;
    el.innerHTML = `<div class="head"><span class="name">${cfg.name}</span><span class="cur">${last === null ? "" : "сейчас " + fmt(last, cfg.d) + cfg.unit}</span></div>`;
    if (pts.length < 2) {
      el.innerHTML += `<div class="empty">${S && !S.has[cfg.has] ? "датчик не подключён" : "данные копятся (точка раз в " + Math.round(h.step / 60) + " мин)"}</div>`;
      return;
    }
    const t1 = h.now, t0 = Math.min(pts[0][0], t1 - 3600);
    const [lo, hi] = niceRange(pts.map(p => p[1]), cfg);
    const x = t => L + (t - t0) / (t1 - t0) * (W - L - R);
    const y = v => T + (1 - (v - lo) / (hi - lo)) * (H - T - B);
    let grid = "";
    for (let i = 0; i <= 2; i++) {
      const v = lo + (hi - lo) * i / 2, yy = y(v);
      grid += `<line x1="${L}" x2="${W - R}" y1="${yy}" y2="${yy}" stroke="var(--grid)" stroke-width="1"/>` +
              `<text x="${L - 6}" y="${yy + 4}" fill="var(--muted)" font-size="10" text-anchor="end">${fmt(v, cfg.d && hi - lo < 10 ? 1 : 0)}</text>`;
    }
    const span = (t1 - t0) / 3600;
    grid += `<text x="${L}" y="${H - 3}" fill="var(--muted)" font-size="10">−${span >= 1 ? fmt(span, span < 10 ? 1 : 0) + " ч" : Math.round(span * 60) + " мин"}</text>` +
            `<text x="${W - R}" y="${H - 3}" fill="var(--muted)" font-size="10" text-anchor="end">сейчас</text>`;
    if (cfg.key === "soil" && S) {
      const yy = y(S.set.thr);
      grid += `<line x1="${L}" x2="${W - R}" y1="${yy}" y2="${yy}" stroke="var(--warn)" stroke-width="1" stroke-dasharray="3 3"/>` +
              `<text x="${W - R}" y="${yy - 4}" fill="var(--muted)" font-size="10" text-anchor="end">порог ${S.set.thr} %</text>`;
    }
    
    let d = "", prev = null;
    h.t.forEach((t, i) => { const v = h[cfg.key][i]; if (v === null) { prev = null; return; }
      d += (prev === null ? "M" : "L") + x(t).toFixed(1) + " " + y(v).toFixed(1); prev = v; });
    el.innerHTML += `<svg viewBox="0 0 ${W} ${H}" role="img" aria-label="${cfg.name} за сутки">
      ${grid}<path d="${d}" fill="none" stroke="var(--led)" stroke-width="2" stroke-linejoin="round" stroke-linecap="round" vector-effect="non-scaling-stroke"/>
      <line class="cx" y1="${T}" y2="${H - B}" stroke="var(--muted)" stroke-width="1" visibility="hidden"/>
      <circle class="cd" r="4" fill="var(--led)" stroke="var(--card)" stroke-width="2" visibility="hidden"/>
      <rect x="${L}" y="0" width="${W - L - R}" height="${H}" fill="transparent"/></svg><div class="tip"></div>`;
    const svg = el.querySelector("svg"), tip = el.querySelector(".tip"), cx = svg.querySelector(".cx"), cd = svg.querySelector(".cd");
    const hide = () => { cx.setAttribute("visibility", "hidden"); cd.setAttribute("visibility", "hidden"); tip.style.display = "none"; };
    svg.addEventListener("pointermove", e => {
      const rc = svg.getBoundingClientRect(), sx = (e.clientX - rc.left) / rc.width * W;
      let best = pts[0]; for (const p of pts) if (Math.abs(x(p[0]) - sx) < Math.abs(x(best[0]) - sx)) best = p;
      const px = x(best[0]), py = y(best[1]);
      cx.setAttribute("x1", px); cx.setAttribute("x2", px); cx.setAttribute("visibility", "visible");
      cd.setAttribute("cx", px); cd.setAttribute("cy", py); cd.setAttribute("visibility", "visible");
      tip.innerHTML = `<b>${fmt(best[1], cfg.d)}${cfg.unit}</b> · ${ago(h.now - best[0])}`;
      tip.style.left = (px / W * rc.width) + "px"; tip.style.top = (py / H * rc.height + (rc.top - el.getBoundingClientRect().top) - 8) + "px";
      tip.style.display = "block";
    });
    svg.addEventListener("pointerleave", hide);
  });
}
let lastHist = null;
addEventListener("resize", () => { clearTimeout(renderCharts.t); renderCharts.t = setTimeout(() => lastHist && renderCharts(lastHist), 200); });
async function pollHistory() {
  try { const r = await fetch("/api/history", { cache: "no-store" }); renderCharts(await r.json()); } catch (e) {}
}


$("moods").innerHTML = MOODS.map(([t], i) => `<button type="button" data-m="${i}">${t}</button>`).join("");
$("moods").addEventListener("click", async e => {
  const b = e.target.closest("button"); if (!b) return;
  if (await post("/api/mood", { m: b.dataset.m })) { toast("Показываю «" + MOODS[b.dataset.m][0] + "»"); poll(); }
});
const GAG_NAMES = { LOOK: "Оглядеться", WINK: "Подмигнуть", YAWN: "Зевнуть", SNEEZE: "Чихнуть", DIZZY: "Голова кружится",
  SING: "Петь", STARS: "Восторг", LAUGH: "Смеяться", KISS: "Поцелуй", SURPRISE: "Удивиться" };
$("gags").innerHTML = FaceVec.GAGS.map((g, i) => `<button type="button" data-g="${i}">${GAG_NAMES[g] || g}</button>`).join("");
$("gags").addEventListener("click", async e => {
  const b = e.target.closest("button"); if (!b) return;
  const g = +b.dataset.g;
  if (await post("/api/gag", { g })) faceGag = { id: g, start: nowS() };
});
$("btnWater").onclick = async () => { if (await post("/api/water", { s: $("waterSec").value })) { toast("Поливаю"); poll(); } };
$("btnStop").onclick = async () => { if (await post("/api/stop")) poll(); };
$("calDry").onclick = async () => { if (await post("/api/calibrate", { which: "dry" })) { toast("Запомнил «сухо»"); settingsFilled = false; poll(); } };
$("calWet").onclick = async () => { if (await post("/api/calibrate", { which: "wet" })) { toast("Запомнил «мокро»"); settingsFilled = false; poll(); } };
$("forget").onclick = async () => {
  if (!confirm("Горшок забудет сеть, перезагрузится и покажет на экране QR-код для новой настройки. Продолжить?")) return;
  if (await post("/api/wifi/forget")) toast("Перезагружаюсь — смотрите на экран горшка");
};
$("settings").addEventListener("submit", async e => {
  e.preventDefault();
  const data = Object.fromEntries(new FormData(e.target)); data.auto = $("s_auto").checked ? "1" : "0";
  if (await post("/api/settings", data)) { toast("Сохранено"); settingsFilled = false; poll(); pollHistory(); }
});


const PAGES = ["Датчики", "Часы", "Погода", "Растение", "Аккумулятор", "Wi-Fi"];
$("pages").innerHTML = PAGES.map((n, i) => `<div class="page"><button type="button" data-p="${i}">${n}</button>
  <label><input type="checkbox" data-m="${i}"> листать</label></div>`).join("");
let screenTouch = 0;
$("pages").addEventListener("click", async e => {
  const b = e.target.closest("button"); if (!b) return;
  if (await post("/api/screen", { page: b.dataset.p })) poll();
});
$("pages").addEventListener("change", async () => {
  screenTouch = Date.now();
  let m = 0; document.querySelectorAll("#pages input").forEach(c => { if (c.checked) m |= 1 << c.dataset.m; });
  if (await post("/api/screen", { mask: m })) poll();
});
$("rot").onchange = async () => { screenTouch = Date.now(); if (await post("/api/screen", { rot: $("rot").value })) poll(); };
function renderScreen(s) {
  document.querySelectorAll("#pages button").forEach((b, i) => b.classList.toggle("cur", i === s.screen.page && !s.pump.on));
  if (Date.now() - screenTouch > 3000) {
    document.querySelectorAll("#pages input").forEach((c, i) => c.checked = !!(s.screen.mask >> i & 1));
    const r = String(s.screen.rot);
    if (![...$("rot").options].some(o => o.value === r)) $("rot").add(new Option(`каждые ${r} с`, r));
    $("rot").value = r;
  }
  $("weatherHint").hidden = s.weather.lat !== null || s.sim.w;
}


const SIMK = ["soil", "temp", "hum", "bat"];
let simTouch = 0;
function simOut() {
  $("o_soil").textContent = $("v_soil").value + " %";
  $("o_temp").textContent = fmt(+$("v_temp").value, 1) + " °C";
  $("o_hum").textContent = $("v_hum").value + " %";
  $("o_wt").textContent = $("wt").value + " °C";
  $("o_bat").textContent = $("v_bat").value + " %";
  SIMK.forEach(k => { $("v_" + k).disabled = !$("has_" + k).checked; $("o_" + k).style.visibility = $("has_" + k).checked ? "" : "hidden"; });
  $("wc").disabled = $("wt").disabled = $("wd").disabled = !$("wOn").checked;
  $("simBox").classList.toggle("off", !$("simOn").checked);
}
function sendSim() {
  simTouch = Date.now(); simOut();
  clearTimeout(sendSim.t);
  sendSim.t = setTimeout(() => {
    const v = k => $("has_" + k).checked ? $("v_" + k).value : "";
    post("/api/sim", { on: $("simOn").checked ? 1 : 0, bat: v("bat"), soil: v("soil"), temp: v("temp"), hum: v("hum"),
      w: $("wOn").checked ? 1 : 0, wt: $("wt").value, wc: $("wc").value, wd: $("wd").checked ? 1 : 0 })
      .then(ok => ok && poll());
  }, 150);
}
["simOn", "wOn", "wc", "wd", ...SIMK.map(k => "has_" + k)].forEach(id => $(id).addEventListener("change", sendSim));
[...SIMK.map(k => "v_" + k), "wt"].forEach(id => $(id).addEventListener("input", sendSim));
function renderSim(s) {
  if (Date.now() - simTouch < 3000) return;          
  const m = s.sim;
  $("simOn").checked = m.on;
  SIMK.forEach(k => { $("has_" + k).checked = m[k] !== null; if (m[k] !== null) $("v_" + k).value = m[k]; });
  $("wOn").checked = m.w;
  if (m.w) { $("wt").value = m.wt; $("wc").value = String(m.wc); $("wd").checked = m.wd; }
  simOut();
}
simOut();


const WX = { 0: "ясно", 1: "почти ясно", 2: "переменная облачность", 3: "пасмурно", 45: "туман", 48: "туман",
  51: "морось", 53: "морось", 55: "морось", 56: "морось", 57: "морось", 61: "дождь", 63: "дождь", 65: "ливень",
  66: "ледяной дождь", 67: "ледяной дождь", 71: "снег", 73: "снег", 75: "сильный снег", 77: "снег",
  80: "ливень", 81: "ливень", 82: "ливень", 85: "снегопад", 86: "снегопад", 95: "гроза", 96: "гроза", 99: "гроза" };
const tzLabel = m => "UTC" + (m < 0 ? "−" : "+") + Math.floor(Math.abs(m) / 60) + (Math.abs(m) % 60 ? ":" + String(Math.abs(m) % 60).padStart(2, "0") : "");
for (let m = -720; m <= 840; m += 30) if (m % 60 === 0 || [-570, -210, 210, 270, 330, 345, 390, 525, 570, 630].includes(m) || m === 345)
  $("tzSel").add(new Option(tzLabel(m) + (m === 300 ? " — Ташкент" : m === 180 ? " — Москва" : ""), m));
let tzTouch = 0;
async function setTz(m) {
  tzTouch = Date.now();
  if (await post("/api/tz", { tz: m })) { toast("Часовой пояс: " + tzLabel(m)); poll(); }
}
$("tzSel").onchange = () => setTz(+$("tzSel").value);
$("tzBrowser").onclick = () => {
  const m = -new Date().getTimezoneOffset();
  if (![...$("tzSel").options].some(o => +o.value === m)) $("tzSel").add(new Option(tzLabel(m), m));
  $("tzSel").value = m; setTz(m);
};
function renderWeather(s) {
  const w = s.weather;
  $("wxCity").textContent = w.city || (w.lat !== null ? `${w.lat}, ${w.lon}` : "не выбран");
  $("cityClear").hidden = w.lat === null;
  $("wxNow").textContent = w.lat === null ? "—" : s.sim.w ? "включена имитация погоды" :
    w.ok ? `${w.temp > 0 ? "+" : ""}${fmt(w.temp, 1)} °C, ${WX[w.code] || "—"} · обновлено ${ago(w.ago)}` : "загружается…";
  $("tzName").textContent = tzLabel(w.tz);
  if (Date.now() - tzTouch > 3000) {
    if (![...$("tzSel").options].some(o => +o.value === w.tz)) $("tzSel").add(new Option(tzLabel(w.tz), w.tz));
    $("tzSel").value = w.tz;
  }
  $("tzTime").textContent = w.time ? new Date((w.time + w.tz * 60) * 1000).toISOString().slice(11, 16) +
    ", " + new Date((w.time + w.tz * 60) * 1000).toLocaleDateString("ru-RU", { day: "numeric", month: "long", timeZone: "UTC" })
    : "ещё не синхронизировано";
}
const esc = t => String(t).replace(/[&<>"]/g, c => ({ "&": "&amp;", "<": "&lt;", ">": "&gt;", '"': "&quot;" })[c]);
let found = [];
$("citySearch").addEventListener("submit", async e => {
  e.preventDefault();
  const q = $("cityQ").value.trim(); if (q.length < 2) return toast("Введите название города");
  $("cityGo").disabled = true; $("cityFound").innerHTML = `<li style="color:var(--muted);font-size:13px">Ищу…</li>`;
  try {
    const j = await (await fetch("/api/geocode?q=" + encodeURIComponent(q), { cache: "no-store" })).json();
    if (!j.ok) { $("cityFound").innerHTML = ""; toast("Не получилось: " + j.error); return; }
    found = j.list;
    $("cityFound").innerHTML = found.length ? found.map((c, i) => `<li><button type="button" data-i="${i}">${esc(c.name)}` +
      `<small>${esc([c.admin, c.country].filter(Boolean).join(", "))}</small></button></li>`).join("")
      : `<li style="color:var(--muted);font-size:13px">Ничего не нашлось</li>`;
  } catch (err) { $("cityFound").innerHTML = ""; toast("Горшок не отвечает"); }
  finally { $("cityGo").disabled = false; }
});
$("cityFound").addEventListener("click", async e => {
  const b = e.target.closest("button"); if (!b) return;
  const c = found[b.dataset.i];
  if (await post("/api/place", { lat: c.lat, lon: c.lon, city: c.name })) {
    toast("Погода для города " + c.name); $("cityFound").innerHTML = ""; $("cityQ").value = ""; poll();
  }
});
$("cityClear").onclick = async () => { if (await post("/api/place", { clear: 1 })) poll(); };

const bars = r => { const n = r > -55 ? 4 : r > -65 ? 3 : r > -75 ? 2 : 1;
  return `<span class="bars">${[4, 7, 10, 12].map((h, i) => `<i style="height:${h}px" class="${i < n ? "on" : ""}"></i>`).join("")}</span>`; };
const sigWord = r => r > -55 ? "отличный" : r > -65 ? "хороший" : r > -75 ? "средний" : "слабый";
function renderWifi(s) {
  const w = s.wifi;
  $("wfSsid").textContent = w.online ? w.ssid : "не подключён";
  $("wfSig").innerHTML = w.online ? `${bars(w.rssi)}${sigWord(w.rssi)}, ${w.rssi} дБм` : "—";
  $("wfIp").innerHTML = w.online ? `${esc(w.ip)} · smartpot.local` : "—";
  $("wfFail").hidden = !w.fail;
  $("wfFail").textContent = w.fail ? `Не удалось подключиться к ${w.fail}. Горшок вернулся к «${w.ssid}».` : "";
}
let nets = [];
function showNets() {
  const cur = S && S.wifi.ssid;
  $("wfList").innerHTML = nets.length ? nets.map((n, i) => `<li><button type="button" data-i="${i}" class="${n.ssid === cur ? "cur" : ""}">` +
    `<span>${bars(n.rssi)}${esc(n.ssid)}</span><small>${n.ssid === cur ? "подключено · " : ""}${n.open ? "открытая" : "🔒"}</small></button></li>`).join("")
    : `<li style="color:var(--muted);font-size:13px">Сетей не найдено</li>`;
}
async function scan(refresh) {
  $("wfScan").disabled = true;
  $("wfList").innerHTML = `<li style="color:var(--muted);font-size:13px">Ищу сети…</li>`;
  try {
    for (let i = 0; i < 20; i++) {
      const r = await (await fetch("/api/scan" + (refresh && i === 0 ? "?refresh=1" : ""), { cache: "no-store" })).json();
      if (!r.busy) { nets = r.list.sort((a, b) => b.rssi - a.rssi); showNets(); return; }
      await new Promise(x => setTimeout(x, 800));
    }
    $("wfList").innerHTML = ""; toast("Поиск сетей не закончился, попробуйте ещё раз");
  } catch (e) { $("wfList").innerHTML = ""; toast("Горшок не отвечает"); }
  finally { $("wfScan").disabled = false; }
}
function pickNet(name, open) {
  $("wfForm").hidden = false; $("wfHint").hidden = true;
  $("wfName").value = name; $("wfPass").value = "";
  $("wfPass").hidden = !!open; $("wfPass").required = !open;
  (name ? (open ? $("wfName") : $("wfPass")) : $("wfName")).focus();
}
$("wfScan").onclick = () => scan(true);
$("wfManual").onclick = e => { e.preventDefault(); pickNet("", false); };
$("wfList").addEventListener("click", e => {
  const b = e.target.closest("button"); if (!b) return;
  const n = nets[b.dataset.i]; pickNet(n.ssid, n.open);
});
$("wfForm").addEventListener("submit", async e => {
  e.preventDefault();
  const ssid = $("wfName").value.trim(); if (!ssid) return toast("Введите название сети");
  if (S && ssid === S.wifi.ssid && !confirm("Горшок уже в этой сети. Переподключиться с новым паролем?")) return;
  if (await post("/api/wifi", { ssid, pass: $("wfPass").hidden ? "" : $("wfPass").value })) {
    toast("Подключаюсь к «" + ssid + "»…"); $("wfForm").hidden = true; $("wfHint").hidden = false; $("wfList").innerHTML = "";
  }
});

poll(); pollHistory();
setInterval(poll, 1000);
setInterval(pollHistory, 60000);
</script>
</body>
</html>
)PAGE";
static const char SETUP_HTML[] PROGMEM = R"PAGE(<!DOCTYPE html>
<html lang="ru">
<head>
<meta charset="utf-8">
<meta name="viewport" content="width=device-width, initial-scale=1">
<title>Умный горшок — настройка Wi-Fi</title>
<style>
  :root { --bg: #0b0f0b; --card: #121812; --line: #1f2a1f; --text: #e3eadf; --muted: #8b9a86;
          --led: #5fb83a; --warn: #e0a33a; --bad: #e5654f; font-family: system-ui, -apple-system, "Segoe UI", Roboto, sans-serif; }
  * { box-sizing: border-box; }
  [hidden] { display: none !important; }
  body { margin: 0; background: var(--bg); color: var(--text); }
  main { max-width: 460px; margin: 0 auto; padding: 20px 16px 32px; display: grid; gap: 14px; }
  h1 { font-size: 22px; margin: 4px 0 0; }
  p { margin: 0; line-height: 1.45; }
  .muted { color: var(--muted); font-size: 14px; }
  .card { background: var(--card); border: 1px solid var(--line); border-radius: 12px; padding: 14px; display: grid; gap: 12px; }
  .nets { display: grid; gap: 6px; }
  .net { display: flex; align-items: center; gap: 10px; padding: 11px 12px; border: 1px solid #2c3d2c; border-radius: 10px;
         background: #0e140e; cursor: pointer; text-align: left; width: 100%; color: var(--text); font: inherit; }
  .net.sel { border-color: var(--led); }
  .net .ssid { flex: 1; overflow: hidden; text-overflow: ellipsis; white-space: nowrap; }
  .bars { display: inline-flex; gap: 2px; align-items: flex-end; height: 14px; }
  .bars i { width: 3px; background: #2c3d2c; border-radius: 1px; }
  .bars i.on { background: var(--led); }
  label { font-size: 14px; color: var(--muted); display: grid; gap: 6px; }
  input { font: inherit; color: var(--text); background: #0e140e; border: 1px solid #2c3d2c; border-radius: 10px; padding: 11px 12px; width: 100%; }
  .row { display: flex; gap: 8px; align-items: center; }
  button.primary, a.primary { font: inherit; font-weight: 600; background: var(--led); color: #0b140a; border: 0; border-radius: 10px;
         padding: 12px 16px; cursor: pointer; text-align: center; text-decoration: none; display: block; }
  button.link { font: inherit; background: none; border: 0; color: var(--led); cursor: pointer; padding: 0; }
  button:disabled { opacity: .45; cursor: not-allowed; }
  .err { color: var(--bad); font-size: 14px; }
  .big { font-size: 20px; font-weight: 700; word-break: break-all; }
  .spinner { width: 22px; height: 22px; border-radius: 50%; border: 3px solid #2c3d2c; border-top-color: var(--led); animation: s 1s linear infinite; }
  @keyframes s { to { transform: rotate(360deg); } }
</style>
</head>
<body>
<main>
  <h1>Подключим горшок к Wi-Fi</h1>
  <p class="muted">Выберите домашнюю сеть и введите пароль. Горшок запомнит её и дальше будет подключаться сам.</p>

  <section class="card" id="formCard">
    <div class="row" style="justify-content:space-between">
      <strong>Сети рядом</strong>
      <button class="link" id="rescan" type="button">Обновить</button>
    </div>
    <div class="nets" id="nets"><div class="row muted"><div class="spinner"></div>Ищу сети…</div></div>
    <form id="form" class="card" style="padding:0;border:0;background:none">
      <label>Сеть<input id="ssid" autocomplete="off" autocapitalize="off" spellcheck="false" placeholder="Имя сети" required></label>
      <label>Пароль<input id="pass" type="password" autocomplete="off" placeholder="Пароль от Wi-Fi"></label>
      <label class="row" style="color:var(--muted)"><input type="checkbox" id="show" style="width:auto"> показать пароль</label>
      <p class="err" id="err" hidden></p>
      <button class="primary" type="submit" id="go">Подключить</button>
    </form>
  </section>

  <section class="card" id="waitCard" hidden>
    <div class="row"><div class="spinner"></div><strong>Подключаюсь к «<span id="waitSsid"></span>»…</strong></div>
    <p class="muted">Это до 20 секунд. Телефон может на миг отключиться от сети SmartPot — это нормально.
      Если страница перестанет отвечать, посмотрите на экран горшка: там будет адрес панели.</p>
  </section>

  <section class="card" id="doneCard" hidden>
    <strong style="color:var(--led)">Готово! Горшок в сети «<span id="doneSsid"></span>»</strong>
    <p>Переключите телефон обратно на домашний Wi-Fi и откройте панель:</p>
    <p class="big" id="doneIp"></p>
    <a class="primary" id="doneLink" href="#">Открыть панель</a>
    <p class="muted">Или <b>http://smartpot.local</b>. Адрес и QR-код к нему показаны на экране горшка;
      позже их можно вызвать снова, удерживая кнопку BOOT 2 секунды.</p>
  </section>
</main>
<script>
const $ = id => document.getElementById(id);
let polling = null;

function bars(rssi) {
  const n = rssi > -55 ? 4 : rssi > -67 ? 3 : rssi > -78 ? 2 : 1;
  return `<span class="bars" aria-label="сигнал ${n} из 4">${[5, 8, 11, 14].map((h, i) => `<i style="height:${h}px" class="${i < n ? "on" : ""}"></i>`).join("")}</span>`;
}
function esc(s) { return s.replace(/[&<>"]/g, c => ({ "&": "&amp;", "<": "&lt;", ">": "&gt;", '"': "&quot;" }[c])); }

async function scan(refresh) {
  if (refresh) $("nets").innerHTML = `<div class="row muted"><div class="spinner"></div>Ищу сети…</div>`;
  try {
    const r = await (await fetch("/api/scan" + (refresh ? "?refresh=1" : ""), { cache: "no-store" })).json();
    if (r.list.length) {
      r.list.sort((a, b) => b.rssi - a.rssi);
      $("nets").innerHTML = r.list.map(n => `<button type="button" class="net" data-ssid="${esc(n.ssid)}" data-open="${n.open}">
        <span class="ssid">${esc(n.ssid)}</span>${n.open ? '<span class="muted">открытая</span>' : "🔒"}${bars(n.rssi)}</button>`).join("");
    } else if (!r.busy) $("nets").innerHTML = `<p class="muted">Сетей не нашлось. Введите имя сети вручную.</p>`;
    if (r.busy) setTimeout(() => scan(false), 1500);
  } catch (e) { setTimeout(() => scan(false), 2000); }
}
$("nets").addEventListener("click", e => {
  const b = e.target.closest(".net"); if (!b) return;
  document.querySelectorAll(".net").forEach(x => x.classList.toggle("sel", x === b));
  $("ssid").value = b.dataset.ssid;
  if (b.dataset.open === "true") $("pass").value = ""; else $("pass").focus();
});
$("rescan").onclick = () => scan(true);
$("show").onchange = e => $("pass").type = e.target.checked ? "text" : "password";

function show(which) { ["formCard", "waitCard", "doneCard"].forEach(id => $(id).hidden = id !== which); }

$("form").addEventListener("submit", async e => {
  e.preventDefault();
  $("err").hidden = true; $("go").disabled = true;
  try {
    const r = await (await fetch("/api/wifi", { method: "POST", body: new URLSearchParams({ ssid: $("ssid").value, pass: $("pass").value }) })).json();
    if (!r.ok) throw new Error(r.error);
    $("waitSsid").textContent = $("ssid").value; show("waitCard");
    clearInterval(polling); polling = setInterval(check, 1500);
  } catch (err) { $("err").textContent = "Не получилось: " + err.message; $("err").hidden = false; }
  $("go").disabled = false;
});

async function check() {
  try {
    const s = await (await fetch("/api/wifi", { cache: "no-store" })).json();
    if (s.state === "online") {
      clearInterval(polling);
      $("doneSsid").textContent = s.ssid; $("doneIp").textContent = "http://" + s.ip;
      $("doneLink").href = "http://" + s.ip + "/"; show("doneCard");
    } else if (s.state === "setup" && s.fail) {
      clearInterval(polling); show("formCard");
      $("err").textContent = "Не получилось: " + s.fail + "."; $("err").hidden = false;
    }
  } catch (e) {}
}

scan(false);
</script>
</body>
</html>
)PAGE";
