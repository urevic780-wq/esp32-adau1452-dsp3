#ifndef WEB_UI_H
#define WEB_UI_H

#include <Arduino.h>

const char INDEX_HTML[] PROGMEM = R"rawliteral(
<!DOCTYPE html>
<html lang="ru">
<head>
<meta charset="UTF-8">
<meta name="viewport" content="width=device-width, initial-scale=1.0, maximum-scale=1.0, user-scalable=no">
<title>ADAU1452 STUDIO DSP</title>
<style>
  :root {
    --bg: #090a0f;
    --card: linear-gradient(145deg, #131620, #0d0f17);
    --border: rgba(56, 189, 248, 0.25);
    --cyan: #00f0ff;
    --gold: #ffb703;
    --pink: #ff2a85;
    --green: #00e676;
    --text: #f4f4f8;
  }
  * { box-sizing: border-box; -webkit-tap-highlight-color: transparent; }
  body {
    font-family: -apple-system, BlinkMacSystemFont, "Segoe UI", Roboto, sans-serif;
    background: radial-gradient(circle at top, #161b2e 0%, var(--bg) 70%);
    color: var(--text); margin: 0; padding: 12px; min-height: 100vh;
  }
  .header {
    display: flex; justify-content: space-between; align-items: center;
    padding: 10px 14px; margin-bottom: 12px; border-radius: 14px;
    background: linear-gradient(90deg, rgba(0,240,255,0.12), rgba(255,42,133,0.12));
    border: 1px solid rgba(255,255,255,0.1);
  }
  .logo { font-weight: 800; font-size: 16px; letter-spacing: 1px; background: linear-gradient(90deg, var(--cyan), var(--gold)); -webkit-background-clip: text; -webkit-text-fill-color: transparent; }
  .card {
    background: var(--card); border-radius: 16px; padding: 15px; margin-bottom: 14px;
    border: 1px solid var(--border); box-shadow: 0 8px 24px rgba(0,0,0,0.6);
  }
  h2 {
    margin: 0 0 12px 0; font-size: 13px; color: var(--cyan);
    text-transform: uppercase; letter-spacing: 1.2px; display: flex; align-items: center; gap: 6px;
  }
  .row { display: flex; justify-content: space-between; align-items: center; margin-bottom: 10px; gap: 8px; }
  input[type=range] {
    -webkit-appearance: none; width: 100%; height: 8px; border-radius: 5px;
    background: #1e2436; outline: none; margin: 8px 0;
  }
  input[type=range]::-webkit-slider-thumb {
    -webkit-appearance: none; width: 22px; height: 22px; border-radius: 50%;
    background: radial-gradient(circle, #fff 20%, var(--cyan) 80%);
    box-shadow: 0 0 12px var(--cyan); cursor: pointer;
  }
  #sub::-webkit-slider-thumb {
    background: radial-gradient(circle, #fff 20%, var(--gold) 80%);
    box-shadow: 0 0 12px var(--gold);
  }
  .btn-group { display: flex; gap: 8px; flex-wrap: wrap; }
  button {
    background: #181c29; color: #cbd5e1; border: 1px solid #2d354c;
    padding: 10px 12px; border-radius: 10px; cursor: pointer; font-weight: 700;
    flex: 1 1 28%; font-size: 12px; transition: all 0.2s ease;
  }
  button:active { transform: scale(0.96); }
  button.active {
    background: linear-gradient(135deg, #0284c7, #00b4d8);
    color: #fff; border-color: var(--cyan); box-shadow: 0 0 15px rgba(0, 240, 255, 0.4);
  }
  button.pwr-on {
    background: linear-gradient(135deg, #059669, #10b981);
    color: #fff; border-color: var(--green); box-shadow: 0 0 15px rgba(0, 230, 118, 0.4);
  }
  button.mute-on {
    background: linear-gradient(135deg, #be123c, #f43f5e);
    color: #fff; border-color: var(--pink); box-shadow: 0 0 15px rgba(255, 42, 133, 0.5);
  }
  .canvas-wrap {
    position: relative; width: 100%; height: 210px; border-radius: 12px;
    overflow: hidden; border: 1px solid rgba(0, 240, 255, 0.3);
    background: #07090e; margin-bottom: 12px; touch-action: none;
  }
  canvas { width: 100%; height: 100%; display: block; }
  select, input[type=number] {
    background: #181c29; color: #fff; border: 1px solid #2d354c;
    padding: 8px; border-radius: 8px; width: 100%; font-size: 13px; font-weight: 600;
  }
  .band-pills { display: flex; gap: 5px; overflow-x: auto; padding-bottom: 6px; margin-bottom: 10px; }
  .pill {
    padding: 6px 11px; border-radius: 20px; font-size: 12px; font-weight: 700;
    background: #181c29; border: 1px solid #2d354c; color: #94a3b8; cursor: pointer; white-space: nowrap;
  }
  .pill.sel { color: #000; border-color: #fff; }
  .grid-3 { display: grid; grid-template-columns: 1fr 1fr 1fr; gap: 8px; }
  .grid-2 { display: grid; grid-template-columns: 1fr 1fr; gap: 8px; }
  label { font-size: 11px; color: #94a3b8; display: block; margin-bottom: 3px; text-transform: uppercase; }
  .val-badge { font-size: 16px; font-weight: 800; color: var(--cyan); }
</style>
</head>
<body>

<div class="header">
  <div class="logo">⚡ ADAU1452 PRO DSP</div>
  <button id="btnPower" class="pwr-on" onclick="togglePower()" style="max-width:115px; flex:none;">POWER ON</button>
</div>

<div class="card">
  <div class="row">
    <h2>Мастер Громкость</h2>
    <span class="val-badge" id="volVal">-20 дБ</span>
  </div>
  <input type="range" id="vol" min="-60" max="0" step="1" value="-20" oninput="setVol(this.value)">
  
  <div class="row" style="margin-top:12px;">
    <h2 style="color:var(--gold); margin:0;">Уровень Сабвуфера</h2>
    <span class="val-badge" id="subVal" style="color:var(--gold);">0.0 дБ</span>
  </div>
  <input type="range" id="sub" min="-24" max="12" step="0.5" value="0" oninput="setSub(this.value)">

  <div class="btn-group" style="margin-top:10px;">
    <button id="in0" onclick="setInput(0)">🔌 АНАЛОГ</button>
    <button id="in1" class="active" onclick="setInput(1)">📶 BT LDAC</button>
    <button id="in2" onclick="setInput(2)">💡 ОПТИКА</button>
    <button id="btnMute" onclick="toggleMute()">🔇 MUTE</button>
  </div>
</div>

<div class="card">
  <h2>Пресеты Акустики Комнаты</h2>
  <div class="btn-group" style="margin-bottom:10px;">
    <button id="pr0" class="active" onclick="loadPreset(0)">1: ОСНОВНОЙ</button>
    <button id="pr1" onclick="loadPreset(1)">2: КИНО / БАС</button>
    <button id="pr2" onclick="loadPreset(2)">3: НОЧНОЙ</button>
    <button id="pr3" onclick="loadPreset(3)">4: DIRECT</button>
  </div>
  <button onclick="savePreset()" style="width:100%; background:linear-gradient(90deg, #0284c7, #6366f1); color:#fff; border:none;">
    💾 СОХРАНИТЬ НАСТРОЙКИ В ПАМЯТЬ DSP
  </button>
</div>

<div class="card">
  <h2>Графический Параметрический Эквалайзер (АЧХ)</h2>
  <div class="row">
    <select id="chSelect" onchange="selectChannel(this.value)">
      <option value="0">🎛 Мастер EQ (Общий тракт — 7 полос)</option>
      <option value="1">🔊 Сабвуфер (Подавление гула — 8 полос)</option>
      <option value="2">🔈 Мидбас Левый (8 полос)</option>
      <option value="3">✨ ВЧ Пищалка Левая (8 полос)</option>
      <option value="4">🔊 Мидбас Правый (8 полос)</option>
      <option value="5">✨ ВЧ Пищалка Правая (8 полос)</option>
    </select>
  </div>

  <div class="canvas-wrap">
    <canvas id="eqCanvas"></canvas>
  </div>

  <div class="band-pills" id="bandPills"></div>

  <div class="grid-3" style="margin-bottom:10px;">
    <div><label>Частота (Гц)</label><input type="number" id="inpF" min="15" max="20000" onchange="manualBandChange()"></div>
    <div><label>Уровень (дБ)</label><input type="number" id="inpG" min="-24" max="15" step="0.5" onchange="manualBandChange()"></div>
    <div><label>Ширина (Q)</label><input type="number" id="inpQ" min="0.3" max="20" step="0.1" onchange="manualBandChange()"></div>
  </div>

  <div class="btn-group">
    <label for="rewFile" style="background:linear-gradient(90deg, rgba(0,240,255,0.15), rgba(0,230,118,0.15)); padding:10px; border-radius:10px; text-align:center; flex:2; cursor:pointer; border:1px dashed var(--cyan); color:var(--cyan); font-weight:700; font-size:12px;">
      📁 ЗАГРУЗИТЬ ЗАМЕР ИЗ REW (.TXT)
    </label>
    <input type="file" id="rewFile" accept=".txt" style="display:none" onchange="importREW(event)">
    <button onclick="resetChannelEQ()" style="flex:1; color:#f87171;">Сброс в 0</button>
  </div>
</div>

<div class="card">
  <h2>Временные Задержки (Сэмплы, 48 = 1 мс)</h2>
  <div class="grid-3">
    <div><label>Сабвуфер</label><input type="number" id="del0" min="0" max="1000" value="0" onchange="setDelay(0, this.value)"></div>
    <div><label>Мид Л</label><input type="number" id="del1" min="0" max="1000" value="0" onchange="setDelay(1, this.value)"></div>
    <div><label>ВЧ Л</label><input type="number" id="del2" min="0" max="1000" value="0" onchange="setDelay(2, this.value)"></div>
    <div><label>Мид П</label><input type="number" id="del3" min="0" max="1000" value="0" onchange="setDelay(3, this.value)"></div>
    <div><label>ВЧ П</label><input type="number" id="del4" min="0" max="1000" value="0" onchange="setDelay(4, this.value)"></div>
  </div>
</div>

<div class="card">
  <h2>Назначение 10 Кнопок Панели</h2>
  <div class="grid-2" id="btnMapContainer"></div>
</div>

<div class="card">
  <h2>Обучение ИК-Пульта (14 Команд)</h2>
  <div class="btn-group" id="irBtnContainer"></div>
  <p id="irStatus" style="font-size:12px; color:var(--gold); margin:8px 0 0 0;">Нажмите кнопку выше, затем нажмите клавишу на пульте.</p>
</div>

<script>
const bandColors = ['#00f0ff', '#00e676', '#ffb703', '#ff2a85', '#a855f7', '#38bdf8', '#fb923c', '#f43f5e'];
const defFreqs =;
let eqData = Array.from({length: 6}, () => Array.from({length: 8}, (_, i) => ({
  f: defFreqs[i], g: 0, q: 2.0
})));

let curCh = 0;
let selBand = 0;
let curPreset = 0;
let pwrState = true;
let muteState = false;
let dragging = false;

const canvas = document.getElementById('eqCanvas');
const ctx = canvas.getContext('2d');

function resizeCanvas() {
  const rect = canvas.parentElement.getBoundingClientRect();
  canvas.width = rect.width * 2;
  canvas.height = rect.height * 2;
  drawEQGraph();
}
window.addEventListener('resize', resizeCanvas);

function freqToX(f, w) {
  const minLog = Math.log10(20);
  const maxLog = Math.log10(20000);
  return ((Math.log10(Math.max(20, Math.min(20000, f))) - minLog) / (maxLog - minLog)) * w;
}
function xToFreq(x, w) {
  const minLog = Math.log10(20);
  const maxLog = Math.log10(20000);
  return Math.pow(10, minLog + (x / w) * (maxLog - minLog));
}
function gainToY(g, h) {

