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
  const fMarks = new Array(30,60,120,250,500,1000,2500,5000,12000);
  for (let i=0; i<fMarks.length; i++) {
    const f=fMarks[i], x=freqToX(f,w);
    ctx.strokeStyle='rgba(255,255,255,0.07)'; ctx.lineWidth=2;
    ctx.beginPath(); ctx.moveTo(x,0); ctx.lineTo(x,h); ctx.stroke();
    ctx.fillText(f>=1000?(f/1000)+'k':f, x+4, h-6);
  }
  const dbMarks = new Array(12,6,0,-6,-12,-18);
  for (let i=0; i<dbMarks.length; i++) {
    const db=dbMarks[i], y=gainToY(db,h);
    ctx.strokeStyle=(db===0)?'rgba(0,240,255,0.35)':'rgba(255,255,255,0.07)';
    ctx.beginPath(); ctx.moveTo(0,y); ctx.lineTo(w,y); ctx.stroke();
    ctx.fillText((db>0?'+':'')+db, 6, y-4);
  }
  const maxB = (curCh==0)?7:6;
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
    ctx.fillStyle='#000'; ctx.font='bold 16px sans-serif'; ctx.textAlign='center'; ctx.textBaseline='middle';
    ctx.fillText(b+1, bx, by); ctx.textAlign='left'; ctx.textBaseline='alphabetic';
  }
}

function renderPills() {
  const maxB = (curCh==0)?7:6, box = document.getElementById('bandPills');
  box.innerHTML = '';
  for (let b=0; b<maxB; b++) {
    const d = document.createElement('div');
    d.className = 'pill' + (b===selBand?' sel':'');
    if (b===selBand) d.style.background = bandColors[b];
    d.innerText = 'B'+(b+1)+' ('+Math.round(eqData[curCh][b].f)+'Hz)';
    d.onclick = () => { selBand=b; syncBandInputs(); renderPills(); drawEQGraph(); };
    box.appendChild(d);
  }
}

function syncBandInputs() {
  const b = eqData[curCh][selBand];
  document.getElementById('inpF').value = Math.round(b.f);
  document.getElementById('inpG').value = b.g.toFixed(1);
  document.getElementById('inpQ').value = b.q.toFixed(1);
}

function sendBand(b) {
  const d = eqData[curCh][b];
  fetch('/api/eq?ch=' + curCh + '&b=' + b + '&f=' + d.f.toFixed(1) + '&g=' + d.g.toFixed(2) + '&q=' + d.q.toFixed(2));
}

function manualBandChange() {
  const b = eqData[curCh][selBand];
  b.f = Math.max(15, Math.min(20000, parseFloat(document.getElementById('inpF').value)||100));
  b.g = Math.max(-24, Math.min(15, parseFloat(document.getElementById('inpG').value)||0));
  b.q = Math.max(0.3, Math.min(20, parseFloat(document.getElementById('inpQ').value)||2));
  sendBand(selBand); renderPills(); drawEQGraph();
}

function selectChannel(ch) { curCh = parseInt(ch); selBand = 0; syncBandInputs(); renderPills(); drawEQGraph(); }

function resetChannelEQ() {
  const maxB = (curCh==0)?7:6;
  for (let b=0; b<maxB; b++) { eqData[curCh][b].g = 0; sendBand(b); }
  syncBandInputs(); renderPills(); drawEQGraph();
}

function importREW(e) {
  const file = e.target.files[0]; if (!file) return;
  const reader = new FileReader();
  reader.onload = function(ev) {
    const lines = ev.target.result.split('\n'); let idx = 0, maxB = (curCh==0)?7:6;
    for (let i=0; i<lines.length; i++) {
      const line = lines[i];
      if (idx >= maxB || line.indexOf('ON') === -1) continue;
      const m = line.match(/Fc\s+([\d.]+)\s+Hz\s+Gain\s+([-\d.]+)\s+dB\s+Q\s+([\d.]+)/i);
      if (m) {
        eqData[curCh][idx] = {f:parseFloat(m[1]), g:parseFloat(m[2]), q:parseFloat(m[3])};
        sendBand(idx); idx++;
      }
    }
    syncBandInputs(); renderPills(); drawEQGraph(); alert('Загружено фильтров из REW: ' + idx);
  };
  reader.readAsText(file);
}

