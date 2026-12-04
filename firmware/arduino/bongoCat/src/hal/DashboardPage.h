#pragma once
#include <Arduino.h>

// Web dashboard served at http://192.168.4.1/ while the BongoCat AP is up.
// Self-contained (no external assets): the AP has no internet.
// API: GET /api/status (JSON), GET /api/screen (1024-byte SSD1306 buffer),
//      POST /api/game?i=N, POST /api/wifi/extend, POST /api/reboot, POST /update (firmware .bin).
const char kDashboardHtml[] PROGMEM = R"HTML(<!doctype html>
<html lang="en">
<head>
<meta charset="utf-8">
<meta name="viewport" content="width=device-width,initial-scale=1">
<title>BongoCat</title>
<style>
:root{--bg:#0f1214;--card:#181d21;--line:#2a3238;--fg:#e8ecef;--dim:#8a959e;--acc:#5aa9ff;--ok:#4cc38a;--warn:#f0b429;--bad:#ef5b5b;--px:#8fd3ff}
@media (prefers-color-scheme:light){:root{--bg:#f3f5f7;--card:#fff;--line:#dde3e8;--fg:#14191d;--dim:#5f6b75;--acc:#1f6fd1;--px:#8fd3ff}}
*{box-sizing:border-box}
body{margin:0;font:15px/1.4 system-ui,-apple-system,Segoe UI,Roboto,sans-serif;background:var(--bg);color:var(--fg)}
header{display:flex;align-items:center;gap:.6rem;padding:1rem 1.2rem;border-bottom:1px solid var(--line)}
header h1{font-size:1.15rem;margin:0;flex:1}
.pill{font-size:.8rem;padding:.2rem .6rem;border-radius:99px;border:1px solid var(--line);color:var(--dim);white-space:nowrap}
.pill.on{color:var(--ok);border-color:var(--ok)}.pill.off{color:var(--bad);border-color:var(--bad)}
main{display:grid;gap:1rem;padding:1rem;max-width:980px;margin:0 auto;grid-template-columns:repeat(auto-fit,minmax(280px,1fr))}
.card{background:var(--card);border:1px solid var(--line);border-radius:12px;padding:1rem}
.card h2{font-size:.78rem;letter-spacing:.08em;text-transform:uppercase;color:var(--dim);margin:0 0 .8rem}
.wide{grid-column:1/-1}
canvas{width:100%;max-width:512px;aspect-ratio:2/1;image-rendering:pixelated;background:#05080a;border-radius:6px;display:block;margin:0 auto}
.big{font-size:2.4rem;font-weight:700;line-height:1}
.row{display:flex;justify-content:space-between;align-items:baseline;gap:1rem;padding:.25rem 0}
.row span:first-child{color:var(--dim)}
.bar{height:12px;border-radius:6px;background:var(--line);overflow:hidden;margin:.8rem 0}
.bar i{display:block;height:100%;width:0;background:var(--ok);transition:width .4s}
.games{display:grid;gap:.5rem}
button{font:inherit;padding:.6rem .8rem;border-radius:8px;border:1px solid var(--line);background:transparent;color:var(--fg);cursor:pointer;text-align:left}
button:hover{border-color:var(--acc)}
button.active{background:var(--acc);border-color:var(--acc);color:#fff;font-weight:600}
button.primary{background:var(--acc);border-color:var(--acc);color:#fff;text-align:center}
button.danger{border-color:var(--bad);color:var(--bad);text-align:center}
button:disabled{opacity:.5;cursor:default}
.actions{display:grid;grid-template-columns:1fr 1fr;gap:.5rem}
input[type=file]{width:100%;margin:.2rem 0 .6rem;color:var(--dim)}
#msg{min-height:1.2em;color:var(--dim);font-size:.9rem;margin-top:.5rem}
</style>
</head>
<body>
<header><h1>🐱 BongoCat</h1><span id="wifi" class="pill">WiFi …</span><span id="link" class="pill">connecting</span></header>
<main>
  <section class="card wide"><h2>Screen</h2><canvas id="scr" width="128" height="64"></canvas></section>
  <section class="card"><h2>Battery</h2>
    <div class="row"><span class="big" id="pct">–</span><span id="mv">–</span></div>
    <div class="bar"><i id="bar"></i></div>
    <div class="row"><span>Power</span><span id="usb">–</span></div>
  </section>
  <section class="card"><h2>Games</h2><div class="games" id="games"></div></section>
  <section class="card"><h2>System</h2>
    <div class="row"><span>Screen</span><span id="screen">–</span></div>
    <div class="row"><span>Uptime</span><span id="up">–</span></div>
    <div class="row"><span>Free heap</span><span id="heap">–</span></div>
    <div class="row"><span>Chip temp</span><span id="temp">–</span></div>
    <div class="row"><span>Firmware</span><span id="fw">–</span></div>
  </section>
  <section class="card"><h2>Device</h2>
    <div class="actions">
      <button class="primary" id="keep">Keep WiFi on</button>
      <button class="danger" id="reboot">Reboot</button>
    </div>
    <h2 style="margin-top:1.2rem">Firmware update</h2>
    <input type="file" id="bin" accept=".bin">
    <button class="primary" id="flash" style="width:100%">Upload &amp; reboot</button>
    <div class="bar"><i id="prog"></i></div>
    <div id="msg"></div>
  </section>
</main>
<script>
const $=id=>document.getElementById(id);
const fmt=s=>{s=Math.max(0,s|0);const h=s/3600|0,m=(s/60|0)%60,x=s%60;return(h?h+':'+String(m).padStart(2,'0'):m)+':'+String(x).padStart(2,'0')};
let online=false,busy=false,gamesKey='';
function link(ok){online=ok;$('link').textContent=ok?'live':'offline';$('link').className='pill '+(ok?'on':'off')}
function say(t){$('msg').textContent=t}
async function post(url){const r=await fetch(url,{method:'POST'});if(!r.ok)throw new Error(r.status);return r}
async function status(){
  try{
    const s=await (await fetch('/api/status',{cache:'no-store'})).json();link(true);
    if(s.bat.ok){$('pct').textContent=s.bat.pct+'%';$('mv').textContent=(s.bat.mv/1000).toFixed(2)+' V';
      $('bar').style.width=s.bat.pct+'%';$('bar').style.background=s.bat.pct<15?'var(--bad)':s.bat.pct<35?'var(--warn)':'var(--ok)'}
    else{$('pct').textContent='–';$('mv').textContent='no reading';$('bar').style.width='0'}
    $('usb').textContent=s.usb?'USB connected':'On battery';
    $('wifi').textContent=s.wifi_s>0?'WiFi off in '+fmt(s.wifi_s):'WiFi always on';
    $('screen').textContent=s.screen;$('up').textContent=fmt(s.up_s);
    $('heap').textContent=(s.heap/1024).toFixed(0)+' KB';$('temp').textContent=s.temp+' °C';$('fw').textContent=s.fw;
    const key=s.games.join('|')+'#'+s.game;
    if(key!==gamesKey){gamesKey=key;const g=$('games');g.innerHTML='';
      s.games.forEach((name,i)=>{const b=document.createElement('button');b.textContent=name;
        if(i===s.game)b.className='active';
        b.onclick=async()=>{try{await post('/api/game?i='+i);gamesKey='';status()}catch(e){say('Could not switch game')}};
        g.appendChild(b)})}
  }catch(e){link(false)}
}
const ctx=$('scr').getContext('2d'),img=ctx.createImageData(128,64);
async function screen(){
  if(busy||document.hidden)return;
  try{
    const b=new Uint8Array(await (await fetch('/api/screen',{cache:'no-store'})).arrayBuffer());
    if(b.length!==1024)return;
    for(let y=0;y<64;y++)for(let x=0;x<128;x++){
      const on=b[x+(y>>3)*128]>>(y&7)&1,o=(y*128+x)*4;
      img.data[o]=on?143:5;img.data[o+1]=on?211:8;img.data[o+2]=on?255:10;img.data[o+3]=255}
    ctx.putImageData(img,0,0);
  }catch(e){}
}
$('keep').onclick=async()=>{try{await post('/api/wifi/extend');say('WiFi window restarted');status()}catch(e){say('Failed')}};
$('reboot').onclick=async()=>{if(!confirm('Reboot BongoCat?'))return;try{await post('/api/reboot')}catch(e){}
  say('Rebooting… reconnect to the BongoCat WiFi if needed.');link(false)};
$('flash').onclick=()=>{
  const f=$('bin').files[0];if(!f){say('Choose a firmware .bin first');return}
  busy=true;$('flash').disabled=true;say('Uploading '+f.name+'…');
  const fd=new FormData();fd.append('firmware',f,f.name);
  const x=new XMLHttpRequest();x.open('POST','/update');
  x.upload.onprogress=e=>{if(e.lengthComputable)$('prog').style.width=(100*e.loaded/e.total)+'%'};
  x.onload=()=>{busy=false;$('flash').disabled=false;
    say(x.status===200?'Done, rebooting. Reconnect to the BongoCat WiFi.':'Update failed: '+x.responseText)};
  x.onerror=()=>{busy=false;$('flash').disabled=false;say('Upload failed (connection lost)')};
  x.send(fd)};
status();screen();setInterval(status,2000);setInterval(screen,400);
</script>
</body>
</html>
)HTML";
