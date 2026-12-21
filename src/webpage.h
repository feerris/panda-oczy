#pragma once
#include <Arduino.h>

static const char INDEX_HTML[] PROGMEM = R"HTML(<!DOCTYPE html>
<html lang="pl"><head>
<meta charset="utf-8"><meta name="viewport" content="width=device-width,initial-scale=1">
<title>Panda – oczy</title>
<meta name="apple-mobile-web-app-capable" content="yes"><meta name="apple-mobile-web-app-title" content="Panda">
<style>
:root{--bg:#f4f1ec;--card:#fff;--tx:#1d1d1f;--mut:#6b6b70;--ac:#2f7d5b;--bd:#e3ded6}
@media(prefers-color-scheme:dark){:root{--bg:#16171a;--card:#212226;--tx:#ececf0;--mut:#9a9aa3;--ac:#5cc394;--bd:#33343a}}
*{box-sizing:border-box}body{margin:0;font:16px/1.5 -apple-system,system-ui,sans-serif;background:var(--bg);color:var(--tx)}
main{max-width:640px;margin:0 auto;padding:16px}
h1{font-size:22px;font-weight:600;margin:4px 0 2px}.sub{color:var(--mut);font-size:13px;margin-bottom:14px}
section{background:var(--card);border:1px solid var(--bd);border-radius:14px;padding:16px;margin-bottom:14px}
h2{font-size:16px;font-weight:600;margin:0 0 12px}
.grid{display:grid;grid-template-columns:repeat(3,1fr);gap:8px}
button{font:inherit;border:1px solid var(--bd);background:var(--bg);color:var(--tx);border-radius:10px;padding:10px 8px;cursor:pointer}
button.on{background:var(--ac);border-color:var(--ac);color:#fff}
button.pri{background:var(--ac);border-color:var(--ac);color:#fff;font-weight:600}
button.warn{color:#c0392b}
.row{display:flex;align-items:center;justify-content:space-between;gap:12px;padding:7px 0;border-top:1px solid var(--bd)}
.row:first-of-type{border-top:0}
.row label{flex:1}.row output{min-width:38px;text-align:right;color:var(--mut);font-size:14px}
input[type=range]{flex:1.4}input[type=color]{width:52px;height:34px;border:0;background:none;padding:0}
input[type=text],input[type=password],input[type=number],select{font:inherit;padding:8px;border-radius:8px;border:1px solid var(--bd);background:var(--bg);color:var(--tx);width:100%}
.f{margin-bottom:10px}.f span{display:block;font-size:13px;color:var(--mut);margin-bottom:3px}
.bar{display:flex;gap:8px;flex-wrap:wrap;margin-top:12px}.bar button{flex:1}
.tmp{display:flex;align-items:center;gap:8px;margin-top:10px;font-size:14px;color:var(--mut)}
.tmp input{width:70px}
.st{font-size:13px;color:var(--mut)}.dot{display:inline-block;width:8px;height:8px;border-radius:50%;margin-right:5px;background:#c0392b}.dot.ok{background:#2ecc71}
#toast{position:fixed;left:50%;bottom:18px;transform:translateX(-50%);background:var(--tx);color:var(--bg);padding:8px 14px;border-radius:10px;font-size:14px;opacity:0;transition:.25s}
#toast.v{opacity:1}
</style></head><body><main>
<h1>Panda</h1><div class="sub" id="status">Ładowanie…</div>
<section id="updBanner" style="display:none;border-color:var(--ac)"><b id="updTxt"></b>
<div class="bar"><button class="pri" onclick="installUpd()">Aktualizuj teraz</button></div></section>

<section><h2>Mina</h2>
<div class="grid" id="moods"></div>
<div class="tmp"><input type="checkbox" id="tmpOn"><label for="tmpOn">Tylko na chwilę:</label>
<input type="number" id="tmpS" value="5" min="1" max="600"> s</div>
<div class="bar"><button onclick="post('/api/blink')">Mrugnij</button><button onclick="post('/api/wink')">Puść oczko</button></div>
<div class="bar"><button onclick="post('/api/look?k=lewo')">← Spójrz</button><button onclick="post('/api/look?k=gora')">↑</button><button onclick="post('/api/look?k=dol')">↓</button><button onclick="post('/api/look?k=prawo')">Spójrz →</button></div>
</section>

<section><h2>Ikony zdarzeń</h2>
<div class="grid" id="icons"></div>
<div class="st" style="margin-top:8px">Ikona pokazuje się na 8 s zamiast oczu. Z HA: temat <code>panda/ikona</code>.</div>
</section>

<section><h2>Wygląd</h2>
<div class="row"><label>Styl oczu</label><select data-k="style" id="styleSel" style="width:150px"></select></div>
<div class="row"><label>Tęczówka</label><input type="color" data-k="iris"></div>
<div class="row"><label>Źrenica</label><input type="color" data-k="pupil"></div>
<div class="row"><label>Tło ekranu</label><input type="color" data-k="bg"></div>
<div class="row"><label>Serduszka i rumieńce</label><input type="color" data-k="heart"></div>
<div class="row"><label>Gwiazdki</label><input type="color" data-k="star"></div>
<div class="row"><label>Rozmiar tęczówki</label><input type="range" min="60" max="115" data-k="irisSize"><output></output></div>
<div class="row"><label>Rozmiar źrenicy</label><input type="range" min="20" max="90" data-k="pupilSize"><output></output></div>
<div class="row"><label>Mruganie co (s)</label><input type="range" min="1" max="30" data-k="blinkEvery"><output></output></div>
<div class="row"><label>Rozglądanie się</label><input type="range" min="0" max="100" data-k="lookAmount"><output></output></div>
<div class="row"><label>Charakter (wybryki)</label><input type="range" min="0" max="100" data-k="quirks"><output></output></div>
<div class="row"><label>Rumieńce przy szczęściu</label><input type="checkbox" data-k="blush"></div>
<div class="row"><label>Obrót lewego oka</label><select data-k="rotLeft" style="width:110px"><option value="0">0°</option><option value="1">90°</option><option value="2">180°</option><option value="3">270°</option></select></div>
<div class="row"><label>Obrót prawego oka</label><select data-k="rotRight" style="width:110px"><option value="0">0°</option><option value="1">90°</option><option value="2">180°</option><option value="3">270°</option></select></div>
<div class="row"><label>Mina po włączeniu</label><select data-k="defaultMood" id="defMood" style="width:150px"></select></div>
<div class="bar"><button class="pri" onclick="save()">Zapisz wygląd</button><button onclick="load()">Cofnij zmiany</button></div>
<div class="st" style="margin-top:8px">Zmiany widać od razu. „Zapisz” zostawia je po restarcie.</div>
</section>

<section><h2>Sieć i Home Assistant</h2>
<div class="f"><span>MQTT host (IP Home Assistanta)</span><input type="text" id="mqttHost"></div>
<div class="f"><span>MQTT port</span><input type="number" id="mqttPort"></div>
<div class="f"><span>MQTT użytkownik</span><input type="text" id="mqttUser"></div>
<div class="f"><span>MQTT hasło</span><input type="password" id="mqttPass" placeholder="bez zmian"></div>
<div class="f"><span>Temat bazowy MQTT</span><input type="text" id="baseTopic"></div>
<div class="f"><span>Nazwa w sieci (adres: nazwa.local)</span><input type="text" id="hostname"></div>
<div class="f"><span>Nowe hasło do panelu (login: admin)</span><input type="password" id="panelPass" placeholder="bez zmian"></div>
<div class="bar"><button class="pri" onclick="saveNet()">Zapisz sieć</button></div>
</section>

<section><h2>Urządzenie</h2>
<div class="bar"><button onclick="location.href='/update'">Aktualizuj firmware</button><button onclick="if(confirm('Zrestartować pandę?'))post('/api/restart')">Restart</button></div>
<div class="bar"><button class="warn" onclick="if(confirm('Skasować Wi-Fi? Panda otworzy sieć Panda-Setup.'))post('/api/wifi-reset')">Zmień Wi-Fi</button>
<button class="warn" onclick="if(confirm('Przywrócić ustawienia fabryczne?'))post('/api/factory-reset')">Ustawienia fabryczne</button></div>
<div class="st" id="fw" style="margin-top:8px"></div>
<div class="bar"><button onclick="checkUpd()">Sprawdź aktualizacje</button></div>
<div class="st" id="updState" style="margin-top:6px"></div>
</section>
</main><div id="toast"></div>
<script>
let S=null,timer=null;
const $=s=>document.querySelector(s),$$=s=>document.querySelectorAll(s);
function toast(t){const e=$('#toast');e.textContent=t;e.classList.add('v');setTimeout(()=>e.classList.remove('v'),1600)}
async function post(u,body){try{const r=await fetch(u,{method:'POST',headers:{'Content-Type':'application/json'},body:body?JSON.stringify(body):''});if(!r.ok)throw 0;return await r.json().catch(()=>({}))}catch(e){toast('Błąd połączenia')}}
function status(){const n=S.net;$('#status').innerHTML=`<span class="dot ${n.mqttConnected?'ok':''}"></span>MQTT ${n.mqttConnected?'połączone':(n.mqttHost?'brak połączenia':'nieskonfigurowane')} · ${n.ip} · Wi-Fi ${n.rssi} dBm`;$('#fw').textContent=`Firmware ${S.fw} · działa ${Math.floor(n.uptime/60)} min`}
function renderMoods(){const g=$('#moods');g.innerHTML='';const d=$('#defMood');d.innerHTML='';
S.miny.forEach(m=>{const b=document.createElement('button');b.textContent=m.nazwa;b.className=m.id===S.mina?'on':'';
b.onclick=async()=>{const t=$('#tmpOn').checked;const s=t?$('#tmpS').value:0;await post(`/api/mood?m=${m.id}&s=${s}`);if(!t){S.mina=m.id;renderMoods()}else toast(m.nazwa+' na '+s+' s')};g.appendChild(b);
const o=document.createElement('option');o.value=m.id;o.textContent=m.nazwa;d.appendChild(o)});d.value=S.cfg.defaultMood}
function fill(){const c=S.cfg;$$('[data-k]').forEach(el=>{const k=el.dataset.k;if(el.type==='checkbox')el.checked=!!c[k];else el.value=c[k];const o=el.nextElementSibling;if(o&&o.tagName==='OUTPUT')o.textContent=el.value});
const n=S.net;['mqttHost','mqttPort','mqttUser','baseTopic','hostname'].forEach(k=>$('#'+k).value=n[k]);
$('#mqttPass').placeholder=n.mqttPassSet?'bez zmian (ustawione)':'brak';$('#panelPass').placeholder=n.panelPassSet?'bez zmian (ustawione)':'brak hasła – ustaw!'}
function val(el){if(el.type==='checkbox')return el.checked;if(el.type==='range'||el.dataset.k.startsWith('rot'))return parseInt(el.value);return el.value}
function live(el){const o=el.nextElementSibling;if(o&&o.tagName==='OUTPUT')o.textContent=el.value;clearTimeout(timer);const b={};b[el.dataset.k]=val(el);
if(el.dataset.k==='style'){post('/api/config',b).then(()=>setTimeout(load,250));return}
timer=setTimeout(()=>post('/api/config',b),120)}
function renderIcons(){const g=$('#icons');if(g.children.length)return;S.ikony.forEach(x=>{const b=document.createElement('button');b.textContent=x.nazwa;b.onclick=()=>post(`/api/icon?i=${x.id}&s=8`);g.appendChild(b)})}
function upd(){const u=S.update||{};const b=$('#updBanner');
if(u.available&&u.status!=='pobieranie'){b.style.display='';$('#updTxt').textContent=`Dostępna nowa wersja ${u.latest} (masz ${S.fw})`}else b.style.display='none';
let st=u.status==='pobieranie'?'Pobieranie i instalacja… panda sama się zrestartuje.':u.status&&u.status.startsWith('blad')?'Błąd: '+u.status:u.status==='sprawdzanie'?'Sprawdzanie…':u.latest?(u.available?'Dostępna wersja '+u.latest:'Masz najnowszą wersję'):'';$('#updState').textContent=st}
async function checkUpd(){await post('/api/update-check');toast('Sprawdzam…');setTimeout(load,4000)}
async function installUpd(){if(!confirm('Pobrać i zainstalować nową wersję? Panda zrestartuje się sama.'))return;await post('/api/update-install');toast('Aktualizacja w toku…');$('#updBanner').style.display='none'}
function renderStyles(){const s=$('#styleSel');if(s.options.length)return;S.style.forEach(x=>{const o=document.createElement('option');o.value=x.id;o.textContent=x.nazwa;s.appendChild(o)})}
async function save(){const b={save:true};$$('[data-k]').forEach(el=>b[el.dataset.k]=val(el));await post('/api/config',b);toast('Zapisano')}
async function saveNet(){const b={save:true,mqttHost:$('#mqttHost').value,mqttPort:parseInt($('#mqttPort').value)||1883,mqttUser:$('#mqttUser').value,baseTopic:$('#baseTopic').value,hostname:$('#hostname').value};
if($('#mqttPass').value)b.mqttPass=$('#mqttPass').value;if($('#panelPass').value)b.panelPass=$('#panelPass').value;
const r=await post('/api/config',b);toast(r&&r.restart?'Zapisano – restart…':'Zapisano');setTimeout(load,1500)}
async function load(){try{const r=await fetch('/api/state');S=await r.json();renderStyles();renderIcons();fill();renderMoods();status();upd()}catch(e){$('#status').textContent='Brak połączenia z pandą'}}
$$('[data-k]').forEach(el=>el.addEventListener('input',()=>live(el)));
load();setInterval(async()=>{try{const r=await fetch('/api/state');const n=await r.json();S.net=n.net;S.widoczna=n.widoczna;S.update=n.update;S.fw=n.fw;upd();if(n.mina!==S.mina){S.mina=n.mina;renderMoods()}status()}catch(e){}},5000);
</script></body></html>)HTML";

static const char UPDATE_HTML[] PROGMEM = R"HTML(<!DOCTYPE html>
<html lang="pl"><head><meta charset="utf-8"><meta name="viewport" content="width=device-width,initial-scale=1">
<title>Panda – aktualizacja</title>
<style>body{font:16px/1.5 -apple-system,system-ui,sans-serif;max-width:520px;margin:40px auto;padding:0 16px}
progress{width:100%;height:18px}button{font:inherit;padding:10px 16px;border-radius:10px}</style></head><body>
<h2>Aktualizacja firmware</h2>
<p>Wybierz plik <b>firmware.bin</b> (PlatformIO: .pio/build/panda/firmware.bin).</p>
<input type="file" id="f" accept=".bin"><br><br>
<button onclick="go()">Wgraj</button> <a href="/">Wróć</a><br><br>
<progress id="p" value="0" max="100"></progress><p id="m"></p>
<script>
function go(){const f=document.getElementById('f').files[0];if(!f)return;const x=new XMLHttpRequest();const fd=new FormData();fd.append('firmware',f,f.name);
x.upload.onprogress=e=>{if(e.lengthComputable)document.getElementById('p').value=e.loaded/e.total*100};
x.onload=()=>{document.getElementById('m').textContent=x.responseText;if(x.status==200)setTimeout(()=>location.href='/',8000)};
x.onerror=()=>document.getElementById('m').textContent='Błąd wysyłania';x.open('POST','/update');x.send(fd)}
</script></body></html>)HTML";
