#pragma once
#include <Arduino.h>

// The web app, served at "/". Plain HTML/JS, no external resources
// (works in access-point mode without internet).
const char INDEX_HTML[] PROGMEM = R"HTML(<!doctype html>
<html lang="en"><head>
<meta charset="utf-8"><meta name="viewport" content="width=device-width,initial-scale=1">
<meta name="theme-color" content="#0b0b0c"><meta name="apple-mobile-web-app-capable" content="yes">
<title>Alarm Clock</title>
<style>
:root{--bg:#0b0b0c;--card:#161618;--line:#2a2a2f;--text:#ececef;--dim:#8a8a93;--accent:#ff9f43;--danger:#ff5c5c}
*{box-sizing:border-box}
body{margin:0 auto;max-width:560px;padding:16px;background:var(--bg);color:var(--text);font:16px/1.4 system-ui,-apple-system,"Segoe UI",Roboto,sans-serif}
header{text-align:center;padding:24px 0 16px}
#clock{font-size:72px;font-weight:200;letter-spacing:2px;font-variant-numeric:tabular-nums}
#date{color:var(--dim)}
#status{margin-top:8px;color:var(--accent);min-height:1.4em}
h2{display:flex;justify-content:space-between;align-items:center;font-size:18px;font-weight:600;margin:28px 0 10px}
button{background:var(--card);color:var(--text);border:1px solid var(--line);border-radius:10px;padding:12px;font:inherit;cursor:pointer}
button:active{transform:scale(.97)}
button.small{padding:6px 12px;font-size:14px}
button.primary{background:var(--accent);border-color:var(--accent);color:#000;font-weight:600}
button.danger{color:var(--danger)}
.actions{display:grid;grid-template-columns:repeat(4,1fr);gap:8px}
.card{background:var(--card);border:1px solid var(--line);border-radius:14px;padding:14px;margin-bottom:10px}
.alarm.off{opacity:.55}
.row{display:flex;justify-content:space-between;align-items:center;gap:10px}
input{background:#0f0f11;color:var(--text);border:1px solid var(--line);border-radius:8px;padding:8px;font:inherit}
input[type=time]{font-size:32px;font-weight:300;padding:2px 6px;color-scheme:dark}
input[type=number]{width:70px}
input[type=range]{width:55%;accent-color:var(--accent);padding:0}
input[type=color]{width:60px;height:36px;padding:2px}
select{background:#0f0f11;color:var(--text);border:1px solid var(--line);border-radius:8px;padding:8px;font:inherit}
input.label{width:100%;margin:10px 0}
.days{display:grid;grid-template-columns:repeat(7,1fr);gap:4px;margin-bottom:10px}
.day{padding:8px 0;font-size:13px;color:var(--dim)}
.day.on{background:var(--accent);border-color:var(--accent);color:#000;font-weight:600}
.hint{color:var(--dim);font-size:13px;margin-top:6px}
.switch{position:relative;width:52px;height:30px;flex:none}
.switch input{opacity:0;width:0;height:0}
.switch span{position:absolute;inset:0;background:var(--line);border-radius:30px;transition:.2s}
.switch span:before{content:"";position:absolute;width:24px;height:24px;left:3px;top:3px;background:#fff;border-radius:50%;transition:.2s}
.switch input:checked+span{background:var(--accent)}
.switch input:checked+span:before{transform:translateX(22px)}
.settings label{display:flex;justify-content:space-between;align-items:center;gap:10px;padding:6px 0}
.settings input[type=text]{width:60%}
#sync{width:100%;margin-top:12px}
#savebar{position:sticky;bottom:12px;display:flex;justify-content:space-between;align-items:center;background:var(--card);border:1px solid var(--accent);border-radius:14px;padding:10px 14px;margin-top:16px}
#err{color:var(--danger);font-size:14px}
</style></head><body>
<header><div id="clock">--:--</div><div id="date">&nbsp;</div><div id="status">connecting...</div></header>
<div class="actions">
  <button data-act="snooze">Snooze</button><button data-act="stop">Stop</button>
  <button data-act="light">Light</button><button data-act="test">Test</button>
</div>
<button id="sync" hidden>Set clock to this phone's time</button>
<h2>Alarms <button id="add" class="small">+ Add</button></h2>
<div id="alarms"></div>
<h2>Settings</h2>
<div class="card settings">
  <label>Snooze (min)<input type="number" id="snoozeMin" min="1" max="60"></label>
  <label>Stop ringing after (min)<input type="number" id="ringTimeoutMin" min="1" max="120"></label>
  <label>Light stays on after alarm (min)<input type="number" id="lightAutoOffMin" min="0" max="240"></label>
  <label>Timezone (POSIX)<input type="text" id="tz"></label>
</div>
<h2>Display</h2>
<div class="card settings">
  <label>Colour<input type="color" id="displayColor"></label>
  <label>Brightness<input type="range" id="displayBrightness" min="1" max="150"></label>
  <label>Show<select id="testDigit"><option value="-1">Clock (last minute digit)</option>
    <option>0</option><option>1</option><option>2</option><option>3</option><option>4</option>
    <option>5</option><option>6</option><option>7</option><option>8</option><option>9</option></select></label>
</div>
<div id="savebar" hidden><span id="err">Unsaved changes</span><button id="save" class="primary">Save</button></div>
<script>
const $=s=>document.querySelector(s);
const DAYS=['Mo','Tu','We','Th','Fr','Sa','Su'];
const SETTINGS=['snoozeMin','ringTimeoutMin','lightAutoOffMin','tz','displayColor','displayBrightness'];
const TEXT_SETTINGS=['tz','displayColor'];
let cfg=null;
const pad=n=>String(n).padStart(2,'0');
async function api(path,body){
  const r=await fetch(path,body===undefined?{}:{method:'POST',headers:{'Content-Type':'application/json'},body:JSON.stringify(body)});
  const j=await r.json();
  if(!r.ok)throw new Error(j.error||r.status);
  return j;
}
function dur(s){s=Math.max(0,s);const h=Math.floor(s/3600),m=Math.floor(s%3600/60);return h?`${h}h ${m}m`:`${m}m ${pad(s%60)}s`;}
function showState(s){
  $('#clock').textContent=s.timeValid?s.time.slice(0,5):'--:--';
  $('#date').textContent=s.timeValid?s.date:'time not set';
  $('#sync').hidden=s.timeValid;
  const n=s.next,at=n?` ${n.time}${n.label?' ('+n.label+')':''}`:'';
  $('#status').textContent=
    s.state==='ringing'?'Ringing!':
    s.state==='snoozed'?`Snoozed, rings again in ${dur(s.snoozeLeft)}`:
    s.state==='sunrise'?`Sunrise running, alarm${at} in ${dur(n.in)}`:
    n?`Next alarm${at} in ${dur(n.in)}`:'No alarm set';
}
async function poll(){try{showState(await api('/api/state'))}catch(e){$('#status').textContent='offline'}}
function dirty(){$('#savebar').hidden=false;$('#err').textContent='Unsaved changes';}
function render(){
  const list=$('#alarms');list.innerHTML='';
  cfg.alarms.forEach((a,i)=>{
    const el=document.createElement('div');
    el.className='card alarm'+(a.enabled?'':' off');
    el.innerHTML=`<div class="row"><input type="time" class="t" value="${pad(a.hour)}:${pad(a.minute)}">
      <label class="switch"><input type="checkbox" class="en"${a.enabled?' checked':''}><span></span></label></div>
      <input type="text" class="label" placeholder="Label" maxlength="32">
      <div class="days">${DAYS.map((d,k)=>`<button class="day${a.days&(1<<k)?' on':''}" data-k="${k}">${d}</button>`).join('')}</div>
      <div class="row"><label>Sunrise <input type="number" class="sr" min="0" max="60" value="${a.sunriseMin}"> min before</label>
      <button class="small danger del">Delete</button></div>
      <div class="hint">${a.days?'':'No days selected: rings once, then switches off.'}</div>`;
    el.querySelector('.label').value=a.label||'';
    el.querySelector('.t').onchange=e=>{const[h,m]=e.target.value.split(':').map(Number);if(!isNaN(h)){a.hour=h;a.minute=m;dirty();}};
    el.querySelector('.en').onchange=e=>{a.enabled=e.target.checked;el.classList.toggle('off',!a.enabled);dirty();};
    el.querySelector('.label').oninput=e=>{a.label=e.target.value;dirty();};
    el.querySelector('.sr').oninput=e=>{a.sunriseMin=Math.min(60,Math.max(0,+e.target.value||0));dirty();};
    el.querySelectorAll('.day').forEach(b=>b.onclick=()=>{a.days^=1<<b.dataset.k;render();dirty();});
    el.querySelector('.del').onclick=()=>{cfg.alarms.splice(i,1);render();dirty();};
    list.appendChild(el);
  });
  $('#add').disabled=cfg.alarms.length>=10;
}
function renderSettings(){SETTINGS.forEach(k=>$('#'+k).value=cfg.settings[k]);}
SETTINGS.forEach(k=>$('#'+k).oninput=e=>{
  cfg.settings[k]=TEXT_SETTINGS.includes(k)?e.target.value:+e.target.value;dirty();
  if(k.startsWith('display'))preview({[k]:cfg.settings[k]});
});
// live preview on the LEDs, throttled so slider drags don't flood the ESP
let pending=null,busy=false;
async function preview(p){
  pending={...pending,...p};if(busy)return;
  busy=true;
  while(pending){const b=pending;pending=null;try{await api('/api/display',b)}catch(e){}}
  busy=false;
}
$('#testDigit').onchange=e=>preview({test:+e.target.value});
$('#add').onclick=()=>{cfg.alarms.push({enabled:true,hour:7,minute:0,days:31,sunriseMin:20,label:''});render();dirty();};
$('#save').onclick=async()=>{
  try{cfg=await api('/api/config',cfg);render();renderSettings();$('#savebar').hidden=true;poll();}
  catch(e){$('#err').textContent='Error: '+e.message;}
};
document.querySelectorAll('[data-act]').forEach(b=>b.onclick=async()=>{try{showState(await api('/api/action?do='+b.dataset.act,{}))}catch(e){}});
$('#sync').onclick=async()=>{try{showState(await api('/api/time',{epoch:Math.floor(Date.now()/1000)}))}catch(e){alert(e.message)}};
(async()=>{
  try{cfg=await api('/api/config');render();renderSettings();}catch(e){$('#status').textContent='could not load config';}
  poll();setInterval(poll,1000);
})();
</script></body></html>)HTML";
