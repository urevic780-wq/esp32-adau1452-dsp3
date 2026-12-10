#ifndef WEB_UI_H
#define WEB_UI_H

#include <Arduino.h>

const char INDEX_HTML[] PROGMEM = R"=====(
<!DOCTYPE html>
<html lang="ru">
<head>
<meta charset="UTF-8">
<meta name="viewport" content="width=device-width, initial-scale=1.0, maximum-scale=1.0, user-scalable=no">
<title>ADAU1452 STUDIO DSP</title>
<style>
  :root { --bg:#090a0f; --cyan:#00f0ff; --gold:#ffb703; --pink:#ff2a85; --green:#00e676; --text:#f4f4f8; }
  * { box-sizing:border-box; -webkit-tap-highlight-color:transparent; }
  body { font-family:sans-serif; background:radial-gradient(circle at top,#161b2e 0%,var(--bg) 70%); color:var(--text); margin:0; padding:12px; }
  .header { display:flex; justify-content:space-between; align-items:center; padding:10px 14px; margin-bottom:12px; border-radius:14px; background:rgba(0,240,255,0.12); border:1px solid rgba(255,255,255,0.15); }
  .logo { font-weight:800; font-size:16px; color:var(--cyan); }
  .card { background:#11141d; border-radius:16px; padding:14px; margin-bottom:14px; border:1px solid rgba(56,189,248,0.25); }
  h2 { margin:0 0 10px 0; font-size:13px; color:var(--cyan); text-transform:uppercase; letter-spacing:1px; }
  .row { display:flex; justify-content:space-between; align-items:center; margin-bottom:8px; gap:8px; }
  input[type=range] { width:100%; accent-color:var(--cyan); margin:6px 0; }
  .btn-group { display:flex; gap:6px; flex-wrap:wrap; }
  button { background:#181c29; color:#cbd5e1; border:1px solid #2d354c; padding:10px; border-radius:10px; cursor:pointer; font-weight:700; flex:1 1 28%; font-size:12px; }
  button.active { background:#0284c7; color:#fff; border-color:var(--cyan); }
  button.pwr-on { background:#059669; color:#fff; border-color:var(--green); }
  button.mute-on { background:#be123c; color:#fff; border-color:var(--pink); }
  .canvas-wrap { position:relative; width:100%; height:200px; border-radius:12px; overflow:hidden; border:1px solid rgba(0,240,255,0.3); background:#07090e; margin-bottom:10px; touch-action:none; }
  canvas { width:100%; height:100%; display:block; }
  select, input[type=number] { background:#181c29; color:#fff; border:1px solid #2d354c; padding:8px; border-radius:8px; width:100%; font-size:13px; font-weight:600; }
  .band-pills { display:flex; gap:5px; overflow-x:auto; padding-bottom:6px; margin-bottom:8px; }
  .pill { padding:6px 10px; border-radius:20px; font-size:12px; font-weight:700; background:#181c29; border:1px solid #2d354c; color:#94a3b8; cursor:pointer; white-space:nowrap; }
  .pill.sel { color:#000; border-color:#fff; }
  .grid-3 { display:grid; grid-template-columns:1fr 1fr 1fr; gap:6px; }
  .grid-2 { display:grid; grid-template-columns:1fr 1fr; gap:8px; }
  label { font-size:11px; color:#94a3b8; display:block; margin-bottom:2px; }
  .val-badge { font-size:15px; font-weight:800; color:var(--cyan); }
</style>
</head>
<body>

<div class="header">
  <div class="logo">⚡ ADAU1452 PRO DSP</div>
  <button id="btnPower" class="pwr-on" onclick="togglePower()" style="max-width:110px;flex:none;">POWER ON</button>
</div>

<div class="card">
  <div class="row"><h2>Мастер Громкость</h2><span class="val-badge" id="volVal">-20 дБ</span></div>
  <input type="range" id="vol" min="-60" max="0" step="1" value="-20" oninput="setVol(this.value)">
  <div class="row" style="margin-top:10px;"><h2 style="color:var(--gold);margin:0;">Сабвуфер</h2><span class="val-badge" id="subVal" style="color:var(--gold);">0.0 дБ</span></div>
  <input type="range" id="sub" min="-24" max="12" step="0.5" value="0" oninput="setSub(this.value)">
  <div class="btn-group" style="margin-top:8px;">
    <button id="in0" onclick="setInput(0)">🔌 АНАЛОГ</button>
    <button id="in1" class="active" onclick="setInput(1)">📶 BT LDAC</button>
    <button id="in2" onclick="setInput(2)">💡 ОПТИКА</button>
    <button id="btnMute" onclick="toggleMute()">🔇 MUTE</button>
  </div>
</div>

<div class="card">
  <h2>Пресеты Комнаты</h2>
  <div class="btn-group" style="margin-bottom:8px;">
    <button id="pr0" class="active" onclick="loadPreset(0)">1: ОСНОВНОЙ</button>
    <button id="pr1" onclick="loadPreset(1)">2: КИНО / БАС</button>
    <button id="pr2" onclick="loadPreset(2)">3: НОЧНОЙ</button>
    <button id="pr3" onclick="loadPreset(3)">4: DIRECT</button>
  </div>
  <button onclick="savePreset()" style="width:100%;background:#0284c7;color:#fff;border:none;">💾 СОХРАНИТЬ В ПАМЯТЬ ESP32</button>
</div>

<div class="card">
  <h2>Кроссовер и Режим АС</h2>
  <div class="btn-group" style="margin-bottom:10px;">
    <button onclick="setSpkMode('4ch')">🔊 4 КОЛОНКИ (FULL)</button>
    <button onclick="setSpkMode('biamp')">🎛 БИ-АМПИНГ (2-WAY)</button>
  </div>
  <div class="row"><label style="color:var(--gold);">Сабсоник (Снизу Саб)</label><span class="val-badge" id="ssVal" style="color:var(--gold);">25 Гц</span></div>
  <input type="range" id="ssFreq" min="15" max="50" step="1" value="25" oninput="updSubXover()">
  <div class="row"><label style="color:var(--gold);">Срез Сабвуфера Сверху</label><span class="val-badge" id="slpVal" style="color:var(--gold);">80 Гц</span></div>
  <input type="range" id="slpFreq" min="40" max="150" step="1" value="80" oninput="updSubXover()">
  <div class="btn-group" style="margin-bottom:12px;">
    <button id="btnSubPh" onclick="toggleSubPhase()">🔄 ФАЗА САБА: 0°</button>
  </div>

  <div class="row">
    <select id="xoCh" onchange="syncXoChUI()">
      <option value="0">🔈 Канал 1: Мидбас Левый</option>
      <option value="1">✨ Канал 2: ВЧ Пищалка Левая</option>
      <option value="2">🔊 Канал 3: Мидбас Правый</option>
      <option value="3">✨ Канал 4: ВЧ Пищалка Правая</option>
    </select>
  </div>
  <div class="grid-2" style="margin-bottom:8px;">
    <div><label>Срез Снизу (HPF, Гц)</label><input type="number" id="xoHpf" min="20" max="10000" value="80" onchange="updChXover()"></div>
    <div><label>Срез Сверху (LPF, Гц)</label><input type="number" id="xoLpf" min="200" max="20000" value="2500" onchange="updChXover()"></div>
  </div>
  <div class="btn-group" id="chPhRow" style="display:none;">
    <button id="btnChPh" onclick="toggleChPhase()">🔄 ФАЗА ВЧ: 0°</button>
  </div>
</div>

<div class="card">
  <h2>Графический Параметрический EQ (АЧХ)</h2>
  <div class="row">
    <select id="chSelect" onchange="selectChannel(this.value)">
      <option value="0">🎛 Мастер EQ (Общий — 7 полос)</option>
      <option value="1">🔊 Сабвуфер (Гул комнаты — 6 полос)</option>
      <option value="2">🔈 Мидбас Левый (6 полос)</option>
      <option value="3">✨ ВЧ Пищалка Левая (6 полос)</option>
      <option value="4">🔊 Мидбас Правый (6 полос)</option>
      <option value="5">✨ ВЧ Пищалка Правая (6 полос)</option>
    </select>
  </div>
  <div class="canvas-wrap"><canvas id="eqCanvas"></canvas></div>
  <div class="band-pills" id="bandPills"></div>
  <div class="grid-3" style="margin-bottom:8px;">
    <div><label>Частота (Гц)</label><input type="number" id="inpF" min="15" max="20000" onchange="manualBandChange()"></div>
    <div><label>Уровень (дБ)</label><input type="number" id="inpG" min="-24" max="15" step="0.5" onchange="manualBandChange()"></div>
    <div><label>Ширина (Q)</label><input type="number" id="inpQ" min="0.3" max="20" step="0.1" onchange="manualBandChange()"></div>
  </div>
  <div class="btn-group">
    <label for="rewFile" style="background:#181c29;padding:10px;border-radius:10px;text-align:center;flex:2;cursor:pointer;border:1px dashed var(--cyan);color:var(--cyan);font-weight:700;font-size:12px;">📁 ЗАГРУЗИТЬ ИЗ REW (.TXT)</label>
    <input type="file" id="rewFile" accept=".txt" style="display:none" onchange="importREW(event)">
    <button onclick="resetChannelEQ()" style="flex:1;color:#f87171;">Сброс в 0</button>
  </div>
</div>

<div class="card">
  <h2>Задержки (Сэмплы, 48 = 1 мс)</h2>
  <div class="grid-3">
    <div><label>Сабвуфер</label><input type="number" id="del0" min="0" max="1000" value="0" onchange="setDelay(0,this.value)"></div>
    <div><label>Мид Л</label><input type="number" id="del1" min="0" max="1000" value="0" onchange="setDelay(1,this.value)"></div>
    <div><label>ВЧ Л</label><input type="number" id="del2" min="0" max="1000" value="0" onchange="setDelay(2,this.value)"></div>
    <div><label>Мид П</label><input type="number" id="del3" min="0" max="1000" value="0" onchange="setDelay(3,this.value)"></div>
    <div><label>ВЧ П</label><input type="number" id="del4" min="0" max="1000" value="0" onchange="setDelay(4,this.value)"></div>
  </div>
</div>

<div class="card">
  <h2>10 Кнопок Панели</h2>
  <div class="grid-2" id="btnMapContainer"></div>
</div>

<div class="card">
  <h2>Обучение ИК-Пульта (14 Команд)</h2>
  <div class="btn-group" id="irBtnContainer"></div>
  <p id="irStatus" style="font-size:12px;color:var(--gold);margin:8px 0 0 0;">Нажмите кнопку выше, затем клавишу на пульте.</p>
</div>

<div class="card">
  <h2>Обновление Прошивки (OTA по Wi-Fi)</h2>
  <div class="btn-group">
    <label for="otaFile" style="background:#181c29;padding:10px;border-radius:10px;text-align:center;flex:2;cursor:pointer;border:1px dashed var(--gold);color:var(--gold);font-weight:700;font-size:12px;">📦 ВЫБРАТЬ ПРОШИВКУ (.BIN)</label>
    <input type="file" id="otaFile" accept=".bin" style="display:none" onchange="uploadOTA(event)">
  </div>
  <p id="otaStatus" style="font-size:12px;color:#94a3b8;margin:8px 0 0 0;">Выберите файл .bin для обновления по воздуху.</p>
</div>

<script>
const bandColors = new Array('#00f0ff','#00e676','#ffb703','#ff2a85','#a855f7','#38bdf8','#fb923c','#f43f5e');
const defFreqs = new Array(40,80,160,400,1000,3000,7000,14000);
let eqData = new Array(6);
for (let c=0; c<6; c++) {
  eqData[c] = new Array(8);
  for (let b=0; b<8; b++) eqData[c][b] = {f:defFreqs[b], g:0, q:2.0};
}
let curCh=0, selBand=0, curPreset=0, pwrState=true, muteState=false, dragging=false;
let subPh=0;
let chHpf = new Array(80, 2500, 80, 2500);
let chLpf = new Array(2500, 20000, 2500, 20000);
let chPh  = new Array(0, 0, 0, 0);