function handlePointer(e, isStart) {
  const rect = canvas.getBoundingClientRect();
  const pt = e.touches ? e.touches[0] : e;
  const x = (pt.clientX - rect.left) * 2, y = (pt.clientY - rect.top) * 2;
  const maxB = (curCh==0)?7:6;
  if (isStart) {
    let minD = 9999;
    for (let b=0; b<maxB; b++) {
      const dist = Math.hypot(freqToX(eqData[curCh][b].f, canvas.width) - x, gainToY(eqData[curCh][b].g, canvas.height) - y);
      if (dist < minD && dist < 50) { minD = dist; selBand = b; dragging = true; }
    }
    renderPills(); syncBandInputs(); drawEQGraph();
  } else if (dragging) {
    eqData[curCh][selBand].f = Math.round(xToFreq(Math.max(0, Math.min(canvas.width, x)), canvas.width));
    eqData[curCh][selBand].g = Math.round(yToGain(Math.max(0, Math.min(canvas.height, y)), canvas.height) * 2) / 2;
    syncBandInputs(); renderPills(); drawEQGraph();
  }
}
canvas.addEventListener('mousedown', e => handlePointer(e, true));
canvas.addEventListener('mousemove', e => handlePointer(e, false));
window.addEventListener('mouseup', () => { if (dragging) { dragging=false; sendBand(selBand); } });
canvas.addEventListener('touchstart', e => { e.preventDefault(); handlePointer(e, true); });
canvas.addEventListener('touchmove', e => { e.preventDefault(); handlePointer(e, false); });
canvas.addEventListener('touchend', () => { if (dragging) { dragging=false; sendBand(selBand); } });

function updSubXover() {
  const ss = document.getElementById('ssFreq').value, slp = document.getElementById('slpFreq').value;
  document.getElementById('ssVal').innerText = ss + ' Гц';
  document.getElementById('slpVal').innerText = slp + ' Гц';
  fetch('/api/xover?ss=' + ss + '&slp=' + slp);
}
function toggleSubPhase() {
  subPh = subPh ? 0 : 1;
  const b = document.getElementById('btnSubPh');
  b.classList.toggle('active', subPh===1);
  b.innerText = '🔄 ФАЗА САБА: ' + (subPh ? '180°' : '0°');
  fetch('/api/xover?sph=' + subPh);
}
function syncXoChUI() {
  const c = parseInt(document.getElementById('xoCh').value);
  document.getElementById('xoHpf').value = Math.round(chHpf[c]);
  document.getElementById('xoLpf').value = Math.round(chLpf[c]);
  const isTw = (c === 1 || c === 3);
  document.getElementById('chPhRow').style.display = isTw ? 'flex' : 'none';
  if (isTw) {
    const b = document.getElementById('btnChPh');
    b.classList.toggle('active', chPh[c]===1);
    b.innerText = '🔄 ФАЗА ВЧ: ' + (chPh[c] ? '180°' : '0°');
  }
}
function updChXover() {
  const c = parseInt(document.getElementById('xoCh').value);
  chHpf[c] = parseFloat(document.getElementById('xoHpf').value)||80;
  chLpf[c] = parseFloat(document.getElementById('xoLpf').value)||20000;
  fetch('/api/xover?ch=' + c + '&hpf=' + chHpf[c] + '&lpf=' + chLpf[c]);
}
function toggleChPhase() {
  const c = parseInt(document.getElementById('xoCh').value);
  chPh[c] = chPh[c] ? 0 : 1;
  syncXoChUI();
  fetch('/api/xover?ch=' + c + '&ph=' + chPh[c]);
}
function setSpkMode(m) {
  const slp = parseFloat(document.getElementById('slpFreq').value)||80;
  if (m === '4ch') {
    chHpf = new Array(slp, slp, slp, slp);
    chLpf = new Array(20000, 20000, 20000, 20000);
    chPh  = new Array(0, 0, 0, 0);
  } else {
    chHpf = new Array(slp, 2500, slp, 2500);
    chLpf = new Array(2500, 20000, 2500, 20000);
    chPh  = new Array(0, 0, 0, 0);
  }
  syncXoChUI();
  fetch('/api/xover?mode=' + m);
}

function setVol(v) { document.getElementById('volVal').innerText = v + ' дБ'; fetch('/api/vol?v=' + v); }
function setSub(v) { document.getElementById('subVal').innerText = parseFloat(v).toFixed(1) + ' дБ'; fetch('/api/sub?v=' + v); }
function setInput(i) {
  for (let n=0; n<3; n++) document.getElementById('in'+n).classList.toggle('active', n===i);
  fetch('/api/in?i=' + i);
}
function toggleMute() { muteState = !muteState; document.getElementById('btnMute').classList.toggle('mute-on', muteState); fetch('/api/cmd?c=mute'); }
function togglePower() {
  pwrState = !pwrState;
  const b = document.getElementById('btnPower');
  b.className = pwrState ? 'pwr-on' : ''; b.innerText = pwrState ? 'POWER ON' : 'STANDBY';
  fetch('/api/cmd?c=power');
}
function setDelay(ch, v) {
  fetch('/api/del?ch=' + ch + '&v=' + v);
}

