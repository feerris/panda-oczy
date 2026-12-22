#pragma once
#include <Arduino.h>

static const char INDEX_HTML[] PROGMEM = R"HTML(<!DOCTYPE html>
<html lang="pl"><head>
<meta charset="utf-8"><meta name="viewport" content="width=device-width,initial-scale=1,viewport-fit=cover">
<meta name="apple-mobile-web-app-capable" content="yes"><meta name="apple-mobile-web-app-title" content="Panda">
<meta name="theme-color" content="#F3F5F2" media="(prefers-color-scheme: light)">
<meta name="theme-color" content="#151816" media="(prefers-color-scheme: dark)">
<title>Panda</title>
<style>
:root{--bg:#F3F5F2;--card:#FFFFFF;--ink:#1C201D;--mut:#69716B;--line:#E1E5E0;--acc:#3F7D3A;--acc2:#E6F0E3;--snow:#FBFBF8;--patch:#1A1A1A;--warn:#B3412F;
--f:ui-rounded,"SF Pro Rounded",-apple-system,system-ui,"Segoe UI",sans-serif}
@media(prefers-color-scheme:dark){:root{--bg:#151816;--card:#1F2320;--ink:#ECEFEB;--mut:#9AA39C;--line:#2E3430;--acc:#7FBF6F;--acc2:#24331F;--warn:#E07A66}}
*{box-sizing:border-box;-webkit-tap-highlight-color:transparent}
html,body{margin:0;background:var(--bg);color:var(--ink);font:16px/1.45 var(--f)}
main{max-width:560px;margin:0 auto;padding:16px 16px calc(96px + env(safe-area-inset-bottom))}
button,input,select{font:inherit;color:inherit}
button{cursor:pointer}
:focus-visible{outline:2px solid var(--acc);outline-offset:2px}
.face{background:var(--snow);border-radius:28px;padding:26px 16px 22px;text-align:center;color:#1C201D}
.eyes{display:flex;justify-content:center;gap:34px}
.patch{width:116px;height:132px;background:var(--patch);border-radius:50% 50% 46% 54%/58% 58% 42% 42%;display:grid;place-items:center}
.patch.l{transform:rotate(16deg)}.patch.r{transform:rotate(-16deg)}
.patch svg{width:84px;height:84px;border-radius:50%;display:block}
.patch.l svg{transform:rotate(-16deg)}.patch.r svg{transform:rotate(16deg)}
.face h1{font-size:28px;font-weight:700;margin:18px 0 2px;letter-spacing:-.01em}
.now{color:#5C645E;font-size:15px}
.conn{display:flex;justify-content:center;gap:14px;margin-top:10px;font-size:13px;color:#5C645E}
.conn i{display:inline-block;width:8px;height:8px;border-radius:50%;background:#C9CEC8;margin-right:6px;vertical-align:1px}
.conn i.ok{background:#3F9D4A}.conn i.bad{background:#D0573F}
.upd{margin-top:14px;background:var(--acc2);border-radius:18px;padding:14px 16px;display:flex;align-items:center;justify-content:space-between;gap:12px}
.upd[hidden]{display:none}
.upd p{margin:0;font-size:15px}
h2{font-size:20px;font-weight:700;margin:26px 4px 10px}
.sub{color:var(--mut);font-size:14px;margin:-6px 4px 12px}
.moods{display:grid;grid-template-columns:repeat(3,1fr);gap:8px}
.mood{background:var(--card);border:1.5px solid transparent;border-radius:16px;padding:10px 6px 8px;text-align:center}
.mood svg{width:44px;height:44px;display:block;margin:0 auto 4px;border-radius:50%}
.mood span{font-size:14px}
.mood.on{border-color:var(--acc);background:var(--acc2)}
.seg{display:flex;background:var(--card);border-radius:12px;padding:3px;margin:12px 0 0}
.seg button{flex:1;border:0;background:none;border-radius:9px;padding:8px 4px;font-size:14px;color:var(--mut)}
.seg button.on{background:var(--acc);color:#fff;font-weight:600}
.acts{display:grid;grid-template-columns:1fr 1fr;gap:8px;margin-top:8px}
.btn{border:0;border-radius:14px;padding:12px 14px;background:var(--card);font-size:15px;font-weight:600}
.btn.pri{background:var(--acc);color:#fff}
.btn.danger{color:var(--warn);background:var(--card)}
.pad{display:grid;grid-template-columns:repeat(3,52px);grid-template-rows:repeat(3,40px);gap:6px;justify-content:center;margin-top:10px}
.pad button{border:0;border-radius:12px;background:var(--card);font-size:18px}
.chips{display:flex;flex-wrap:wrap;gap:8px}
.chip{border:0;border-radius:999px;padding:8px 14px;background:var(--card);font-size:14px}
.group{background:var(--card);border-radius:18px;overflow:hidden}
.row{display:flex;align-items:center;gap:12px;padding:12px 16px;min-height:52px}
.row+.row{border-top:1px solid var(--line)}
.row label,.row .k{flex:1}
.row .v{color:var(--mut);font-size:15px;min-width:34px;text-align:right}
.row input[type=range]{flex:1.3;accent-color:var(--acc)}
.row input[type=color]{width:34px;height:34px;border:1px solid var(--line);border-radius:50%;padding:0;background:none;overflow:hidden}
.row input[type=color]::-webkit-color-swatch-wrapper{padding:0}.row input[type=color]::-webkit-color-swatch{border:0;border-radius:50%}
.row select{border:0;background:none;color:var(--mut);text-align:right;padding:4px 0}
.row input[type=text],.row input[type=password],.row input[type=number]{flex:1.3;border:0;background:none;text-align:right;color:var(--mut);padding:4px 0;min-width:0}
.sw{appearance:none;width:46px;height:28px;border-radius:999px;background:var(--line);position:relative;transition:background .15s}
.sw::after{content:"";position:absolute;top:3px;left:3px;width:22px;height:22px;border-radius:50%;background:#fff;transition:transform .15s}
.sw:checked{background:var(--acc)}.sw:checked::after{transform:translateX(18px)}
.styles{display:grid;grid-template-columns:repeat(4,1fr);gap:8px}
.st{background:var(--card);border:1.5px solid transparent;border-radius:16px;padding:10px 4px 8px;text-align:center;font-size:14px}
.st svg{width:52px;height:52px;display:block;margin:0 auto 6px;border-radius:50%}
.st.on{border-color:var(--acc);background:var(--acc2)}
.savebar{position:fixed;left:0;right:0;bottom:calc(64px + env(safe-area-inset-bottom));display:none;justify-content:center;padding:0 16px}
.savebar.show{display:flex}
.savebar div{max-width:528px;width:100%;background:var(--ink);color:var(--bg);border-radius:16px;padding:10px 10px 10px 16px;display:flex;align-items:center;gap:8px}
.savebar span{flex:1;font-size:15px}
.savebar button{border:0;border-radius:11px;padding:8px 12px;font-weight:600;font-size:14px;background:transparent;color:var(--bg)}
.savebar button.pri{background:var(--acc);color:#fff}
nav{position:fixed;left:0;right:0;bottom:0;background:var(--card);border-top:1px solid var(--line);display:flex;justify-content:center;padding-bottom:env(safe-area-inset-bottom)}
nav div{display:flex;max-width:560px;width:100%}
nav button{flex:1;border:0;background:none;padding:10px 0 12px;font-size:13px;color:var(--mut)}
nav button b{display:block;width:26px;height:4px;border-radius:2px;margin:0 auto 7px;background:transparent}
nav button.on{color:var(--ink);font-weight:600}nav button.on b{background:var(--acc)}
.tab{display:none}.tab.on{display:block}
.note{color:var(--mut);font-size:13px;margin:8px 4px 0}
#toast{position:fixed;left:50%;top:16px;transform:translate(-50%,-80px);background:var(--ink);color:var(--bg);padding:9px 16px;border-radius:999px;font-size:14px;transition:transform .2s;z-index:5}
#toast.v{transform:translate(-50%,0)}
@media(prefers-reduced-motion:reduce){*{transition:none!important}}
</style></head><body>
<main>
<section class="face" aria-label="Podgląd oczu">
<div class="eyes"><div class="patch l" id="eyeL"></div><div class="patch r" id="eyeR"></div></div>
<h1>Panda</h1>
<div class="now" id="now">Łączenie…</div>
<div class="conn"><span><i id="dW"></i><span id="tW">Wi-Fi</span></span><span><i id="dM"></i><span id="tM">Home Assistant</span></span></div>
</section>
<div class="upd" id="upd" hidden><p id="updTxt"></p><button class="btn pri" onclick="installUpd()">Aktualizuj</button></div>

<div class="tab on" id="t-miny">
<h2>Mina</h2>
<div class="moods" id="moods"></div>
<div class="seg" id="dur" role="group" aria-label="Jak długo">
<button data-s="0" class="on">Na stałe</button><button data-s="5">5 s</button><button data-s="30">30 s</button><button data-s="300">5 min</button></div>
<h2>Gesty</h2>
<div class="acts"><button class="btn" onclick="post('/api/blink')">Mrugnij</button><button class="btn" onclick="post('/api/wink')">Puść oczko</button></div>
<div class="pad" aria-label="Kierunek spojrzenia">
<span></span><button aria-label="Spójrz w górę" onclick="look('gora')">↑</button><span></span>
<button aria-label="Spójrz w lewo" onclick="look('lewo')">←</button><button aria-label="Patrz przed siebie" onclick="look('srodek')">•</button><button aria-label="Spójrz w prawo" onclick="look('prawo')">→</button>
<span></span><button aria-label="Spójrz w dół" onclick="look('dol')">↓</button><span></span></div>
<h2>Ikony</h2>
<p class="sub">Pokazują się na 8 sekund zamiast oczu.</p>
<div class="chips" id="icons"></div>
</div>

<div class="tab" id="t-wyglad">
<h2>Styl oczu</h2>
<div class="styles" id="styles"></div>
<h2>Kolory</h2>
<div class="group">
<div class="row"><label for="c-iris">Tęczówka</label><input type="color" id="c-iris" data-k="iris"></div>
<div class="row"><label for="c-pupil">Źrenica</label><input type="color" id="c-pupil" data-k="pupil"></div>
<div class="row"><label for="c-bg">Tło ekranu</label><input type="color" id="c-bg" data-k="bg"></div>
<div class="row"><label for="c-heart">Serduszka i rumieńce</label><input type="color" id="c-heart" data-k="heart"></div>
<div class="row"><label for="c-star">Gwiazdki</label><input type="color" id="c-star" data-k="star"></div>
</div>
<h2>Oczy</h2>
<div class="group">
<div class="row"><label for="r-is">Tęczówka</label><input type="range" id="r-is" min="60" max="115" data-k="irisSize"><span class="v"></span></div>
<div class="row"><label for="r-ps">Źrenica</label><input type="range" id="r-ps" min="20" max="90" data-k="pupilSize"><span class="v"></span></div>
<div class="row"><label for="r-bl">Mruganie co</label><input type="range" id="r-bl" min="1" max="30" data-k="blinkEvery" data-u=" s"><span class="v"></span></div>
<div class="row"><label for="r-lk">Rozglądanie się</label><input type="range" id="r-lk" min="0" max="100" data-k="lookAmount" data-u="%"><span class="v"></span></div>
<div class="row"><label for="r-q">Charakter</label><input type="range" id="r-q" min="0" max="100" data-k="quirks" data-u="%"><span class="v"></span></div>
<div class="row"><label for="s-bl">Rumieńce przy uśmiechu</label><input type="checkbox" class="sw" id="s-bl" data-k="blush"></div>
<div class="row"><label for="s-xm">Tryb świąteczny</label><input type="checkbox" class="sw" id="s-xm" data-k="xmas"></div>
</div>
<p class="note">Charakter to wybryki: oczko, zerkanie, zez, ziewanie. Przy 0% ich nie ma.</p>
<h2>Ekrany</h2>
<div class="group">
<div class="row"><label for="o-l">Obrót lewego oka</label><select id="o-l" data-k="rotLeft"><option value="0">0°</option><option value="1">90°</option><option value="2">180°</option><option value="3">270°</option></select></div>
<div class="row"><label for="o-r">Obrót prawego oka</label><select id="o-r" data-k="rotRight"><option value="0">0°</option><option value="1">90°</option><option value="2">180°</option><option value="3">270°</option></select></div>
<div class="row"><label for="o-m">Mina po włączeniu</label><select id="o-m" data-k="defaultMood"></select></div>
</div>
</div>

<div class="tab" id="t-ust">
<h2>Home Assistant</h2>
<div class="group">
<div class="row"><label for="n-h">Adres brokera MQTT</label><input type="text" id="n-h" placeholder="np. 192.168.1.10" autocomplete="off"></div>
<div class="row"><label for="n-p">Port</label><input type="number" id="n-p" placeholder="1883"></div>
<div class="row"><label for="n-u">Użytkownik</label><input type="text" id="n-u" autocomplete="off"></div>
<div class="row"><label for="n-pw">Hasło</label><input type="password" id="n-pw" autocomplete="new-password"></div>
<div class="row"><label for="n-t">Temat</label><input type="text" id="n-t"></div>
</div>
<h2>Panda w sieci</h2>
<div class="group">
<div class="row"><label for="n-n">Nazwa</label><input type="text" id="n-n"></div>
<div class="row"><label for="n-pp">Nowe hasło panelu</label><input type="password" id="n-pp" autocomplete="new-password"></div>
</div>
<p class="note" id="netNote"></p>
<div class="acts" style="grid-template-columns:1fr"><button class="btn pri" onclick="saveNet()">Zapisz ustawienia sieci</button></div>
<h2>Urządzenie</h2>
<div class="group">
<div class="row"><span class="k">Wersja</span><span class="v" id="i-fw"></span></div>
<div class="row"><span class="k">Adres</span><span class="v" id="i-ip"></span></div>
<div class="row"><span class="k">Sygnał Wi-Fi</span><span class="v" id="i-rssi"></span></div>
<div class="row"><span class="k">Działa od</span><span class="v" id="i-up"></span></div>
</div>
<p class="note" id="updState"></p>
<div class="acts"><button class="btn" onclick="checkUpd()">Sprawdź aktualizacje</button><button class="btn" onclick="location.href='/update'">Wgraj plik</button>
<button class="btn" onclick="ask('Zrestartować pandę?')&&post('/api/restart')">Uruchom ponownie</button><button class="btn danger" onclick="ask('Skasować Wi-Fi? Panda otworzy sieć Panda-Setup.')&&post('/api/wifi-reset')">Zmień Wi-Fi</button></div>
<div class="acts" style="grid-template-columns:1fr"><button class="btn danger" onclick="ask('Przywrócić ustawienia fabryczne? Stracisz kolory, Wi-Fi i MQTT.')&&post('/api/factory-reset')">Przywróć ustawienia fabryczne</button></div>
</div>
</main>
<div class="savebar" id="savebar"><div><span>Niezapisane zmiany</span><button onclick="load()">Cofnij</button><button class="pri" onclick="save()">Zapisz</button></div></div>
<nav><div>
<button class="on" data-t="miny"><b></b>Miny</button><button data-t="wyglad"><b></b>Wygląd</button><button data-t="ust"><b></b>Ustawienia</button>
</div></nav>
<div id="toast" role="status"></div>
<script>
let S=null,dur=0,dirty=false,tmr=null;
const $=s=>document.querySelector(s),$$=s=>document.querySelectorAll(s);
const ask=t=>confirm(t);
function toast(t){const e=$('#toast');e.textContent=t;e.classList.add('v');clearTimeout(e._t);e._t=setTimeout(()=>e.classList.remove('v'),1800)}
async function post(u,b){try{const r=await fetch(u,{method:'POST',headers:{'Content-Type':'application/json'},body:b?JSON.stringify(b):''});if(!r.ok)throw 0;return await r.json().catch(()=>({}))}catch(e){toast('Panda nie odpowiada')}}
function hx(h){h=h.replace('#','');return[parseInt(h.substr(0,2),16),parseInt(h.substr(2,2),16),parseInt(h.substr(4,2),16)]}
function mix(a,b,t){const A=hx(a),B=hx(b);return'#'+A.map((v,i)=>Math.round(v*(1-t)+B[i]*t).toString(16).padStart(2,'0')).join('')}
function eye(style,mood,c,right){
let s=`<svg viewBox="0 0 100 100" aria-hidden="true"><rect width="100" height="100" fill="${c.bg}"/>`;
const ir=c.iris;
if(mood==='szczesliwa'){s+=`<path d="M22 64 Q50 20 78 64" stroke="${ir}" stroke-width="13" fill="none" stroke-linecap="round"/>`;if(c.blush)s+=`<ellipse cx="50" cy="86" rx="16" ry="5" fill="${mix(c.heart,c.bg,.35)}"/>`}
else if(mood==='spi'){s+=`<path d="M22 46 Q50 82 78 46" stroke="${ir}" stroke-width="13" fill="none" stroke-linecap="round"/>`}
else if(mood==='serduszka'){s+=`<path d="M50 80 C18 58 20 28 37 28 C45 28 50 34 50 39 C50 34 55 28 63 28 C80 28 82 58 50 80Z" fill="${c.heart}"/>`}
else if(mood==='gwiazdki'){let p=[];for(let i=0;i<10;i++){const r=i%2?17:40,a=-Math.PI/2+i*Math.PI/5;p.push((50+Math.cos(a)*r).toFixed(1)+','+(52+Math.sin(a)*r).toFixed(1))}s+=`<polygon points="${p.join(' ')}" fill="${c.star}"/>`}
else{
let col=mood==='zla'?'#E3241B':ir;
let R=c.irisSize/120*44,P=c.pupilSize/120*44*({zdziwiona:.42,smutna:1.1,zla:.85}[mood]||1);if(P>R-3)P=R-3;
const dk=mix(col,'#000000',.45),pu=c.pupil;
if(style==='kot'){s+=`<circle cx="50" cy="50" r="${R}" fill="${dk}"/><circle cx="50" cy="50" r="${R-3}" fill="${col}"/><circle cx="50" cy="50" r="${R*.55}" fill="${mix(col,'#FFE070',.45)}"/><ellipse cx="50" cy="50" rx="${Math.max(1.5,P*.36)}" ry="${R*.86}" fill="${pu}"/><circle cx="${50-R*.4}" cy="${50-R*.42}" r="${R*.13}" fill="#fff"/>`}
else if(style==='robot'){s+=`<circle cx="50" cy="50" r="${R-1.5}" fill="none" stroke="${col}" stroke-width="3"/><circle cx="50" cy="50" r="${R*.68}" fill="none" stroke="${mix(col,c.bg,.4)}" stroke-width="${R*.2}" stroke-dasharray="7 5"/><circle cx="50" cy="50" r="${P*.75}" fill="${mix(col,c.bg,.4)}"/><circle cx="50" cy="50" r="${P*.54}" fill="${col}"/><circle cx="50" cy="50" r="${P*.22}" fill="#fff"/>`}
else if(style==='smok'){s+=`<circle cx="50" cy="50" r="${R}" fill="${mix(col,'#400000',.6)}"/><circle cx="50" cy="50" r="${R-4}" fill="${col}"/><circle cx="50" cy="50" r="${R*.5}" fill="${mix(col,'#FFE600',.65)}"/><ellipse cx="50" cy="50" rx="${Math.max(1.2,P*.26)}" ry="${R*.9}" fill="${pu}"/><circle cx="${50-R*.38}" cy="${50-R*.45}" r="${R*.08}" fill="#fff"/>`}
else{s+=`<circle cx="50" cy="50" r="${R}" fill="${dk}"/><circle cx="50" cy="50" r="${R-3}" fill="${col}"/><circle cx="50" cy="${50+R*.18}" r="${R*.62}" fill="${mix(col,'#FFFFFF',.18)}"/><circle cx="50" cy="50" r="${P+2}" fill="${dk}"/><circle cx="50" cy="50" r="${P}" fill="${pu}"/><circle cx="${50-R*.36}" cy="${50-R*.38}" r="${R*.22}" fill="#fff"/><circle cx="${50+R*.3}" cy="${50+R*.28}" r="${R*.09}" fill="#fff"/>`}
const bg=c.bg;
if(mood==='senna')s+=`<rect width="100" height="${50-R*.25}" fill="${bg}"/>`;
if(mood==='zla')s+=right?`<polygon points="0,0 100,0 100,${50-R*.75} 0,${50-R*.05}" fill="${bg}"/>`:`<polygon points="0,0 100,0 100,${50-R*.05} 0,${50-R*.75}" fill="${bg}"/>`;
if(mood==='smutna')s+=right?`<polygon points="0,0 100,0 100,${50-R*.2} 0,${50-R*.8}" fill="${bg}"/>`:`<polygon points="0,0 100,0 100,${50-R*.8} 0,${50-R*.2}" fill="${bg}"/>`;
}
return s+'</svg>'}
function colors(){const c={...S.cfg};return c}
function nameOf(list,id){const x=(list||[]).find(m=>m.id===id);return x?x.nazwa:id}
function renderFace(){const c=colors(),m=S.widoczna||S.mina;$('#eyeL').innerHTML=eye(c.style,m,c,false);$('#eyeR').innerHTML=eye(c.style,m,c,true);
$('#now').textContent=`${nameOf(S.miny,m)}, styl ${nameOf(S.style,c.style)}`}
function renderConn(){const n=S.net;const w=n.rssi>-60?'mocne':n.rssi>-72?'dobre':'słabe';
$('#dW').className=n.rssi>-75?'ok':'bad';$('#tW').textContent='Wi-Fi '+w;
$('#dM').className=n.mqttConnected?'ok':(n.mqttHost?'bad':'');$('#tM').textContent=n.mqttConnected?'Home Assistant':(n.mqttHost?'Brak połączenia z HA':'HA nieskonfigurowany');
$('#i-fw').textContent=S.fw;$('#i-ip').textContent=n.ip;$('#i-rssi').textContent=n.rssi+' dBm';
const u=n.uptime,d=Math.floor(u/86400),h=Math.floor(u%86400/3600),mi=Math.floor(u%3600/60);$('#i-up').textContent=(d?d+' d ':'')+(h?h+' h ':'')+mi+' min';
const up=S.update||{};const b=$('#upd');if(up.available&&up.status!=='pobieranie'){b.hidden=false;$('#updTxt').textContent=`Dostępna wersja ${up.latest}`}else b.hidden=true;
$('#updState').textContent=up.status==='pobieranie'?'Pobieranie aktualizacji. Panda uruchomi się ponownie sama.':up.status&&up.status.startsWith('blad')?'Aktualizacja nie powiodła się: '+up.status.replace('blad: ',''):up.latest?(up.available?'':'Masz najnowszą wersję.'):''}
function renderMoods(){const g=$('#moods');g.innerHTML='';const c=colors();S.miny.forEach(m=>{const b=document.createElement('button');b.className='mood'+(m.id===S.mina?' on':'');b.setAttribute('aria-pressed',m.id===S.mina);
b.innerHTML=eye(c.style,m.id,c,false)+`<span>${m.nazwa}</span>`;b.onclick=async()=>{await post(`/api/mood?m=${m.id}&s=${dur}`);if(!dur){S.mina=m.id}S.widoczna=m.id;renderMoods();renderFace();if(dur)toast(`${m.nazwa} przez ${dur>=60?dur/60+' min':dur+' s'}`)};g.appendChild(b)})}
function renderStyles(){const g=$('#styles');g.innerHTML='';const c=colors();S.style.forEach(x=>{const b=document.createElement('button');b.className='st'+(x.id===c.style?' on':'');b.setAttribute('aria-pressed',x.id===c.style);
b.innerHTML=eye(x.id,'normalna',{...c,iris:x.id===c.style?c.iris:({kawaii:'#6B3E1F',kot:'#9BC53D',robot:'#00D8FF',smok:'#FF6A00'}[x.id])},false)+x.nazwa;
b.onclick=async()=>{await post('/api/config',{style:x.id,save:true});await load();toast('Styl: '+x.nazwa)};g.appendChild(b)})}
function renderIcons(){const g=$('#icons');if(g.children.length)return;S.ikony.forEach(x=>{const b=document.createElement('button');b.className='chip';b.textContent=x.nazwa;b.onclick=()=>{post(`/api/icon?i=${x.id}&s=8`);toast('Ikona: '+x.nazwa)};g.appendChild(b)})}
function fillForm(){const c=S.cfg;const dm=$('#o-m');if(!dm.options.length)S.miny.forEach(m=>{const o=document.createElement('option');o.value=m.id;o.textContent=m.nazwa;dm.appendChild(o)});
$$('[data-k]').forEach(el=>{const k=el.dataset.k;if(el.type==='checkbox')el.checked=!!c[k];else el.value=c[k];showV(el)});
const n=S.net;$('#n-h').value=n.mqttHost;$('#n-p').value=n.mqttPort;$('#n-u').value=n.mqttUser;$('#n-t').value=n.baseTopic;$('#n-n').value=n.hostname;
$('#n-pw').placeholder=n.mqttPassSet?'bez zmian':'brak';$('#n-pp').placeholder=n.panelPassSet?'bez zmian':'ustaw hasło';
$('#netNote').textContent=n.panelPassSet?'':'Panel nie ma hasła. Każdy w Twojej sieci może zmieniać ustawienia pandy.'}
function showV(el){const v=el.parentNode.querySelector('.v');if(v&&el.type==='range')v.textContent=el.value+(el.dataset.u||'')}
function val(el){if(el.type==='checkbox')return el.checked;if(el.type==='range'||el.dataset.k.startsWith('rot'))return parseInt(el.value);return el.value}
function setDirty(d){dirty=d;$('#savebar').classList.toggle('show',d&&$('#t-wyglad').classList.contains('on'))}
$$('[data-k]').forEach(el=>el.addEventListener('input',()=>{showV(el);const k=el.dataset.k,v=val(el);S.cfg[k]=v;renderFace();if(['iris','pupil','bg','heart','star','irisSize','pupilSize','blush'].includes(k)){renderMoods();renderStyles()}
setDirty(true);clearTimeout(tmr);tmr=setTimeout(()=>post('/api/config',{[k]:v}),120)}));
async function save(){const b={save:true};$$('[data-k]').forEach(el=>b[el.dataset.k]=val(el));await post('/api/config',b);setDirty(false);toast('Zapisano')}
async function saveNet(){const b={save:true,mqttHost:$('#n-h').value.trim(),mqttPort:parseInt($('#n-p').value)||1883,mqttUser:$('#n-u').value,baseTopic:$('#n-t').value.trim()||'panda',hostname:$('#n-n').value.trim()||'panda'};
if($('#n-pw').value)b.mqttPass=$('#n-pw').value;if($('#n-pp').value)b.panelPass=$('#n-pp').value;const r=await post('/api/config',b);$('#n-pw').value='';$('#n-pp').value='';
toast(r&&r.restart?'Zapisano. Panda uruchamia się ponownie':'Zapisano');setTimeout(load,2500)}
function look(k){post(`/api/look?k=${k}&s=3`)}
async function checkUpd(){await post('/api/update-check');toast('Sprawdzam aktualizacje');setTimeout(load,4000)}
async function installUpd(){if(!ask('Zainstalować nową wersję? Panda uruchomi się ponownie.'))return;await post('/api/update-install');toast('Aktualizuję');$('#upd').hidden=true}
$$('#dur button').forEach(b=>b.onclick=()=>{$$('#dur button').forEach(x=>x.classList.remove('on'));b.classList.add('on');dur=+b.dataset.s});
$$('nav button').forEach(b=>b.onclick=()=>{$$('nav button').forEach(x=>x.classList.remove('on'));b.classList.add('on');$$('.tab').forEach(t=>t.classList.remove('on'));$('#t-'+b.dataset.t).classList.add('on');setDirty(dirty);scrollTo(0,0)});
async function load(){try{const r=await fetch('/api/state');S=await r.json();setDirty(false);fillForm();renderFace();renderMoods();renderStyles();renderIcons();renderConn()}catch(e){$('#now').textContent='Panda nie odpowiada. Sprawdź, czy jest włączona.'}}
async function poll(){if(!S)return;try{const r=await fetch('/api/state');const n=await r.json();S.net=n.net;S.update=n.update;S.fw=n.fw;
if(n.mina!==S.mina||n.widoczna!==S.widoczna){S.mina=n.mina;S.widoczna=n.widoczna;renderMoods();renderFace()}
if(!dirty&&n.cfg.style!==S.cfg.style){S.cfg=n.cfg;renderFace();renderMoods();renderStyles();fillForm()}renderConn()}catch(e){}}
load();setInterval(poll,4000);
</script></body></html>
)HTML";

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
