#pragma once
#include <Arduino.h>

static const char INDEX_HTML[] PROGMEM = R"HTML(<!DOCTYPE html>
<html lang="pl"><head>
<meta charset="utf-8"><meta name="viewport" content="width=device-width,initial-scale=1,viewport-fit=cover">
<meta name="apple-mobile-web-app-capable" content="yes"><meta name="mobile-web-app-capable" content="yes">
<meta name="apple-mobile-web-app-title" content="Panda"><meta name="apple-mobile-web-app-status-bar-style" content="black-translucent">
<meta name="theme-color" content="#0E1A45">
<link rel="apple-touch-icon" href="/apple-touch-icon.png"><link rel="icon" type="image/png" href="/icon-192.png"><link rel="manifest" href="/manifest.webmanifest">
<title>Panda</title>
<style>
:root{--bg1:#0E1A45;--bg2:#2A1A5E;--glass:rgba(255,255,255,.055);--glass2:rgba(255,255,255,.09);--edge:rgba(255,255,255,.10);
--ink:#EEF1FA;--mut:#9DA6C7;--dim:#6C759A;--acc:#5AA9FF;--ok:#3DDC84;--bad:#FF6B6B;--warn:#FFC857;
--f:-apple-system,"SF Pro Display",system-ui,"Segoe UI",sans-serif;--m:ui-monospace,"SF Mono",Menlo,monospace}
*{box-sizing:border-box;-webkit-tap-highlight-color:transparent}
html{background:var(--bg1);-webkit-text-size-adjust:100%}
body{margin:0;min-height:100vh;color:var(--ink);font:15px/1.45 var(--f);overscroll-behavior-y:none}
body::after{content:"";position:fixed;left:0;right:0;top:0;height:env(safe-area-inset-top);background:var(--bg1);z-index:8}
button,label,.pill{-webkit-user-select:none;user-select:none;touch-action:manipulation}
body::before{content:"";position:fixed;inset:0;z-index:-1;background:radial-gradient(1200px 700px at 85% 110%,#4B2386 0,transparent 60%),radial-gradient(900px 600px at 0% 0%,#14296B 0,transparent 55%),linear-gradient(160deg,var(--bg1),var(--bg2))}
button,input,select{font:inherit;color:inherit}
button{cursor:pointer}
:focus-visible{outline:2px solid var(--acc);outline-offset:2px}
.wrap{max-width:1180px;margin:0 auto;padding:calc(18px + env(safe-area-inset-top)) max(16px,env(safe-area-inset-right)) calc(90px + env(safe-area-inset-bottom)) max(16px,env(safe-area-inset-left))}
header{display:flex;align-items:center;gap:14px;margin-bottom:18px}
.logo{cursor:pointer;width:44px;height:44px;border-radius:13px;display:grid;place-items:center;background:var(--glass2);border:1px solid var(--edge)}
.brand b{display:block;font-size:19px;letter-spacing:.32em;font-weight:700}
.brand span{display:block;font-size:11px;letter-spacing:.38em;color:var(--mut)}
.hdr-r{margin-left:auto;display:flex;align-items:center;gap:14px}
.pill{display:inline-flex;align-items:center;gap:8px;padding:8px 14px;border-radius:999px;background:var(--glass);border:1px solid var(--edge);font-weight:600;font-size:14px}
.dot{width:8px;height:8px;border-radius:50%;background:var(--dim);flex:none}
.dot.ok{background:var(--ok);box-shadow:0 0 0 3px rgba(61,220,132,.18)}.dot.bad{background:var(--bad);box-shadow:0 0 0 3px rgba(255,107,107,.18)}
.clock{text-align:right;line-height:1.1}.clock b{font-size:26px;font-weight:300;letter-spacing:.02em}.clock span{display:block;font-size:12px;color:var(--mut)}
.grid{display:grid;gap:16px}
@media(min-width:900px){.grid{grid-template-columns:360px 1fr;align-items:start;gap:24px}.side{position:sticky;top:18px;margin-top:62px}}
.card{background:var(--glass);border:1px solid var(--edge);border-radius:22px;backdrop-filter:blur(14px);-webkit-backdrop-filter:blur(14px)}
.hero{padding:22px 18px 18px;text-align:center}
.eyes{display:flex;justify-content:center;gap:22px}
.eye{width:128px;height:128px;border-radius:50%;padding:7px;background:#0A0F24;border:1px solid var(--edge);box-shadow:0 10px 30px rgba(0,0,0,.35),inset 0 0 0 1px rgba(255,255,255,.04)}
.eye svg{width:100%;height:100%;border-radius:50%;display:block}
.hero h1{font-size:22px;margin:16px 0 2px;font-weight:700}
.now{color:var(--mut);font-size:14px}
.conn{display:flex;justify-content:center;gap:8px;flex-wrap:wrap;margin-top:12px}
.conn .pill{font-size:13px;font-weight:500;padding:6px 12px}
.stats{display:grid;grid-template-columns:1fr 1fr;gap:10px;margin-top:10px}
.stat{display:flex;align-items:center;gap:12px;padding:12px 14px}
.ring{width:46px;height:46px;flex:none;position:relative}
.ring svg{width:46px;height:46px;transform:rotate(-90deg)}
.ring em{position:absolute;inset:0;display:grid;place-items:center;font-style:normal;font-size:10px;font-weight:700;letter-spacing:-.02em}
.ic{width:40px;height:40px;border-radius:12px;display:grid;place-items:center;background:var(--glass2);flex:none}
.stat b{display:block;font-size:17px;font-weight:700;line-height:1.15}
.stat small{display:block;color:var(--mut);font-size:12px}
.mono{font-family:var(--m);font-size:12px;color:var(--mut)}
.upd{margin-top:12px;padding:14px 16px;display:flex;align-items:center;gap:12px;border-color:rgba(90,169,255,.45);background:rgba(90,169,255,.12)}
.upd[hidden],.pill[hidden]{display:none}.upd p{margin:0;flex:1}
.tabs{display:flex;gap:8px;margin-bottom:0;position:sticky;top:env(safe-area-inset-top);z-index:3;padding:10px 0;overflow-x:auto}
@media(max-width:899px){.tabs{justify-content:center}}
.clocks{display:grid;grid-template-columns:repeat(auto-fill,minmax(140px,1fr));gap:10px;margin-bottom:12px}
.ck{border:1px solid var(--edge);background:var(--glass);border-radius:18px;padding:12px 8px 10px;text-align:center;font-size:14px;color:var(--ink)}
.ck:hover{background:var(--glass2)}
.ck svg{width:100%;max-width:150px;height:auto;display:block;margin:0 auto 8px}
.ck.on{border-color:rgba(90,169,255,.7);background:rgba(90,169,255,.15)}
.tabs button{border:1px solid var(--edge);background:var(--glass);border-radius:999px;padding:9px 18px;font-weight:600;color:var(--ink);white-space:nowrap;backdrop-filter:blur(14px);-webkit-backdrop-filter:blur(14px)}
.tabs button span{color:var(--mut);font-weight:500;margin-left:6px;font-size:13px}
.tabs button.on{background:rgba(90,169,255,.18);border-color:rgba(90,169,255,.6)}
h2{font-size:20px;font-weight:700;margin:22px 2px 2px}
.sub{color:var(--mut);font-size:13px;margin:0 2px 12px}
.moods{display:grid;grid-template-columns:repeat(auto-fill,minmax(104px,1fr));gap:10px}
.mood,.st{border:1px solid var(--edge);background:var(--glass);border-radius:18px;padding:12px 6px 10px;text-align:center;font-size:14px;color:var(--ink);transition:background .15s,border-color .15s}
.mood:hover,.st:hover{background:var(--glass2)}
.mood svg,.st svg{width:52px;height:52px;display:block;margin:0 auto 7px;border-radius:50%;box-shadow:0 0 0 1px var(--edge)}
.mood.on,.st.on{border-color:rgba(90,169,255,.7);background:rgba(90,169,255,.15)}
.styles{display:grid;grid-template-columns:repeat(auto-fill,minmax(110px,1fr));gap:10px}
.seg{display:inline-flex;gap:4px;padding:4px;border-radius:999px;background:var(--glass);border:1px solid var(--edge);margin-top:12px;flex-wrap:wrap}
.seg button{border:0;background:none;border-radius:999px;padding:7px 14px;font-size:13px;color:var(--mut)}
.seg button.on{background:var(--acc);color:#06122E;font-weight:700}
.segl{display:flex;align-items:center;gap:10px;flex-wrap:wrap}.segl .mono{margin-top:12px}
.two{display:grid;gap:12px;align-items:start}
@media(min-width:620px){.two{grid-template-columns:1fr 1fr}}
.panel{padding:16px}
.panel h3{margin:0 0 10px;font-size:15px}
.acts{display:grid;grid-template-columns:1fr 1fr;gap:8px}
.btn{border:1px solid var(--edge);border-radius:14px;padding:11px 14px;background:var(--glass);font-weight:600;font-size:14px;color:var(--ink)}
.btn:hover{background:var(--glass2)}
.btn.pri{background:var(--acc);border-color:var(--acc);color:#06122E}
.btn.danger{color:var(--bad)}
.pad{display:grid;grid-template-columns:repeat(3,52px);grid-template-rows:repeat(3,42px);gap:6px;justify-content:center}
.pad button{border:1px solid var(--edge);border-radius:12px;background:var(--glass);font-size:17px}
.pad button:hover{background:var(--glass2)}
.icons{display:grid;grid-template-columns:repeat(auto-fill,minmax(120px,1fr));gap:8px}
.icn{display:flex;align-items:center;gap:10px;border:1px solid var(--edge);background:var(--glass);border-radius:14px;padding:10px 12px;font-size:14px;text-align:left}
.icn:hover{background:var(--glass2)}.icn i{font-style:normal;font-size:18px}
.group{overflow:hidden}
.row{display:flex;align-items:center;gap:12px;padding:0 16px;height:56px}
.row+.row{border-top:1px solid var(--edge)}
.row label,.row .k{flex:1}
.row .v{color:var(--mut);font-family:var(--m);font-size:13px;min-width:40px;text-align:right}
.row input[type=range]{flex:1.3;accent-color:var(--acc)}
.row input[type=color]{width:32px;height:32px;border:1px solid var(--edge);border-radius:50%;padding:0;background:none;overflow:hidden}
.row input[type=color]::-webkit-color-swatch-wrapper{padding:0}.row input[type=color]::-webkit-color-swatch{border:0;border-radius:50%}
.row select{height:34px;border:1px solid var(--edge);background:rgba(0,0,0,.25);border-radius:10px;color:var(--ink);padding:6px 8px}
.row input[type=text],.row input[type=password],.row input[type=number]{flex:1.3;border:1px solid var(--edge);background:rgba(0,0,0,.25);border-radius:10px;text-align:right;color:var(--ink);padding:7px 10px;min-width:0}
.sw{appearance:none;-webkit-appearance:none;width:46px;height:28px;border-radius:999px;background:rgba(255,255,255,.15);position:relative;transition:background .15s;flex:none}
.sw::after{content:"";position:absolute;top:3px;left:3px;width:22px;height:22px;border-radius:50%;background:#fff;transition:transform .15s}
.sw:checked{background:var(--ok)}.sw:checked::after{transform:translateX(18px)}
.tab{display:none}.tab.on{display:block}
.note{color:var(--mut);font-size:13px;margin:8px 2px 0}.note.w{color:var(--warn)}
.savebar{position:fixed;left:0;right:0;bottom:calc(16px + env(safe-area-inset-bottom));display:none;justify-content:center;padding:0 16px;z-index:6}
.savebar.show{display:flex}
.savebar div{max-width:520px;width:100%;background:rgba(20,26,60,.92);border:1px solid var(--edge);backdrop-filter:blur(14px);-webkit-backdrop-filter:blur(14px);border-radius:18px;padding:10px 10px 10px 16px;display:flex;align-items:center;gap:8px;box-shadow:0 12px 40px rgba(0,0,0,.4)}
.savebar span{flex:1}
.savebar button{border:0;border-radius:11px;padding:8px 14px;font-weight:600;background:transparent}
.savebar button.pri{background:var(--acc);color:#06122E}
#toast{position:fixed;left:50%;top:calc(16px + env(safe-area-inset-top));transform:translate(-50%,-90px);background:rgba(20,26,60,.95);border:1px solid var(--edge);padding:10px 18px;border-radius:999px;font-size:14px;transition:transform .2s;z-index:9}
#toast.v{transform:translate(-50%,0)}
@media(max-width:520px){.eye{width:112px;height:112px}.clock{display:none}.styles{grid-template-columns:repeat(3,1fr)}}
@media(prefers-reduced-motion:reduce){*{transition:none!important}}
</style></head><body>
<div class="wrap">
<header>
<div class="logo" role="button" aria-label="Odśwież" onclick="load();toast('Odświeżono')"><svg width="26" height="26" viewBox="0 0 26 26"><circle cx="13" cy="14" r="10" fill="none" stroke="#5AA9FF" stroke-width="2"/><circle cx="5" cy="5" r="3.2" fill="#5AA9FF"/><circle cx="21" cy="5" r="3.2" fill="#5AA9FF"/><ellipse cx="9" cy="13" rx="2.4" ry="3" fill="#EEF1FA"/><ellipse cx="17" cy="13" rx="2.4" ry="3" fill="#EEF1FA"/></svg></div>
<div class="brand"><b>PANDA</b><span>OCZY</span></div>
<div class="hdr-r"><span class="pill"><i class="dot" id="dOn"></i><span id="tOn">łączenie</span></span><div class="clock"><b id="clk">--:--</b><span id="dte"></span></div></div>
</header>
<div class="grid">
<aside class="side">
<section class="card hero" aria-label="Podgląd oczu">
<div class="eyes"><div class="eye" id="eyeL"></div><div class="eye" id="eyeR"></div></div>
<h1 id="moodName">Panda</h1>
<div class="now" id="now">Łączenie…</div>
<div class="conn"><span class="pill"><i class="dot" id="dW"></i><span id="tW">Wi-Fi</span></span><span class="pill"><i class="dot" id="dM"></i><span id="tM">Home Assistant</span></span><span class="pill" id="pN" hidden>🌙 Śpi, ekrany zgaszone</span></div>
</section>
<div class="card upd" id="upd" hidden><p id="updTxt"></p><button class="btn pri" onclick="installUpd()">Aktualizuj</button></div>
<div class="stats">
<div class="card stat"><div class="ring"><svg viewBox="0 0 46 46"><circle cx="23" cy="23" r="19" fill="none" stroke="rgba(255,255,255,.12)" stroke-width="5"/><circle id="rW" cx="23" cy="23" r="19" fill="none" stroke="#5AA9FF" stroke-width="5" stroke-linecap="round" stroke-dasharray="0 120"/></svg><em id="rWt">–</em></div><div><b id="sWq">Wi-Fi</b><small id="sW">– dBm</small></div></div>
<div class="card stat"><div class="ic" id="icHA"><i class="dot" id="dHA"></i></div><div><b id="sHA">HA</b><small>Home Assistant</small></div></div>
<div class="card stat"><div class="ic"><svg width="20" height="20" viewBox="0 0 20 20" fill="none" stroke="#9DA6C7" stroke-width="1.8"><circle cx="10" cy="10" r="7.5"/><path d="M10 5.5V10l3 2"/></svg></div><div><b id="sUp">–</b><small>działa od</small></div></div>
<div class="card stat"><div class="ic"><svg width="20" height="20" viewBox="0 0 20 20" fill="none" stroke="#9DA6C7" stroke-width="1.8"><rect x="4" y="4" width="12" height="12" rx="2"/><path d="M8 1.5v2.5M12 1.5v2.5M8 16v2.5M12 16v2.5M1.5 8H4M1.5 12H4M16 8h2.5M16 12h2.5"/></svg></div><div><b id="sFw">–</b><small id="sFps">firmware</small></div></div>
</div>
</aside>
<main>
<div class="tabs" role="tablist">
<button class="on" data-t="miny">Miny<span id="cM"></span></button><button data-t="wyglad">Wygląd</button><button data-t="ust">Ustawienia</button>
</div>

<div class="tab on" id="t-miny">
<h2>Mina</h2>
<p class="sub">Dotknij, żeby zmienić. Wybierz czas, jeśli ma wrócić sama.</p>
<div class="moods" id="moods"></div>
<div class="seg" id="dur" role="group" aria-label="Jak długo">
<button data-s="0" class="on">Na stałe</button><button data-s="5">5 s</button><button data-s="30">30 s</button><button data-s="300">5 min</button></div>
<div class="two" style="margin-top:18px">
<section class="card panel"><h3>Gesty</h3><div class="acts"><button class="btn" onclick="post('/api/blink')">Mrugnij</button><button class="btn" onclick="post('/api/wink')">Puść oczko</button></div></section>
<section class="card panel"><h3>Spojrzenie</h3><div class="pad" aria-label="Kierunek spojrzenia">
<span></span><button aria-label="Spójrz w górę" onclick="look('gora')">↑</button><span></span>
<button aria-label="Spójrz w lewo" onclick="look('lewo')">←</button><button aria-label="Patrz przed siebie" onclick="look('srodek')">•</button><button aria-label="Spójrz w prawo" onclick="look('prawo')">→</button>
<span></span><button aria-label="Spójrz w dół" onclick="look('dol')">↓</button><span></span></div></section>
</div>
<h2>Ikony</h2>
<div class="segl"><div class="seg" id="idur" role="group" aria-label="Czas ikony"><button data-s="8" class="on">8 s</button><button data-s="30">30 s</button><button data-s="90">1,5 min</button></div><span class="mono">tyle ikona zastępuje oczy</span></div>
<div class="icons" id="icons" style="margin-top:12px"></div>
</div>

<div class="tab" id="t-wyglad">
<h2>Styl oczu</h2>
<p class="sub">Zmienia się od razu i zostaje zapisany.</p>
<div class="styles" id="styles"></div>
<div class="two">
<section><h2>Kolory</h2><p class="sub">Źrenica, tło i dodatki są wspólne dla wszystkich stylów.</p><div class="card group">
<div class="row"><label for="c-iris">Tęczówka</label><input type="color" id="c-iris" data-k="iris"></div>
<div class="row"><label for="c-pupil">Źrenica</label><input type="color" id="c-pupil" data-k="pupil"></div>
<div class="row"><label for="c-bg">Tło ekranu</label><input type="color" id="c-bg" data-k="bg"></div>
<div class="row"><label for="c-heart">Serduszka i rumieńce</label><input type="color" id="c-heart" data-k="heart"></div>
<div class="row"><label for="c-star">Gwiazdki</label><input type="color" id="c-star" data-k="star"></div>
</div></section>
<section><h2>Ekrany</h2><p class="sub">Ustawienia wyświetlaczy i startu.</p><div class="card group">
<div class="row"><label for="o-l">Obrót lewego oka</label><select id="o-l" data-k="rotLeft"><option value="0">0°</option><option value="1">90°</option><option value="2">180°</option><option value="3">270°</option></select></div>
<div class="row"><label for="o-r">Obrót prawego oka</label><select id="o-r" data-k="rotRight"><option value="0">0°</option><option value="1">90°</option><option value="2">180°</option><option value="3">270°</option></select></div>
<div class="row"><label for="s-spi">Szybki tryb ekranów (80 MHz)</label><input type="checkbox" class="sw" id="s-spi" data-k="spiFast"></div>
<div class="row"><label for="o-m">Mina po włączeniu</label><select id="o-m" data-k="defaultMood"></select></div>
<div class="row"><label for="s-xm">Tryb świąteczny</label><input type="checkbox" class="sw" id="s-xm" data-k="xmas"></div>
<div class="row"><label for="s-bl">Rumieńce przy uśmiechu</label><input type="checkbox" class="sw" id="s-bl" data-k="blush"></div>
</div></section>
</div>
<h2>Zachowanie</h2><p class="sub">Jak panda patrzy, mruga i się wygłupia.</p>
<div class="card group">
<div class="row"><label for="r-is">Wielkość tęczówki</label><input type="range" id="r-is" min="60" max="115" data-k="irisSize"><span class="v"></span></div>
<div class="row"><label for="r-ps">Wielkość źrenicy</label><input type="range" id="r-ps" min="20" max="90" data-k="pupilSize"><span class="v"></span></div>
<div class="row"><label for="r-bl">Mruganie co</label><input type="range" id="r-bl" min="1" max="30" data-k="blinkEvery" data-u=" s"><span class="v"></span></div>
<div class="row"><label for="r-lk">Rozglądanie się</label><input type="range" id="r-lk" min="0" max="100" data-k="lookAmount" data-u="%"><span class="v"></span></div>
<div class="row"><label for="r-q">Charakter</label><input type="range" id="r-q" min="0" max="100" data-k="quirks" data-u="%"><span class="v"></span></div>
</div>
<p class="note">Charakter to wybryki: oczko, zerkanie, zez, ziewanie. Przy 0% ich nie ma.</p>
<h2>Zegar</h2><p class="sub">Co jakiś czas oczy pokazują godzinę: lewe godziny, prawe minuty. Dotknij wyglądu, żeby go wybrać i zobaczyć na pandzie.</p>
<div class="clocks" id="clocks"></div>
<div class="card group">
<div class="row"><label for="s-ck">Pokazuj godzinę</label><input type="checkbox" class="sw" id="s-ck" data-k="clockOn"></div>
<div class="row"><label for="c-ev">Co ile</label><select id="c-ev" data-k="clockEvery" data-n="1"><option value="1">co minutę</option><option value="5">co 5 min</option><option value="10">co 10 min</option><option value="15">co 15 min</option><option value="30">co 30 min</option><option value="60">co godzinę</option></select></div>
<div class="row"><label for="r-cs">Jak długo</label><input type="range" id="r-cs" min="3" max="30" data-k="clockSecs" data-u=" s"><span class="v"></span></div>
<div class="row"><label for="s-cw">Godziny na prawym oku</label><input type="checkbox" class="sw" id="s-cw" data-k="clockSwap"></div>
</div>
<div class="acts" style="grid-template-columns:1fr;margin-top:10px"><button class="btn" onclick="post('/api/clock');toast('Zegar na oczach')">Pokaż teraz</button></div>
<p class="note">Zegar pojawia się o pełnych wielokrotnościach, np. co 15 min o :00, :15, :30 i :45. Zmiana wyglądu od razu pokazuje podgląd na pandzie.</p>
<div class="two">
<section><h2>Noc</h2><p class="sub">Panda zasypia, a ekrany gasną. Dotyk lub komenda budzi ją na chwilę.</p><div class="card group">
<div class="row"><label for="s-nt">Tryb nocny</label><input type="checkbox" class="sw" id="s-nt" data-k="nightOn"></div>
<div class="row"><label for="n-from">Od godziny</label><select id="n-from" data-k="nightFrom" data-n="1"></select></div>
<div class="row"><label for="n-to">Do godziny</label><select id="n-to" data-k="nightTo" data-n="1"></select></div>
</div></section>
<section><h2>Głaskanie</h2><p class="sub">Krótki dotyk to uśmiech, dłuższy to serduszka.</p><div class="card group">
<div class="row"><label for="s-tc">Czujnik dotyku</label><input type="checkbox" class="sw" id="s-tc" data-k="touchOn"></div>
<div class="row"><label for="r-ts">Czułość</label><input type="range" id="r-ts" min="0" max="100" data-k="touchSens" data-u="%"><span class="v"></span></div>
<div class="row"><span class="k">Odczyt</span><i class="dot" id="tDot"></i><span class="v" id="tVal">–</span></div>
</div><p class="note">Dotknij głowy pandy i patrz na odczyt. Gdy kropka nie zapala się, zwiększ czułość. Gdy zapala się sama, zmniejsz.</p></section>
</div>
</div>

<div class="tab" id="t-ust">
<div class="two">
<section><h2>Home Assistant</h2><p class="sub">Połączenie przez MQTT.</p><div class="card group">
<div class="row"><label for="n-h">Broker</label><input type="text" id="n-h" placeholder="np. 192.168.1.10" autocomplete="off"></div>
<div class="row"><label for="n-p">Port</label><input type="number" id="n-p" placeholder="1883"></div>
<div class="row"><label for="n-u">Użytkownik</label><input type="text" id="n-u" autocomplete="off"></div>
<div class="row"><label for="n-pw">Hasło</label><input type="password" id="n-pw" autocomplete="new-password"></div>
<div class="row"><label for="n-t">Temat</label><input type="text" id="n-t"></div>
</div></section>
<section><h2>Panda w sieci</h2><p class="sub">Nazwa i dostęp do panelu.</p><div class="card group">
<div class="row"><label for="n-n">Nazwa</label><input type="text" id="n-n"></div>
<div class="row"><label for="n-pp">Nowe hasło panelu</label><input type="password" id="n-pp" autocomplete="new-password"></div>
</div><p class="note w" id="netNote"></p>
<div class="acts" style="grid-template-columns:1fr;margin-top:10px"><button class="btn pri" onclick="saveNet()">Zapisz ustawienia sieci</button></div></section>
</div>
<h2>Urządzenie</h2>
<div class="card group">
<div class="row"><span class="k">Wersja</span><span class="v" id="i-fw"></span></div>
<div class="row"><span class="k">Adres</span><span class="v" id="i-ip"></span></div>
<div class="row"><span class="k">Sygnał Wi-Fi</span><span class="v" id="i-rssi"></span></div>
<div class="row"><span class="k">Działa od</span><span class="v" id="i-up"></span></div>
</div>
<div class="card group" style="margin-top:10px"><div class="row"><label for="s-au">Aktualizuj automatycznie w nocy</label><input type="checkbox" class="sw" id="s-au" data-k="autoUpdate"></div></div>
<p class="note">Nowa wersja instaluje się sama około 3:00. Ustawienia zostają.</p>
<p class="note" id="updState"></p>
<div class="acts" style="margin-top:10px"><button class="btn" onclick="checkUpd()">Sprawdź aktualizacje</button><button class="btn" onclick="location.href='/update'">Wgraj plik</button>
<button class="btn" onclick="ask('Zrestartować pandę?')&&post('/api/restart')">Uruchom ponownie</button><button class="btn danger" onclick="ask('Skasować Wi-Fi? Panda otworzy sieć Panda-Setup.')&&post('/api/wifi-reset')">Zmień Wi-Fi</button></div>
<div class="acts" style="grid-template-columns:1fr;margin-top:8px"><button class="btn danger" onclick="ask('Przywrócić ustawienia fabryczne? Stracisz kolory, Wi-Fi i MQTT.')&&post('/api/factory-reset')">Przywróć ustawienia fabryczne</button></div>
</div>
</main>
</div>
</div>
<div class="savebar" id="savebar"><div><span>Niezapisane zmiany</span><button onclick="load()">Cofnij</button><button class="pri" onclick="save()">Zapisz</button></div></div>
<div id="toast" role="status"></div>
<script>
let S=null,dur=0,idur=8,dirty=false,tmr=null,lastOk=0;
const ICO={drukarka:'🖨️',zmywarka:'🍽️',pralka:'🧺',poczta:'✉️',dzwonek:'🔔',uwaga:'⚠️',ok:'✅',choinka:'🎄',prezent:'🎁',fajerwerki:'🎆',medal:'🏅',rower:'🚴',triathlon:'🏊',brama:'🚗',lapka:'🐾',wlasna:'🖼️'};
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
else if(style==='sowa'){s+=`<circle cx="50" cy="50" r="${R}" fill="${mix(col,'#1A0E00',.82)}"/><circle cx="50" cy="50" r="${R-5}" fill="${mix(col,'#5A2800',.35)}"/><circle cx="50" cy="50" r="${R-7}" fill="${col}"/><circle cx="50" cy="50" r="${R*.62}" fill="${mix(col,'#FFF0A0',.35)}"/><circle cx="50" cy="50" r="${Math.max(P,R*.42)}" fill="${pu}"/><circle cx="${50-R*.32}" cy="${50-R*.36}" r="${R*.17}" fill="#fff"/>`}
else if(style==='galaktyka'){const dp=mix(col,'#05051A',.82);s+=`<circle cx="50" cy="50" r="${R}" fill="${dp}"/><circle cx="${50-R*.3}" cy="${50-R*.2}" r="${R*.42}" fill="${mix(col,dp,.45)}"/><circle cx="${50+R*.3}" cy="${50+R*.25}" r="${R*.38}" fill="${mix(mix(col,'#FF4FA3',.55),dp,.45)}"/><circle cx="${50+R*.1}" cy="${50-R*.4}" r="${R*.3}" fill="${mix(mix(col,'#35D0FF',.55),dp,.5)}"/>`;for(let i=0;i<14;i++){const a=i*2.4,rr=P+4+((i*37)%10)/10*(R-P-6);s+=`<circle cx="${50+Math.cos(a)*rr}" cy="${50+Math.sin(a)*rr}" r="${i%4?0.9:1.6}" fill="#fff"/>`}s+=`<circle cx="50" cy="50" r="${P+3}" fill="${mix(col,'#FFFFFF',.25)}"/><circle cx="50" cy="50" r="${P}" fill="${pu}"/>`}
else if(style==='pixel'){const S=5,n=Math.ceil(R/S)+1;for(let gy=-n;gy<=n;gy++)for(let gx=-n;gx<=n;gx++){const d=Math.hypot(gx+.5,gy+.5)*S;if(d>R)continue;let f=d>R-S?dk:(gy>n/3?mix(col,'#FFFFFF',.35):col);if(d<P)f=pu;s+=`<rect x="${50+gx*S}" y="${50+gy*S}" width="${S-.6}" height="${S-.6}" fill="${f}"/>`}s+=`<rect x="${50-R*.5}" y="${50-R*.5}" width="${S*2}" height="${S*2}" fill="#fff"/>`}
else if(style==='minimal'){const rx=6+P*.18;s=`<svg viewBox="0 0 100 100" aria-hidden="true"><rect width="100" height="100" fill="#F4F4EF"/><ellipse cx="50" cy="50" rx="${rx}" ry="${rx*1.25}" fill="${col}"/><circle cx="${50-rx*.35}" cy="${50-rx*.5}" r="${rx*.22}" fill="#fff"/>`}
else if(style==='licznik'){const fc=mix(col,'#0B0F14',.88);const arc=(a0,a1,rad)=>{const p=a=>[50+Math.cos((a+90)*Math.PI/180)*rad,50+Math.sin((a+90)*Math.PI/180)*rad];const[x0,y0]=p(a0),[x1,y1]=p(a1);return`M${x0} ${y0} A${rad} ${rad} 0 ${a1-a0>180?1:0} 1 ${x1} ${y1}`};const v=45+270*.3;s+=`<circle cx="50" cy="50" r="${R}" fill="${mix(col,'#000000',.35)}"/><circle cx="50" cy="50" r="${R-2.5}" fill="${fc}"/><path d="${arc(45,315,R-6)}" stroke="${mix(col,'#0B0F14',.7)}" stroke-width="3" fill="none"/><path d="${arc(45,v,R-6)}" stroke="${col}" stroke-width="3" fill="none" stroke-linecap="round"/><line x1="50" y1="50" x2="${50+Math.cos((v+90)*Math.PI/180)*(R-12)}" y2="${50+Math.sin((v+90)*Math.PI/180)*(R-12)}" stroke="${col}" stroke-width="3" stroke-linecap="round"/><circle cx="50" cy="50" r="5" fill="#1C2228"/><circle cx="50" cy="50" r="2.5" fill="${col}"/>`}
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
$('#moodName').textContent=nameOf(S.miny,m);$('#now').textContent=`styl ${nameOf(S.style,c.style)}`+(S.widoczna&&S.widoczna!==S.mina?` · wraca do: ${nameOf(S.miny,S.mina)}`:'');$('#cM').textContent=S.miny.length}
function renderConn(){const n=S.net;$('#pN').hidden=!S.noc;const w=n.rssi>-60?'mocne':n.rssi>-72?'dobre':'słabe';
$('#dW').className='dot '+(n.rssi>-75?'ok':'bad');$('#tW').textContent='Wi-Fi '+w;
$('#dM').className='dot '+(n.mqttConnected?'ok':(n.mqttHost?'bad':''));$('#tM').textContent=n.mqttConnected?'Home Assistant':(n.mqttHost?'Brak połączenia z HA':'HA nieskonfigurowany');
$('#dHA').className='dot '+(n.mqttConnected?'ok':(n.mqttHost?'bad':''));$('#sHA').textContent=n.mqttConnected?'Połączony':(n.mqttHost?'Brak':'Wyłączony');
const pc=Math.max(0,Math.min(100,2*(n.rssi+100)));$('#rW').setAttribute('stroke-dasharray',(pc*1.19).toFixed(1)+' 120');$('#rW').setAttribute('stroke',pc>50?'#3DDC84':pc>30?'#FFC857':'#FF6B6B');$('#rWt').textContent=pc+'%';$('#sWq').textContent=pc>70?'Mocne':pc>40?'Dobre':'Słabe';$('#sW').textContent=n.rssi+' dBm';$('#sFw').textContent=S.fw;$('#sFps').textContent=S.fps?`firmware · ${S.fps} FPS`:'firmware';
$('#i-fw').textContent=S.fw;$('#i-ip').textContent=n.ip;$('#i-rssi').textContent=n.rssi+' dBm';
const u=n.uptime,d=Math.floor(u/86400),h=Math.floor(u%86400/3600),mi=Math.floor(u%3600/60);$('#i-up').textContent=(d?d+' d ':'')+(h?h+' h ':'')+mi+' min';$('#sUp').textContent=d?d+' d '+h+' h':h?h+' h '+mi+' min':mi+' min';
const up=S.update||{};const b=$('#upd');if(up.available&&up.status!=='pobieranie'){b.hidden=false;$('#updTxt').textContent=`Dostępna wersja ${up.latest}`}else b.hidden=true;
$('#updState').textContent=up.status==='pobieranie'?'Pobieranie aktualizacji. Panda uruchomi się ponownie sama.':up.status&&up.status.startsWith('blad')?'Aktualizacja nie powiodła się: '+up.status.replace('blad: ',''):up.latest?(up.available?'':'Masz najnowszą wersję.'):''}
function renderMoods(){const g=$('#moods');g.innerHTML='';const c=colors();S.miny.forEach(m=>{const b=document.createElement('button');b.className='mood'+(m.id===S.mina?' on':'');b.setAttribute('aria-pressed',m.id===S.mina);
b.innerHTML=eye(c.style,m.id,c,false)+`<span>${m.nazwa}</span>`;b.onclick=async()=>{await post(`/api/mood?m=${m.id}&s=${dur}`);if(!dur){S.mina=m.id}S.widoczna=m.id;renderMoods();renderFace();if(dur)toast(`${m.nazwa} przez ${dur>=60?dur/60+' min':dur+' s'}`)};g.appendChild(b)})}
function renderStyles(){const g=$('#styles');g.innerHTML='';const c=colors();S.style.forEach(x=>{const b=document.createElement('button');b.className='st'+(x.id===c.style?' on':'');b.setAttribute('aria-pressed',x.id===c.style);
b.innerHTML=eye(x.id,'normalna',{...c,iris:x.id===c.style?c.iris:((c.styleIris&&c.styleIris[S.style.indexOf(x)])||{kawaii:'#6B3E1F',kot:'#9BC53D',robot:'#00D8FF',smok:'#FF6A00',sowa:'#F2A21B',galaktyka:'#7B4DFF',pixel:'#4FC3F7',minimal:'#161616',licznik:'#3DDC84'}[x.id])},false)+x.nazwa;
b.onclick=async()=>{await post('/api/config',{style:x.id,save:true});await load();toast('Styl: '+x.nazwa)};g.appendChild(b)})}

const CLOCKS=['Cyfrowy','Analogowy','Pierścienie','Nixie'];
const SEGS=[0x3F,0x06,0x5B,0x4F,0x66,0x6D,0x7D,0x07,0x7F,0x6F];
function segD(d,x,y,w,h,t,on,off){const m=SEGS[d],g=Math.max(.6,t/6),hh=(h-t)/2,r=t/2;
const sg=[[x+r+g,y,w-t-2*g,t],[x+w-t,y+r+g,t,hh-2*g],[x+w-t,y+hh+r+g,t,hh-2*g],[x+r+g,y+h-t,w-t-2*g,t],[x,y+hh+r+g,t,hh-2*g],[x,y+r+g,t,hh-2*g],[x+r+g,y+hh,w-t-2*g,t]];
return sg.map((q,i)=>(m>>i)&1||off?`<rect x="${q[0]}" y="${q[1]}" width="${q[2]}" height="${q[3]}" rx="${r}" fill="${(m>>i)&1?on:off}"/>`:'').join('')}
function segN(v,cx,cy,w,h,t,gap,on,off){const x0=cx-(2*w+gap)/2,y0=cy-h/2;return segD(Math.floor(v/10)%10,x0,y0,w,h,t,on,off)+segD(v%10,x0+w+gap,y0,w,h,t,on,off)}
function clockSvg(st,acc){const H=10,M=8,face='#0B0F14';let o='<svg viewBox="0 0 104 50" aria-hidden="true">';
[[26,true],[78,false]].forEach(([cx,hrs])=>{const v=hrs?H:M;o+=`<circle cx="${cx}" cy="25" r="24" fill="${st===3?'#000':face}"/>`;
const arc=(r,frac,col,w)=>{const a=frac*2*Math.PI,x=cx+Math.sin(a)*r,y=25-Math.cos(a)*r;return frac>=.999?`<circle cx="${cx}" cy="25" r="${r}" fill="none" stroke="${col}" stroke-width="${w}"/>`:`<path d="M${cx} ${25-r} A${r} ${r} 0 ${frac>.5?1:0} 1 ${x} ${y}" fill="none" stroke="${col}" stroke-width="${w}"/>`};
if(st===0){o+=arc(23,1,'#1E232B',1.2)+arc(23,.33,acc,1.2)+segN(v,cx,25,12.5,23,3,1.6,'#fff','#161A21')}
else if(st===1){for(let i=0;i<12;i++){const a=i*Math.PI/6,r1=i%3?19.5:17.5;o+=`<line x1="${cx+Math.sin(a)*22.5}" y1="${25-Math.cos(a)*22.5}" x2="${cx+Math.sin(a)*r1}" y2="${25-Math.cos(a)*r1}" stroke="#fff" stroke-width="${i%3?1:1.6}" stroke-linecap="round"/>`}
const hd=(a,L,w,c)=>`<line x1="${cx}" y1="25" x2="${cx+Math.sin(a)*L}" y2="${25-Math.cos(a)*L}" stroke="${c}" stroke-width="${w}" stroke-linecap="round"/>`;
o+=hd((H%12+M/60)*Math.PI/6,12,2.6,'#fff')+hd(M*Math.PI/30,18,1.8,'#fff')+hd(.7*Math.PI,20,.8,acc)+`<circle cx="${cx}" cy="25" r="2" fill="${acc}"/>`}
else if(st===2){const col=hrs?acc:mix(acc,'#FF4FA3',.45);o+=arc(20.5,1,mix(col,face,.82),3)+arc(20.5,hrs?(H%12+M/60)/12:M/60,col,3)+segN(v,cx,25,10,19,2.4,1.4,'#fff','#161A21')}
else{o+=segN(v,cx,25,12.5,23,3.6,1.8,'#5A2404','#1E0E04').replace(/#5A2404/g,'#FF8A2A')}});
return o+(st===0||st===3?`<circle cx="52" cy="21" r="1.2" fill="${st===3?'#FF8A2A':acc}"/><circle cx="52" cy="29" r="1.2" fill="${st===3?'#FF8A2A':acc}"/>`:'')+'</svg>'}
function renderClocks(){const g=$('#clocks');if(!g)return;g.innerHTML='';const cur=S.cfg.clockStyle|0,acc=S.cfg.iris||'#5AA9FF';
CLOCKS.forEach((n,i)=>{const b=document.createElement('button');b.className='ck'+(i===cur?' on':'');b.setAttribute('aria-pressed',i===cur);b.innerHTML=clockSvg(i,acc)+n;
b.onclick=async()=>{S.cfg.clockStyle=i;renderClocks();await post('/api/config',{clockStyle:i,save:true});toast('Zegar: '+n)};g.appendChild(b)})}
function renderIcons(){const g=$('#icons');if(g.children.length)return;S.ikony.forEach(x=>{const b=document.createElement('button');b.className='icn';b.innerHTML=`<i aria-hidden="true">${ICO[x.id]||'•'}</i>${x.nazwa}`;b.onclick=()=>{post(`/api/icon?i=${x.id}&s=${idur}`);toast(`${x.nazwa} przez ${idur>=60?'1,5 min':idur+' s'}`)};g.appendChild(b)})}
function fillForm(){const c=S.cfg;['#n-from','#n-to'].forEach(q=>{const e=$(q);if(!e.options.length)for(let h=0;h<24;h++){const o=document.createElement('option');o.value=h;o.textContent=(h<10?'0':'')+h+':00';e.appendChild(o)}});const dm=$('#o-m');if(!dm.options.length)S.miny.forEach(m=>{const o=document.createElement('option');o.value=m.id;o.textContent=m.nazwa;dm.appendChild(o)});
$$('[data-k]').forEach(el=>{const k=el.dataset.k;if(el.type==='checkbox')el.checked=!!c[k];else el.value=c[k];showV(el)});
const n=S.net;$('#n-h').value=n.mqttHost;$('#n-p').value=n.mqttPort;$('#n-u').value=n.mqttUser;$('#n-t').value=n.baseTopic;$('#n-n').value=n.hostname;
$('#n-pw').placeholder=n.mqttPassSet?'bez zmian':'brak';$('#n-pp').placeholder=n.panelPassSet?'bez zmian':'ustaw hasło';
$('#netNote').textContent=n.panelPassSet?'':'Panel nie ma hasła. Każdy w Twojej sieci może zmieniać ustawienia pandy.'}
function online(ok){if(ok)lastOk=Date.now();const on=Date.now()-lastOk<12000;$('#dOn').className='dot '+(on?'ok':'bad');$('#tOn').textContent=on?'online':'offline'}
function tick(){const d=new Date();$('#clk').textContent=d.toLocaleTimeString('pl-PL',{hour:'2-digit',minute:'2-digit'});$('#dte').textContent=d.toLocaleDateString('pl-PL',{weekday:'long',day:'numeric',month:'long'})}
function showV(el){const v=el.parentNode.querySelector('.v');if(v&&el.type==='range')v.textContent=el.value+(el.dataset.u||'')}
function val(el){if(el.type==='checkbox')return el.checked;if(el.type==='range'||el.dataset.n||el.dataset.k.startsWith('rot'))return parseInt(el.value);return el.value}
function setDirty(d){dirty=d;$('#savebar').classList.toggle('show',d&&$('#t-wyglad').classList.contains('on'))}
$$('[data-k]').forEach(el=>el.addEventListener('input',()=>{showV(el);const k=el.dataset.k,v=val(el);S.cfg[k]=v;renderFace();if(['iris','pupil','bg','heart','star','irisSize','pupilSize','blush'].includes(k)){renderMoods();renderStyles();if(k==='iris')renderClocks()}
if(k==='spiFast'){if(!ask(v?'Włączyć szybki tryb ekranów? Panda uruchomi się ponownie. Jeśli obraz będzie zniekształcony, wyłącz go z powrotem.':'Wrócić do zwykłej szybkości? Panda uruchomi się ponownie.')){el.checked=!v;return}post('/api/config',{spiFast:v});toast('Panda uruchamia się ponownie');setTimeout(load,6000);return}
if(k==='autoUpdate'){post('/api/config',{autoUpdate:v,save:true});toast(v?'Automatyczne aktualizacje włączone':'Automatyczne aktualizacje wyłączone');return}
setDirty(true);clearTimeout(tmr);tmr=setTimeout(()=>post('/api/config',{[k]:v}),120)}));
async function save(){const b={save:true};$$('[data-k]').forEach(el=>b[el.dataset.k]=val(el));await post('/api/config',b);setDirty(false);toast('Zapisano')}
async function saveNet(){const b={save:true,mqttHost:$('#n-h').value.trim(),mqttPort:parseInt($('#n-p').value)||1883,mqttUser:$('#n-u').value,baseTopic:$('#n-t').value.trim()||'panda',hostname:$('#n-n').value.trim()||'panda'};
if($('#n-pw').value)b.mqttPass=$('#n-pw').value;if($('#n-pp').value)b.panelPass=$('#n-pp').value;const r=await post('/api/config',b);$('#n-pw').value='';$('#n-pp').value='';
toast(r&&r.restart?'Zapisano. Panda uruchamia się ponownie':'Zapisano');setTimeout(load,2500)}
function look(k){post(`/api/look?k=${k}&s=3`)}
async function checkUpd(){await post('/api/update-check');toast('Sprawdzam aktualizacje');setTimeout(load,4000)}
async function installUpd(){if(!ask('Zainstalować nową wersję? Panda uruchomi się ponownie.'))return;await post('/api/update-install');toast('Aktualizuję');$('#upd').hidden=true}
$$('#dur button').forEach(b=>b.onclick=()=>{$$('#dur button').forEach(x=>x.classList.remove('on'));b.classList.add('on');dur=+b.dataset.s});
$$('#idur button').forEach(b=>b.onclick=()=>{$$('#idur button').forEach(x=>x.classList.remove('on'));b.classList.add('on');idur=+b.dataset.s});
$$('.tabs button').forEach(b=>b.onclick=()=>{$$('.tabs button').forEach(x=>x.classList.remove('on'));b.classList.add('on');$$('.tab').forEach(t=>t.classList.remove('on'));$('#t-'+b.dataset.t).classList.add('on');setDirty(dirty)});
async function load(){try{const r=await fetch('/api/state');S=await r.json();setDirty(false);fillForm();renderFace();renderMoods();renderStyles();renderClocks();renderIcons();renderConn();online(true)}catch(e){online(false);$('#now').textContent='Panda nie odpowiada. Sprawdź, czy jest włączona.'}}
async function poll(){if(!S)return;try{const r=await fetch('/api/state?lite=1');const n=await r.json();S.net=n.net;S.update=n.update;S.fw=n.fw;S.noc=n.noc;S.fps=n.fps;
if(n.mina!==S.mina||n.widoczna!==S.widoczna){S.mina=n.mina;S.widoczna=n.widoczna;renderMoods();renderFace()}
if(!dirty&&n.cfg.style!==S.cfg.style){S.cfg=n.cfg;renderFace();renderMoods();renderStyles();fillForm()}renderConn();online(true)}catch(e){online(false)}}
tick();setInterval(tick,10000);
setInterval(async()=>{if(!$('#t-wyglad').classList.contains('on'))return;try{const r=await fetch('/api/touch');const t=await r.json();$('#tDot').className='dot '+(t.on?(t.touch?'ok':''):'');$('#tVal').textContent=t.on?`${t.raw} / próg ${t.thr}`:'wyłączony'}catch(e){}},500);load();setInterval(poll,4000);
</script></body></html>
)HTML";

static const char UPDATE_HTML[] PROGMEM = R"HTML(<!DOCTYPE html>
<html lang="pl"><head><meta charset="utf-8"><meta name="viewport" content="width=device-width,initial-scale=1">
<meta name="theme-color" content="#0E1A45"><title>Panda – aktualizacja</title>
<style>body{margin:0;min-height:100vh;font:15px/1.5 -apple-system,system-ui,sans-serif;color:#EEF1FA;background:linear-gradient(160deg,#0E1A45,#2A1A5E);display:grid;place-items:center;padding:16px;box-sizing:border-box}
.c{max-width:460px;width:100%;background:rgba(255,255,255,.055);border:1px solid rgba(255,255,255,.1);border-radius:22px;padding:24px}
h2{margin:0 0 6px}p{color:#9DA6C7;margin:0 0 16px}code{font-family:ui-monospace,Menlo,monospace;font-size:13px}
input{width:100%;margin-bottom:14px;color:#EEF1FA}
.b{display:flex;gap:8px}button,a{font:inherit;font-weight:600;padding:10px 16px;border-radius:12px;border:1px solid rgba(255,255,255,.1);background:rgba(255,255,255,.06);color:#EEF1FA;text-decoration:none;cursor:pointer}
button{background:#5AA9FF;border-color:#5AA9FF;color:#06122E}
.bar{height:8px;border-radius:999px;background:rgba(255,255,255,.12);margin-top:18px;overflow:hidden}.bar i{display:block;height:100%;width:0;background:#3DDC84;transition:width .2s}
#m{margin-top:10px;color:#EEF1FA}</style></head><body><div class="c">
<h2>Wgraj firmware</h2>
<p>Wybierz plik <code>firmware.bin</code>. Panda uruchomi się ponownie po wgraniu.</p>
<input type="file" id="f" accept=".bin">
<div class="b"><button onclick="go()">Wgraj</button><a href="/">Wróć do panelu</a></div>
<div class="bar"><i id="p"></i></div><div id="m"></div>
<script>
function go(){const f=document.getElementById('f').files[0];if(!f)return;const x=new XMLHttpRequest();const fd=new FormData();fd.append('firmware',f,f.name);
x.upload.onprogress=e=>{if(e.lengthComputable)document.getElementById('p').style.width=(e.loaded/e.total*100)+'%'};
x.onload=()=>{document.getElementById('m').textContent=x.responseText;if(x.status==200)setTimeout(()=>location.href='/',8000)};
x.onerror=()=>document.getElementById('m').textContent='Nie udało się wysłać pliku. Sprawdź połączenie i spróbuj ponownie.';x.open('POST','/update');x.send(fd)}
</script></div></body></html>)HTML";