function loadPreset(p) {
  curPreset = p;
  for (let i = 0; i < 4; i++) document.getElementById('pr' + i).classList.toggle('active', i === p);
  fetch('/api/preset?load=' + p)
    .then(r => r.json())
    .then(d => {
      if (d.ss !== undefined) { document.getElementById('ssFreq').value = d.ss; document.getElementById('ssVal').innerText = d.ss + ' Гц'; }
      if (d.slp !== undefined) { document.getElementById('slpFreq').value = d.slp; document.getElementById('slpVal').innerText = d.slp + ' Гц'; }
      if (d.sph !== undefined) {
        subPh = d.sph;
        const b = document.getElementById('btnSubPh');
        b.classList.toggle('active', subPh === 1);
        b.innerText = '🔄 ФАЗА САБА: ' + (subPh ? '180°' : '0°');
      }
      if (d.hpf) chHpf = d.hpf;
      if (d.lpf) chLpf = d.lpf;
      if (d.cph) chPh = d.cph;
      if (d.eq) eqData = d.eq;
      syncXoChUI();
      syncBandInputs();
      renderPills();
      drawEQGraph();
    });
}

function savePreset() {
  fetch('/api/preset?save=' + curPreset).then(() => alert('Пресет ' + (curPreset + 1) + ' сохранён в ESP32!'));
}

const btnActionsList = [
  '0: Питание (Power)', '1: Вход по кругу', '2: Mute', '3: Пресет по кругу',
  '4: Пресет 1', '5: Пресет 2', '6: Пресет 3', '7: Пресет 4',
  '8: Саб +1 дБ', '9: Саб -1 дБ', '10: Вход Аналог', '11: Вход BT LDAC', '12: Вход Оптика'
];
const defBtnAct =;

function initPanelButtons() {
  const box = document.getElementById('btnMapContainer');
  box.innerHTML = '';
  for (let i = 0; i < 10; i++) {
    const wrap = document.createElement('div');
    const lbl = document.createElement('label');
    lbl.innerText = 'Кнопка ' + (i + 1);
    const sel = document.createElement('select');
    btnActionsList.forEach((txt, idx) => {
      const opt = document.createElement('option');
      opt.value = idx;
      opt.innerText = txt;
      if (idx === defBtnAct[i]) opt.selected = true;
      sel.appendChild(opt);
    });
    sel.onchange = () => fetch('/api/btnmap?b=' + i + '&a=' + sel.value);
    wrap.appendChild(lbl);
    wrap.appendChild(sel);
    box.appendChild(wrap);
  }
}

const irCmdNames = [
  'Громкость +', 'Громкость -', 'Саб +', 'Саб -', 'Mute', 'Power',
  'Вход (Круг)', 'Вход Аналог', 'Вход BT', 'Вход Оптика',
  'Пресет 1', 'Пресет 2', 'Пресет 3', 'Пресет 4'
];

function initIRButtons() {
  const box = document.getElementById('irBtnContainer');
  box.innerHTML = '';
  irCmdNames.forEach((name, idx) => {
    const btn = document.createElement('button');
    btn.innerText = (idx + 1) + ': ' + name;
    btn.onclick = () => {
      document.getElementById('irStatus').innerText = '⏳ Ожидание сигнала пульта для: ' + name + '...';
      fetch('/api/ir?learn=' + idx);
    };
    box.appendChild(btn);
  });
}

function uploadOTA(e) {
  const file = e.target.files[0];
  if (!file) return;
  const st = document.getElementById('otaStatus');
  st.innerText = 'Загрузка прошивки: ' + file.name + '...';
  const fd = new FormData();
  fd.append('update', file);
  fetch('/update', { method: 'POST', body: fd })
    .then(r => r.text())
    .then(t => { st.innerText = (t === 'OK') ? '✅ Готово! ESP32 перезагружается...' : '❌ Ошибка обновления!'; })
    .catch(() => { st.innerText = '❌ Ошибка соединения при загрузке.'; });
}

window.addEventListener('DOMContentLoaded', () => {
  initPanelButtons();
  initIRButtons();
  syncBandInputs();
  renderPills();
  resizeCanvas();
});
</script>
</body>
</html>
)=====";

#endif
