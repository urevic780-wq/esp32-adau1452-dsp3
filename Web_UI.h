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
  <h2>Графический Параметрический EQ (АЧХ)</h2>
  <div class="row">
    <select id="chSelect" onchange="selectChannel(this.value)">
      <option value="0">🎛 Мастер EQ (Общий — 7 полос)</option>
      <option value="1">🔊 Сабвуфер (Гул комнаты — 8 полос)</option>
      <option value="2">🔈 Мидбас Левый (8 полос)</option>
      <option value="3">✨ ВЧ Пищалка Левая (8 полос)</option>
      <option value="4">🔊 Мидбас Правый (8 полос)</option>
      <option value="5">✨ ВЧ Пищалка Правая (8 полос)</option>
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

<script>
const bandColors = ['#00f0ff','#00e676','#ffb703','#ff2a85','#a855f7','#38bdf8','#fb923c','#f43f5e'];
let eqData = Array.from({length:6}, () => Array.from({length:8}, (_, i) => ({f:[40,80,160,400,1000,3000,7000,14000][i], g:0, q:2.0})));
let curCh=0, selBand=0, curPreset=0, pwrState=true, muteState=false, dragging=false;
const canvas = document.getElementById('eqCanvas'), ctx = canvas.getContext('2d');

function resizeCanvas() {
  const r = canvas.parentElement.getBoundingClientRect();
  canvas.width = r.width * 2; canvas.height = r.height * 2; drawEQGraph();
}
window.addEventListener('resize', resizeCanvas);

function freqToX(f, w) { return ((Math.log10(Math.max(20,Math.min(20000,f))) - Math.log10(20)) / (Math.log10(20000) - Math.log10(20))) * w; }
function xToFreq(x, w) { return Math.pow(10, Math.log10(20) + (x / w) * (Math.log10(20000) - Math.log10(20))); }
function gainToY(g, h) { return ((15 - g) / 39) * h; }
function yToGain(y, h) { return Math.max(-24, Math.min(15, 15 - (y / h) * 39)); }

function calcMag(f, f0, gDb, Q) {
  if (Math.abs(gDb) < 0.05) return 0;
  const Fs=48000, A=Math.pow(10,gDb/40), w0=2*Math.PI*f0/Fs, al=Math.sin(w0)/(2*Q), cw=Math.cos(w0);
  const b0=1+al*A, b1=-2*cw, b2=1-al*A, a0=1+al/A, a1=-2*cw, a2=1-al/A;
  const w=2*Math.PI*f/Fs, c1=Math.cos(w), s1=Math.sin(w), c2=Math.cos(2*w), s2=Math.sin(2*w);
  const nR=b0+b1*c1+b2*c2, nI=-b1*s1-b2*s2, dR=a0+a1*c1+a2*c2, dI=-a1*s1-a2*s2;
  return 10 * Math.log10(Math.max(1e-10, (nR*nR+nI*nI)/(dR*dR+dI*dI)));
}

function drawEQGraph() {
  const w=canvas.width, h=canvas.height;
  ctx.clearRect(0,0,w,h); ctx.font='18px sans-serif'; ctx.fillStyle='rgba(255,255,255,0.35)';
  [30,60,120,250,500,1000,2500,5000,12000].forEach(f => {
    const x=freqToX(f,w); ctx.strokeStyle='rgba(255,255,255,0.07)'; ctx.lineWidth=2;
    ctx.beginPath(); ctx.moveTo(x,0); ctx.lineTo(x,h); ctx.stroke();
    ctx.fillText(f>=1000?(f/1000)+'k':f, x+4, h-6);
  });
  [12,6,0,-6,-12,-18].forEach(db => {
    const y=gainToY(db,h); ctx.strokeStyle=(db===0)?'rgba(0,240,255,0.35)':'rgba(255,255,255,0.07)';
    ctx.beginPath(); ctx.moveTo(0,y); ctx.lineTo(w,y); ctx.stroke();
    ctx.fillText((db>0?'+':'')+db, 6, y-4);
  });
  const maxB = (curCh==0)?7:8;
  ctx.beginPath();
  for (let px=0; px<=w; px+=4) {
    const f=xToFreq(px,w); let tot=0;
    for (let b=0; b<maxB; b++) tot += calcMag(f, eqData[curCh][b].f, eqData[curCh][b].g, eqData[curCh][b].q);
    const py=gainToY(tot,h);
    if (px===0) ctx.moveTo(px,py); else ctx.lineTo(px,py);
  }
  ctx.strokeStyle='#00f0ff'; ctx.lineWidth=4; ctx.stroke();

  for (let b=0; b<maxB; b++) {
    const band=eqData[curCh][b], bx=freqToX(band.f,w), by=gainToY(band.g,h);
    ctx.beginPath(); ctx.arc(bx,by,(b===selBand)?16:12,0,Math.PI*2);
    ctx.fillStyle=bandColors[b]; ctx.fill();
    if (b===selBand) { ctx.lineWidth=3; ctx.strokeStyle='#fff'; ctx.stroke(); }
