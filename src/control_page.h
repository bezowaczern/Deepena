#pragma once
static const char controlPage[] PROGMEM = R"HTML(<!doctype html>
<html lang="pl"><meta charset="utf-8"><meta name="viewport" content="width=device-width, initial-scale=1">
<title>Deepena · Odbiornik</title>
<style>
*{box-sizing:border-box}body{margin:auto;padding:20px;max-width:760px;background:#101517;color:#fff4dc;font:16px system-ui}
header,footer,.row{display:flex;align-items:center;gap:10px;justify-content:space-between;flex-wrap:wrap}
h1{font-size:23px;margin:6px 0}small,label,footer{font-size:14px;color:#b1c2c6}
section{margin:18px 0;padding:18px;border:1px solid #324043;background:#192225;border-radius:20px}
a,#status,strong,output{color:#57e7cd}a{text-underline-offset:4px}output{font:bold clamp(28px,8vw,60px) monospace;letter-spacing:-.04em}
button,select,input{font:inherit;border:1px solid #465659;color:inherit;background:#253034;border-radius:10px;padding:10px;min-height:46px;min-width:0}
button,select{cursor:pointer}button:hover,select:hover{border-color:#57e7cd}button:disabled,select:disabled,input:disabled{opacity:.55;cursor:default}
.primary,[aria-pressed=true]{background:#57e7cd;color:#102220;font-weight:bold}
.row>*{flex:1}label select,label input{display:block;width:100%;margin-top:5px;color:#fff4dc}
#bar{height:9px;margin:14px 0;background:linear-gradient(to right,#68da88 60%,#ffb554 60%);border-radius:4px}
#text{min-height:24px;overflow-wrap:anywhere;white-space:pre-wrap}#station{overflow-wrap:anywhere}
#notice{color:#ffc476}form,.controls{margin-top:16px}#khz{flex:2;width:100px}#volume{margin-inline:0;accent-color:#57e7cd;padding:0}
@media(max-width:500px){body{padding:10px}section{padding:12px}.row{gap:6px}button,select{padding:8px}}
summary{cursor:pointer;color:#57e7cd;padding:10px 0}
#rdsNav{display:flex;gap:6px;flex-wrap:wrap;margin:10px 0}
#rdsNav button{flex:1;padding:6px;white-space:nowrap;min-height:40px}
#meta{display:grid;grid-template-columns:repeat(auto-fit,minmax(min(100%,180px),1fr));gap:6px}
#meta div,#af span{background:#253034;border-radius:8px;padding:10px;overflow-wrap:anywhere}
#meta small{display:block;margin-bottom:4px}#meta .wide{grid-column:1/-1}
#af{display:grid;grid-template-columns:repeat(auto-fit,minmax(80px,1fr));gap:4px;font:15px monospace}
#rds [hidden]{display:none}
kbd{display:inline-block;background:#253034;border:1px solid #465659;padding:3px 6px;border-radius:5px}
#memSelect{width:100%;font:15px monospace}#memName{width:100%;display:block}
#clock{font-variant-numeric:tabular-nums}#memStatus,#passStatus{color:#ffc476}
#keys{line-height:2;margin:16px 0}
#groups{display:grid;grid-template-columns:repeat(auto-fit,minmax(125px,1fr));gap:5px;font:14px monospace}
#groups span{background:#253034;padding:8px;border-radius:4px;white-space:pre}
#spots{max-height:21rem;overflow:auto;font-variant-numeric:tabular-nums}
#spots div{padding:9px 2px;border-bottom:1px solid #485052;font-size:14px}
#spots strong{display:block;font:600 16px monospace}
.kind1{color:#75ed97}.kind2{color:#ffc476}.kind3{color:#89cbff}
#map{position:relative;overflow:hidden;height:320px;background:#1a3038;cursor:grab;touch-action:none;user-select:none}
#map img,#map b{position:absolute;translate:var(--panX,0px) var(--panY,0px)}
#map img{pointer-events:none}
#map b{cursor:pointer}
#map:active{cursor:grabbing}
#map b{padding:2px 4px;background:#12313a;color:white;font:12px monospace;border-left:4px solid #e64126;transform:translateY(-50%)}
#map a{position:absolute;bottom:0;right:0;color:#153342;background:white;padding:3px;font-size:12px}
#rxCall,#rxGrid{width:9em}#reporter{width:auto}
[hidden]{display:none!important}
#sections{display:grid;grid-template-columns:repeat(4,1fr);gap:6px}
#sections button{padding:8px 4px;font-size:15px}
#sections+section,nav~section{margin-top:10px}
#sections~section label{display:block;margin:10px 0}
#sections~section details+details{border-top:1px solid #324043}
#clock{font-size:14px;color:#b1c2c6}
#battery{display:block;margin:6px 0}
.audio{border-top:1px solid #324043;margin-top:16px;padding-top:12px}
#ftForm label:has(#reporter){display:flex;align-items:center;gap:8px}
#reporter{flex:none;margin:0;min-height:20px}
#rxCall,#rxGrid{width:100%;text-transform:uppercase}
#memSelect{margin-top:6px;font-size:clamp(12px,3.4vw,15px)}#memLabel{display:block;margin-top:6px}
#sections~section small{overflow-wrap:anywhere}
@media(max-width:540px){
  #sections{grid-template-columns:1fr 1fr}
  #memoryPanel .row{display:grid;grid-template-columns:repeat(2,minmax(0,1fr))}
  #memAdd{grid-column:1/-1}
  .row>label{min-width:0}
  #mute{flex:0 1 36%;font-size:14px}
  .row:has(#zone){display:block}
  #map{height:260px}
  .controls:has(#shortcut){display:block}
}
#guideFields{display:grid;grid-template-columns:repeat(auto-fit,minmax(145px,1fr));gap:10px}
#guideRows button{display:block;width:100%;margin-bottom:5px;text-align:left;overflow-wrap:anywhere}
#guideRows small{display:block;margin-top:4px}#guide [hidden]{display:none}
body{overflow-wrap:anywhere}button,input,select,header>*,.row>*{max-width:100%}
button{white-space:normal;overflow-wrap:anywhere}
.row>label{min-width:min(100%,125px)}
#tune input{min-width:min(100%,175px)}
#sections~section select{width:100%}
#guideFields{grid-template-columns:repeat(auto-fit,minmax(min(100%,178px),1fr))}
#systemPanel .row>label{min-width:min(100%,224px)}
#memoryPanel .row label{grid-column:1/-1}
#sections~section input:not([type=checkbox]){width:100%}
@media(max-width:390px){.audio>label{flex-basis:100%!important}#mute{flex:1}
#sections~section .row>label{flex-basis:100%}#sections button{min-width:0}}
</style>
<header><h1>Deepena <small>DP-666</small></h1><a href="/?lang=en">English</a><form style="margin:0" action="/logout" method="post"><button>Wyloguj</button></form><span id="status" role="status">Łączenie…</span></header>
<section>
<header><button id="vfo">VFO A</button><strong id="modeName"></strong><small id="signal"></small></header>
<p><output id="dial">—</output> MHz</p>
<div id="bar"></div><header><strong id="station"></strong><span id="pi"></span><span id="ptyShort"></span></header><div id="text"></div>
<small id="battery"></small>
<header><strong id="clock"></strong><small id="clockSource"></small></header>
<div class="row controls"><button id="down" aria-label="Krok w dół">−</button><button id="step" title="Zmień krok">Krok</button><select id="stepList" aria-label="Krok"></select><button id="up" aria-label="Krok w górę">+</button></div>
<form class="row" id="tune"><input id="khz" required type="number" min="1" max="400000" step="1" placeholder="kHz, np. 14074" aria-label="Częstotliwość w kHz"><button class="primary">Dostrój</button></form>
<div class="row controls"><label>Pasmo<select id="band"></select></label><label>Emisja<select id="mode"></select></label><label>Filtr · kHz<select id="width"></select></label></div>
<label class="row controls">Skróty pasmowe<select id="shortcut" aria-label="Skróty pasmowe"></select></label>
<div class="row audio"><label style="flex:3">Głośność radia · <span id="db"></span><input id="volume" type="range" min="-10" max="10"></label><label>NR<select id="nr"></select></label><button id="mute">Wycisz</button></div>
<div id="notice" role="alert"></div>
</section>
<nav id="sections" aria-label="Panele odbiornika">
<button id="goMemory" aria-controls="memoryPanel">Pamięć</button>
<button id="goDigital" aria-controls="digitalPanel">FT</button>
<button id="goBroadcast" aria-controls="broadcastPanel">Radiofonia</button>
<button id="goSystem" aria-controls="systemPanel">System</button>
</nav>
<section id="memoryPanel">
<header><strong>Pamięć stacji</strong><small id="memCount"></small></header>
<label>Nazwa · do 8 bajtów UTF-8<input id="memName" maxlength="8" placeholder="Automatycznie z PS"></label>
<div class="row controls"><button id="memAdd" class="primary">Zapisz odbieraną stację</button></div>
<label>Pasmo · MHz · emisja · nazwa<select id="memSelect" size="5"></select><small id="memLabel"></small></label>
<div class="row controls"><button id="memTune">Przywołaj</button><button id="memNameBtn">Zmień nazwę</button>
<button id="memReplace">Zastąp bieżącą</button><button id="memDelete">Usuń</button></div>
<div role="status" id="memStatus"></div>
</section>
<section id="digitalPanel" hidden><div id="digital">
<details><summary>I/Q · USB / LSB / SAM</summary>
<p>USB / LSB · 256 odczytów I²C. DSP V102 · 152 par w USB, LSB lub SAM. Czasy DSP są nominalne. AUTO do 17 kHz. FIR podaje granicę pasma audio. FIR FAIL oznacza powrót do zwykłego filtra.</p>
<div class="row"><button id="iqBase">I²C 400 kHz</button><button id="iqFast">I²C 1 MHz</button></div>
<button id="iqDsp">DSP · 152 I/Q</button>
<label>Zakres I/Q<select id="iqWidth"><option value="0">AUTO</option><option value="1">500 Hz</option><option value="2">1000 Hz</option><option value="3">1500 Hz</option><option value="4">2000 Hz</option><option value="5">2500 Hz</option><option value="6">3000 Hz</option><option value="7">6000 Hz</option><option value="8">10000 Hz</option><option value="9">17000 Hz</option></select></label>
<button id="iqWater">Wodospad I/Q</button><p id="iqLive"></p><p id="iqLog" role="status"></p><a id="iqFile" hidden download="deepena-iq.csv">Pobierz CSV</a></details>
<div id="tonePanel" hidden><strong id="toneTitle"></strong>
<p id="toneText" style="white-space:pre-wrap;font-family:monospace"></p><small id="toneStats"></small></div>
<strong>Odbiór FT8 / FT4 / FT2</strong>
<p id="ftStatus"></p>
<div id="spots"></div>
<details id="world"><summary>Mapa stacji · OpenStreetMap</summary>
<p><button id="far">−</button> <button id="near">+</button> <button id="myGrid">Mój lokator</button></p>
<p>Przeciągnij mapę lub kliknij nowy środek. Kółko przybliża pod kursorem.</p>
<p id="mapInfo" aria-live="polite"></p>
<div id="map"></div></details>
<details><summary>Moja stacja i PSK Reporter</summary>
<p>Lokator wystarczy do obliczenia odległości i azymutu.</p>
<form id="ftForm"><label>Znak <input id="rxCall" maxlength="13"></label>
<label>Lokator <input id="rxGrid" maxlength="6"></label>
<p><label><input id="reporter" type="checkbox"> Wyślij nowe spoty, mój znak i lokator do PSK Reporter</label></p>
<button>Zapisz</button> <small id="ftSaved"></small></form></details>
</div></section>
<section id="broadcastPanel" hidden>
<div class="row"><button class="primary" id="guideUpdate">Aktualizuj EiBi + Aoki</button></div>
<small>Radio pobiera oba rozkłady przez Wi-Fi. Aktualizacja zastępuje obecną listę. Nie wyłączaj radia podczas zapisu.</small>
<p id="guideProgress" role="status"></p>
<details id="guide"><summary>Rozkład EiBi + Aoki · nadajniki LW/MW</summary>
<div class="row"><button id="guideDial" disabled>Użyj częstotliwości radia</button><button id="guideNow">Teraz UTC</button><button id="guideClear">Wyczyść filtry</button></div>
<p id="guideInfo" role="status">Otwórz rozkład, by pobrać dane z odbiornika.</p>
<div id="guideFields">
<label>Nadawca lub obiekt<input id="guideName" type="search"></label>
<label>Język lub kod EiBi<input id="guideLang" type="search"></label>
<label>Częstotliwość (kHz)<input id="guideFreq" type="number" min="1" max="30000"></label>
<label>Pasmo<select id="guideBand"><option value="">Wszystkie</option><option>LW</option><option>MW</option><option>SW</option></select></label>
<label>Godzina UTC<input id="guideTime" type="time"></label>
<label>Data UTC<input id="guideDate" type="date"></label>
<label>Dzień UTC<select id="guideDay"><option value="">Dowolny</option><option value="0">Poniedziałek</option><option value="1">Wtorek</option><option value="2">Środa</option><option value="3">Czwartek</option><option value="4">Piątek</option><option value="5">Sobota</option><option value="6">Niedziela</option></select></label>
<label>Źródło<select id="guideSource"><option value="">Wszystkie</option><option value="3">EiBi + Aoki</option><option value="1">EiBi</option><option value="2">Aoki</option><option value="4">Obiekty LW/MW</option></select></label>
</div>
<p id="guideCount" aria-live="polite"></p><div id="guideRows"></div>
<div class="row"><button id="guidePrev">← Poprzednie</button><button id="guideNext">Następne →</button></div>
<small>Wykaz obiektów bez godzin emisji zniknie po ustawieniu filtrów czasu. Dane z tabel aktywnych nadajników, autorzy Wikipedii · <a href="https://en.wikipedia.org/wiki/List_of_longwave_radio_broadcasters">LW</a> · <a href="https://en.wikipedia.org/wiki/List_of_European_medium_wave_transmitters">MW</a> · <a href="https://creativecommons.org/licenses/by-sa/4.0/">CC BY-SA 4.0</a>.</small>
</details>

<label class="row controls">Region<select id="ptyRegion"></select></label>
<p id="rdsHint">Wybierz FM/OIRT, aby wyświetlić dane RDS.</p>
<details id="rds" hidden><summary>Zaawansowany RDS</summary>
<nav id="rdsNav" aria-label="Strony RDS">
<button id="page0">Stacja</button><button id="page1">AF</button>
<button id="page2">MPX</button><button id="page3">0A–3B</button><button id="page4">4A–7B</button>
<button id="page5">8A–11B</button><button id="page6">12A–15B</button>
</nav>
<p id="sync"></p><div id="overview"><p id="pty"></p><div id="meta"></div></div>
<div id="afPage" hidden><p id="afTitle"></p><div id="af"></div></div><div id="mpxPage" hidden>
<svg viewBox="0 0 640 205" role="img" aria-label="Widmo MPX od 0 do 75 kHz, skala od −70 do 0 dBFS" style="width:100%;background:#10232d">
<path stroke="#324854" d="M30 10H630M30 90H630M30 170H630"/>
<path id="mpxBars" stroke="#57e7cd" stroke-width="3"/>
<path stroke="#ffca71" stroke-dasharray="4 4" d="M182 10V170M334 10V170M486 10V170"/>
<g fill="#e7f2ef" font-size="14" text-anchor="middle">
<text x="15" y="16">0</text><text x="15" y="94">−35</text><text x="15" y="173">−70</text>
<text x="52" y="193">dBFS</text><text x="182" y="193">19 · pilot</text>
<text x="334" y="193">38 · L−R</text><text x="486" y="193">57 · RDS</text><text x="600" y="193">75 kHz</text>
</g></svg><small id="mpxStatus"></small></div><div id="groups" hidden></div></details>
</section>
<section id="systemPanel" hidden>
<details><summary>Ustawienia zegara</summary>
<div class="row"><label>Strefa standardowa<select id="zone"></select></label><label>Czas letni<select id="dst"></select></label></div>
<label>Czas nadawany w RDS<select id="localCT"></select></label>
<button id="syncCT">Synchronizuj z następną ramką CT</button>
</details>
<details><summary>Hasło panelu WWW</summary>
<p id="passInfo"></p><p>HTTP nie szyfruje formularza. Użyj zaufanej sieci i osobnego hasła do radia. Reset w MENU → System → Wi-Fi / WWW.</p>
<form id="passForm">
<input type="hidden" name="username" autocomplete="username" value="deepena">
<label>Nowe hasło (8–63 znaki ASCII)<input type="password" id="pass1" required minlength="8" maxlength="63" autocomplete="new-password"></label>
<label>Powtórz hasło<input type="password" id="pass2" required maxlength="63" autocomplete="new-password"></label>
<button>Zapisz hasło</button></form><p id="passStatus" role="status"></p></details>
<details id="keys"><summary>Skróty klawiszowe</summary>
<kbd>←</kbd> <kbd>→</kbd> strojenie · <kbd>↑</kbd> <kbd>↓</kbd> głośność · <kbd>M</kbd> wyciszenie<br>
<kbd>F</kbd> częstotliwość · <kbd>S</kbd> krok · <kbd>V</kbd> VFO · <kbd>B</kbd> pasmo · <kbd>D</kbd> emisja · <kbd>W</kbd> filtr<br>
<kbd>R</kbd> RDS · <kbd>[</kbd> <kbd>]</kbd> strony RDS · <kbd>?</kbd> pomoc · <kbd>Esc</kbd> wyjście z pola
</details>
</section>
<footer><span>Dominika SQ5NO</span><a href="/logbook">Dziennik</a><a href="/debug">Diagnostyka</a></footer>
<script>
const el=id=>document.getElementById(id);
let radio, pending=false, polling=false, serial=0;
const sections=['Memory','Digital','Broadcast','System'];
let activeSection='Memory';
function selectSection(name){
  activeSection=name;
  for(const item of sections){
    const button=el('go'+item);
    button.setAttribute('aria-pressed',String(item===name));
    el(item.toLowerCase()+'Panel').hidden=item!==name;
  }
  el('digital').open=name==='Digital';
  if(name==='Digital'){
    el('spots').scrollTop=el('spots').scrollHeight;
    drawMap();
  }
  if(name==='Broadcast'&&!el('rds').hidden)el('rds').open=true;
}
for(const name of sections)el('go'+name).onclick=()=>selectSection(name);
function options(id,items,current) {
  const box=el(id), key=JSON.stringify(items);
  if(box.dataset.key!==key){
    box.replaceChildren(...items.map(([v,name])=>new Option(name,v)));
    box.dataset.key=key;
  }
  box.value=current;
  box.disabled=!!radio.busy||items.length<2;
}
function disable(on) {
  document.querySelectorAll('button:not(nav button):not(header form button),input,select').forEach(e=>e.disabled=on);
}
let page=0;
function showRds(s) {
  const overview=page===0, af=page===1;
  for(let i=0;i<7;i++)el('page'+i).setAttribute('aria-pressed',String(i===page));
  el('overview').hidden=!overview;
  el('afPage').hidden=!af;
  el('mpxPage').hidden=page!==2;
  el('groups').hidden=page<3;
  el('sync').textContent=(s.ptyRegion?'RBDS US':'RDS EU')+' · '+(s.sync?'Synchronizacja':'Brak synchronizacji')+' · Rx '+s.total+' · '+(page+1)+'/7';
  if(overview) {
    el('pty').textContent='PTY'+(s.ptyCode==null?'':' '+s.ptyCode)+' · '+s.pty+(s.ptyn?' / '+s.ptyn:'');
    const data=[['PI',s.pi],['PS',s.station],['Długi PS',s.longPs],
      ['RadioText',s.detail,true],['RT+',s.rtPlus,true],['eRT',s.ert,true],
      ['Flagi',s.flags,true],['CT',s.ct],['PIN programu',s.programmePin],
      ['ECC',s.ecc],['LIC',s.lic],['AID',s.aid]];
    if(s.ptyRegion)data.push(['Znak stacji',s.call],['Stan',s.state]);
    data.push(['Dewiacja / odniesienie',(s.peakKHz==null?'—':s.peakKHz.toFixed(1))+' / '+s.referenceKHz+' kHz'],
      ['Deemfaza',(s.ptyRegion?75:50)+' µs']);
    el('meta').replaceChildren(...data.map(([name,value,wide])=>{
      const cell=document.createElement('div'), label=document.createElement('small');
      label.textContent=name;
      if(wide)cell.className='wide';
      cell.replaceChildren(label,(value||'').trim()||'—');
      return cell;
    }));
  } else if(af) {
    el('afTitle').textContent=s.af.length?'Częstotliwości AF w MHz · '+s.af.length:'Brak częstotliwości AF';
    el('af').replaceChildren(...s.af.map(f=>{
      const cell=document.createElement('span');
      cell.textContent=(f/100).toFixed(2);
      return cell;
    }));
  } else if(page===2) {
    const values=Array.isArray(s.mpx)?s.mpx:[];
    el('mpxBars').setAttribute('d',values.map((v,i)=>'M'+(30+i*4)+' 170V'+(170-v*160/70)).join(''));
    el('mpxStatus').textContent=values.length?'MPX · 0–75 kHz':s.mpx?'Brak próbek MPX':'Oczekiwanie na próbki…';
  } else {
    const start=(page-3)*8;
    el('groups').replaceChildren(...s.groups.slice(start,start+8).map((n,j)=>{
      const cell=document.createElement('span'), i=start+j;
      cell.textContent=(Math.floor(i/2)+(i%2?'B':'A')).padEnd(4)+n;
      return cell;
    }));
  }
}
function selectPage(n) {
  if(!radio || !Array.isArray(radio.groups))return;
  page=(n+7)%7;
  showRds(radio);
}
for(let i=0;i<7;i++)el('page'+i).onclick=()=>selectPage(i);
let stations=[], revision;
const zones=Array.from({length:105},(_,i)=>{
  const q=i-48,abs=Math.abs(q);
  return [q,'UTC'+(q<0?'−':'+')+String(Math.floor(abs/4)).padStart(2,'0')+':'+String(abs%4*15).padStart(2,'0')];
});
function stationPanel(s) {
  const box=el('memSelect');
  if(Array.isArray(s.stations)) {
    const current=Number(box.value);
    stations=s.stations;
    revision=s.memRev;
    box.replaceChildren(...stations.map(([id,label])=>new Option(label,id)));
    if(stations.length)box.value=stations.some(r=>r[0]===current)?current:stations[0][0];
  }
  if(el('memLabel'))el('memLabel').textContent=box.selectedOptions?.[0]?.textContent||'';
  el('memCount').textContent=stations.length+' / 99';
  el('memAdd').disabled=!!s.busy||stations.length>=99;
  for(const id of ['memTune','memDelete','memNameBtn','memReplace','memSelect'])
    el(id).disabled=!!s.busy||!stations.length;
}
el('memSelect').onchange=()=>{if(el('memLabel'))el('memLabel').textContent=el('memSelect').selectedOptions[0]?.textContent||''};
function clockPanel(s) {
  el('clock').textContent=s.utc+' UTC · '+s.local+' LOC';
  el('clockSource').textContent=s.clockSource;
  options('zone',zones,s.zone);
  options('dst',[[0,'Wyłączony'],[1,'Europa'],[2,'USA'],[3,'Przesunięcie z RDS']],s.dst);
  options('localCT',[[0,'UTC (standard)'],[1,'Lokalny (błędna ramka CT)']],s.localCT);
  el('syncCT').disabled=!!s.busy||!Array.isArray(s.groups);
  el('passInfo').textContent=s.savedPassword?'Stałe hasło jest aktywne.':'Logowanie kodem PIN z radia.';
}
let spots=[],ftRev,zoom=1,cx=.5,cy=.4,profile,drag,home;
const mapView=el('map');
const wrapX=x=>x-Math.floor(x);
const clampY=y=>Math.max(0,Math.min(1,y));
function point(lat,lon){
  return [(lon+180)/360,(1-Math.asinh(Math.tan(Math.max(-85,Math.min(85,lat))*Math.PI/180))/Math.PI)/2];
}
function moveCenter(x,y){cx=wrapX(x);cy=clampY(y);drawMap()}
function scaleMap(delta,x=0,y=0){
  const next=Math.max(1,Math.min(12,zoom+delta));
  if(next===zoom)return;
  const scale=(2**(-zoom)-2**(-next))/256;
  zoom=next;
  moveCenter(cx+x*scale,cy+y*scale);
}
function drawMap(){
  const map=el('map');
  if(!el('digital').open||!el('world').open||!map.clientWidth)return;
  const n=2**zoom,size=n*256,x0=cx*size-map.clientWidth/2,y0=cy*size-map.clientHeight/2;
  const items=[];
  function place(node,x,y){
    node.style.left=Math.round(x-x0)+'px';node.style.top=Math.round(y-y0)+'px';
    items.push(node);
  }
  for(let y=Math.max(0,Math.floor(y0/256));y<n&&y*256<y0+map.clientHeight;y++)
    for(let x=Math.floor(x0/256);x*256<x0+map.clientWidth;x++){
      const img=document.createElement('img');
      img.alt='';
      img.src='https://tile.openstreetmap.org/'+zoom+'/'+((x%n+n)%n)+'/'+y+'.png';
      place(img,x*256,y*256);
    }
  const markers=new Map();
  for(const [,info,geo,,,lat,lon,call] of spots){
    if(!call)continue;
    const id=lat+','+lon;
    if(!markers.has(id))markers.set(id,{pos:point(lat,lon),calls:new Map()});
    markers.get(id).calls.set(call,call+' · '+geo+' · '+info);
  }
  if(home)markers.set('me',{pos:home,calls:new Map([['RX','Mój lokator']])});
  for(const [id,{pos,calls}] of markers){
    let x=pos[0]*size,y=pos[1]*size;
    x+=Math.ceil((x0-x)/size)*size;
    for(;x<x0+map.clientWidth;x+=size){
      const pin=document.createElement('b');
      pin.textContent=[...calls.keys()].join(' / ');
      pin.title=[...calls.values()].join(' | ');
      if(id==='me')pin.style.background='#006350';
      place(pin,x,y);
    }
  }
  const link=document.createElement('a');
  link.href='https://www.openstreetmap.org/copyright';
  link.textContent='© OpenStreetMap contributors';link.target='_blank';link.rel='noopener';
  map.replaceChildren(...items,link);
}

el('world').ontoggle=drawMap;
el('far').onclick=()=>scaleMap(-1);
el('near').onclick=()=>scaleMap(1);
el('myGrid').onclick=()=>{if(home)moveCenter(...home)};
let wheelAt=-Infinity;
mapView.onwheel=e=>{
  e.preventDefault();
  if(!e.deltaY||e.timeStamp-wheelAt<100)return;
  wheelAt=e.timeStamp;
  const r=mapView.getBoundingClientRect();
  scaleMap(e.deltaY<0?1:-1,e.clientX-r.left-r.width/2,e.clientY-r.top-r.height/2);
};
mapView.onpointerdown=e=>{
  if(e.button!==0||drag||e.target.tagName==='A')return;
  drag={id:e.pointerId,x:e.clientX,y:e.clientY,title:e.target.title};
  mapView.setPointerCapture(e.pointerId);
};
mapView.onpointermove=e=>{
  if(!drag||drag.id!==e.pointerId)return;
  mapView.style.setProperty('--panX',(e.clientX-drag.x)+'px');
  mapView.style.setProperty('--panY',(e.clientY-drag.y)+'px');
};
mapView.onpointerup=mapView.onpointercancel=mapView.onlostpointercapture=e=>{
  if(!drag||drag.id!==e.pointerId)return;
  const old=drag;
  drag=null;
  mapView.style.removeProperty('--panX');mapView.style.removeProperty('--panY');
  if(e.type!=='pointerup')return;
  const r=mapView.getBoundingClientRect(),size=256*2**zoom;
  let dx=old.x-e.clientX,dy=old.y-e.clientY;
  if(Math.hypot(dx,dy)<5){
    dx=e.clientX-r.left-r.width/2;dy=e.clientY-r.top-r.height/2;
    el('mapInfo').textContent=old.title||'';
  }
  moveCenter(cx+dx/size,cy+dy/size);
};
if(typeof ResizeObserver!=='undefined')new ResizeObserver(drawMap).observe(mapView);
el('ftForm').onsubmit=async e=>{
  e.preventDefault();
  const ok=await request('reporter',Number(el('reporter').checked),{call:el('rxCall').value,grid:el('rxGrid').value});
  el('ftSaved').textContent=ok?'Zapisano':'Sprawdź znak i lokator';
};
function ftPanel(s){
  el('tonePanel').hidden=!Array.isArray(s.decoded);
  if(!el('tonePanel').hidden){
    el('toneTitle').textContent=s.mode;
    el('toneText').textContent=s.decoded.filter(Boolean).join('\n')||'Oczekiwanie na tekst…';
    el('toneStats').textContent=s.iqStats;
  }
  if(s.ftRev==null)return;
  const saved=[s.rxGrid,s.rxCall,s.reporter].join(':');
  if(profile!==saved){
    home=s.rxPos?point(...s.rxPos):null;
    if(!profile&&home)[cx,cy]=home;
    el('rxGrid').value=s.rxGrid;el('rxCall').value=s.rxCall;
    el('reporter').checked=!!s.reporter;profile=saved;
  }
  el('ftStatus').textContent=(s.ftStatus||'Wybierz FT8, FT4 lub FT2 w polu Emisja')+' · UTC / SNR (dB) / DT (s) / audio (Hz) · SNR i DT szacowane';
  if(!Array.isArray(s.spots))return;
  ftRev=s.ftRev;spots=s.spots;
  el('mapInfo').textContent='';
  el('spots').replaceChildren(...spots.map(([message,info,geo,kind,hz])=>{
    const row=document.createElement('div'),title=document.createElement('strong'),meta=document.createElement('span');
    title.textContent=message;title.className='kind'+kind;
    meta.textContent=info+' · '+(hz/1e6).toFixed(6)+' MHz · '+geo;
    row.replaceChildren(title,meta);return row;
  }));
  el('spots').scrollTop=el('spots').scrollHeight;
  drawMap();
}
function display(s) {
  if(!radio && !el('goMemory').dataset.ready){
    el('goMemory').dataset.ready='1';
    selectSection(/^FT[842]$/.test(s.mode)?'Digital':'Memory');
  }
  el('battery').textContent=s.batteryMv?
    (s.batteryStale?'~':'')+s.batteryPct+'% · '+(s.batteryMv/1000).toFixed(2)+' V'+
    (s.batteryRising?' · napięcie rośnie':'')+' · '+(s.batteryStale?'ostatni odczyt':'pomiar')+' '+s.batteryAge+' s temu':
    'Brak pomiaru baterii';
  ftPanel(s);
  radio=s;
  disable(!!s.busy);
  el('iqDsp').disabled=!!s.busy||!!s.offline||!s.iqDsp;
  el('iqWidth').disabled=!!s.busy;
  for(const opt of el('iqWidth').options||[])if(Number(opt.value)>6)opt.disabled=!s.iqDsp;
  if(document.activeElement!==el('iqWidth'))el('iqWidth').value=String(s.iqWidth||0);
  el('iqWater').disabled=!!s.busy||(!s.iqCan&&!s.water);
  el('iqWater').textContent=s.water?'Wyłącz wodospad':'Włącz wodospad I/Q';
  el('iqLive').textContent=s.iqLive||'';
  el('iqBase').disabled=el('iqFast').disabled=!!(s.busy||s.offline||!['USB','LSB'].includes(s.mode));
  el('myGrid').disabled=!home;
  stationPanel(s);
  clockPanel(s);
  el('status').textContent=s.offline?'TEF offline · sprawdź baterię':s.busy?'Tylko podgląd':'Połączono';
  el('guideDial').disabled=!(s.hz>=1000 && s.hz<=30000000);
  el('guideDial').textContent=el('guideDial').disabled?'Dostrój LW/MW/KF':'Użyj '+Math.round(s.hz/1000)+' kHz';
  el('dial').textContent=(s.hz/1e6).toFixed(5);
  el('signal').textContent=(s.signal/10).toFixed(1)+' dBµV';
  const percent=(s.signal/10-(s.hz<3e7?34:14)+54)*100/90;
  el('bar').style.clipPath='inset(0 '+Math.max(0,Math.min(100,100-percent))+'% 0 0)';
  el('station').textContent=s.station;
  el('station').className=/^FT[842]$/.test(s.mode) && spots.length && spots[spots.length-1][0]===s.station?'kind'+spots[spots.length-1][3]:'';
  const rds=Array.isArray(s.groups);
  el('rdsHint').hidden=rds;
  if(rds && el('rds').hidden && activeSection==='Broadcast')el('rds').open=true;
  el('rds').hidden=!rds;
  el('pi').textContent=rds?'PI '+s.pi:'';
  el('ptyShort').textContent=rds?s.ptyShort:'';
  options('nr',s.mode==='WFM'?[[0,'WFM — wył.']]:[[0,'Wył.'],...Array.from({length:9},(_,i)=>[i+1,String(i+1)])],s.mode==='WFM'?0:s.nr||0);
  options('ptyRegion',[[0,'EU · RDS · 50 µs · 9 kHz'],[1,'US · RBDS · 75 µs · 10 kHz']],s.ptyRegion);
  if(rds)showRds(s);
  else {page=0;el('rds').open=false;}
  el('text').textContent=s.detail;
  el('modeName').textContent=s.mode;
  el('vfo').textContent='VFO '+(s.vfo?'B':'A');
  el('step').textContent=s.step;
  if(s.steps)options('stepList',s.steps.map((v,i)=>[i,v]),s.stepIndex);
  options('band',s.bands,s.band);
  options('shortcut',[[0,'Wybierz pasmo'],...s.shortcuts.map(([k,label])=>[k,label+' · '+k+' kHz'])],0);
  const modes=s.modes.length?s.modes:[[0,s.mode]];
  options('mode',modes,(modes.find(m=>m[1]===s.mode)||modes[0])[0]);
  options('width',s.widths.length?s.widths.map((v,i)=>[i,v]):[[0,'Auto']],s.widths.length?s.width:0);
  if(document.activeElement!==el('volume')) el('volume').value=s.volume;
  el('db').textContent=s.volume+' dB';
  el('mute').setAttribute('aria-pressed',String(!!s.mute));
  el('mute').textContent=s.mute?'Włącz dźwięk':'Wycisz';
}
async function captureIQ(fast,dsp=false){
  if(pending||guideBusy||!radio||radio.busy)return;
  const log=el('iqLog'), link=el('iqFile');
  if(link.href){URL.revokeObjectURL(link.href);link.removeAttribute('href');}
  link.hidden=true;
  const ctrl=new AbortController(),timeout=setTimeout(()=>ctrl.abort(),6000);
  ++serial;pending=true;disable(true);log.textContent='I/Q…';
  try{
    const body=new URLSearchParams({token:radio.token,dsp:dsp?'1':'0',fast:fast?'1':'0'});
    const response=await fetch('/api/iq',{method:'POST',body,signal:ctrl.signal,cache:'no-store'});
    if(response.status===403){location.replace('/');return;}
    const csv=await response.text();
    if(!response.ok){log.textContent='I/Q · '+response.status+' · '+csv.slice(0,64);return;}
    if(!csv.startsWith('dial_hz,t_us,')||csv.trim().split('\n').length!==(dsp?153:257))throw Error();
    link.download=dsp?'deepena-dsp152.csv':'deepena-iq.csv';
    link.href=URL.createObjectURL(new Blob([csv],{type:'text/csv'}));
    link.hidden=false;
    log.textContent=response.headers.get('X-IQ');
  }catch(e){log.textContent='Niepełna odpowiedź radia.';}
  finally{clearTimeout(timeout);pending=false;request();}
}
el('iqWidth').onchange=e=>request('iqWidth',Number(e.target.value));
el('iqWater').onclick=()=>request('iqWater',radio.water?0:1);
el('iqDsp').onclick=()=>captureIQ(true,true);
el('iqBase').onclick=()=>captureIQ(false);
el('iqFast').onclick=()=>captureIQ(true);
async function request(action,value=0,extra={}) {
  if(guideBusy||pending||(!action&&polling)||action&&(!radio||radio.busy))return;
  if(!action)polling=true;
  const id=++serial;
  const controller=new AbortController();
  const timer=setTimeout(()=>controller.abort(),5000);
  if(action){
    pending=true;
    disable(true);
    el('notice').textContent='';
  }
  try{
    const opts={signal:controller.signal,cache:'no-store'};
    if(action) {
      const body=new URLSearchParams({action,value,token:radio.token,...extra});
      if(revision!=null)body.set('rev',revision);
      Object.assign(opts,{method:'POST',body});
    }
    let path=revision==null?'/api/state':'/api/state?rev='+revision;
    if(ftRev!=null){
      path+=(path.includes('?')?'&':'?')+'ftRev='+ftRev;
      if(action)opts.body.set('ftRev',ftRev);
    }
    if(!action && page===2 && activeSection==='Broadcast' && el('rds').open && !el('rds').hidden)
      path+=(path.includes('?')?'&':'?')+'mpx=1';
    const result=await fetch(action?'/api/control':path,opts);
    if(result.status===403){location.replace('/');return}
    if(id!==serial)return;
    if(result.status===409)el('notice').textContent='Sprawdź zakres, aktywne pasma i tryb odbiornika.';
    else if(!result.ok)throw Error();
    const data=await result.json();
    if(id===serial)display(data);
    return result.ok;
  }catch(e){
    if(id===serial){radio=null;disable(true);el('status').textContent='Brak połączenia';}
  }finally{clearTimeout(timer);if(action)pending=false;else polling=false;}
}
for(const id of ['zone','dst','localCT'])el(id).onchange=e=>request(id,Number(e.target.value));
el('syncCT').onclick=()=>request('syncCT');
for(const action of ['memAdd','memName','memTune','memReplace','memDelete']) {
  el(action==='memName'?'memNameBtn':action).onclick=async()=>{
    if(!radio||radio.busy||pending)return;
    const slot=action==='memAdd'?0:Number(el('memSelect').value);
    const station=stations.find(r=>r[0]===slot);
    if(action!=='memAdd'&&!station)return;
    let name=action==='memAdd'||action==='memReplace'?el('memName').value.trim():'';
    if(action==='memName') {
      name=prompt('Nazwa stacji (do 8 bajtów UTF-8)',station[2]);
      if(name==null)return;
    }
    const msg=el('memStatus');
    if(new TextEncoder().encode(name).length>8) {msg.textContent='Nazwa przekracza 8 bajtów.';return;}
    if((action==='memReplace'||action==='memDelete')&&!confirm((action==='memDelete'?'Usunąć ':'Zastąpić ')+station[1]+'?'))return;
    const ok=await request(action,slot,{name,rev:revision});
    msg.textContent=ok?'Gotowe':'Nie udało się. Sprawdź listę i stan radia.';
    if(ok&&(action==='memAdd'||action==='memReplace'))el('memName').value='';
  };
}
el('passForm').onsubmit=async e=>{
  e.preventDefault();
  const pass=el('pass1').value, msg=el('passStatus');
  if(!/^[ -~]{8,63}$/.test(pass)||pass!==el('pass2').value) {
    msg.textContent='Wpisz dwukrotnie takie samo hasło ASCII (8–63 znaki).';return;
  }
  const ok=await request('password',0,{password:pass});
  el('pass1').value=el('pass2').value='';
  if(ok && typeof location!=='undefined')location.replace('/');
  msg.textContent=ok?'Zapisano. Zaloguj się ponownie jako deepena.':'Nie zapisano hasła.';
};
el('shortcut').onchange=e=>{if(Number(e.target.value))request('tune',Number(e.target.value))};
el('tune').onsubmit=e=>{e.preventDefault();request('tune',Number(el('khz').value))};
for(const id of ['band','mode','width','volume','nr','ptyRegion'])el(id).onchange=e=>request(id,Number(e.target.value));
el('volume').oninput=e=>el('db').textContent=e.target.value+' dB';
el('mute').onclick=()=>request('mute',1-radio.mute);
el('up').onclick=()=>request('move',1);
el('down').onclick=()=>request('move',-1);
el('stepList').onchange=e=>request('stepSet',Number(e.target.value));
for(const id of ['step','vfo'])el(id).onclick=()=>request(id);
document.onkeydown=e=>{
  if(e.defaultPrevented||e.isComposing||e.altKey||e.ctrlKey||e.metaKey)return;
  const target=e.target, key=e.key.toLowerCase();
  if(target.isContentEditable||/^(INPUT|SELECT|TEXTAREA)$/.test(target.tagName)) {
    if(key==='escape')target.blur();
    return;
  }
  if(key==='?') {
    if(!e.repeat){
      const on=activeSection!=='System'||!el('keys').open;
      selectSection('System');el('keys').open=on;
      if(on)el('keys').scrollIntoView?.({block:'nearest'});
    }
    return;
  }
  if(!radio)return;
  if(key==='r'&&!el('rds').hidden) {
    if(!e.repeat){
      const on=activeSection!=='Broadcast'||!el('rds').open;
      selectSection('Broadcast');el('rds').open=on;
      if(on)el('rds').scrollIntoView?.({block:'nearest'});
    }
    return;
  }
  if(activeSection==='Broadcast'&&el('rds').open&&(key==='['||key===']')) {
    selectPage(page+(key==='['?-1:1));
    return;
  }
  if(radio.busy||pending||e.shiftKey)return;
  const arrows=key==='arrowleft'||key==='arrowright'||key==='arrowup'||key==='arrowdown';
  if(e.repeat&&!arrows)return;
  const focus={f:'khz',b:'band',d:'mode',w:'width'}[key];
  if(focus) {
    if(el(focus).disabled)return;
    el(focus).focus();
    if(key==='f')el(focus).select();
  } else if(key==='arrowup'||key==='arrowdown') {
    const volume=radio.volume+(key==='arrowup'?1:-1);
    if(volume>=-10&&volume<=10)request('volume',volume);
  } else {
    const id={arrowleft:'down',arrowright:'up',s:'step',m:'mute',v:'vfo'}[key];
    if(!id)return;
    el(id).onclick();
  }
  e.preventDefault();
};
selectSection('Memory');
// Guide format matches the little-endian packed records in eibi.cpp.
const guideDays=['Pn','Wt','Śr','Cz','Pt','So','Nd'];
const guideKeys=['Name','Lang','Freq','Band','Time','Date','Day','Source'];
let broadcasts=[],sites=[],guidePage=0,guideTotal=0,guideBusy=false,guideSeason='',guideUpdated='',languages=new Map();
const norm=s=>s.toLowerCase().normalize('NFD').replace(/[\u0300-\u036f]/g,'').replace(/ł/g,'l');
const langName=s=>languages.get(s)||s;
function readGuide(buffer){
  const v=new DataView(buffer),t=v.byteLength-58,bytes=new Uint8Array(buffer);
  const u16=i=>v.getUint16(i,true),u32=i=>v.getUint32(i,true);
  function str(pos,max){
    const len=bytes.subarray(pos,pos+max).indexOf(0);
    if(len<0)throw Error('Niepoprawny tekst w rozkładzie');
    return new TextDecoder().decode(bytes.subarray(pos,pos+len));
  }
  const compact=bytes[t+4]===2,size=compact?10:11;
  if(t<11||u32(t)!==0x49424945||(!compact&&bytes[t+4]!==1)||u32(t+14)*size>t)throw Error('Niepoprawny rozkład');
  const tables=[0,1,2].map(j=>{
    const start=u32(t+18+4*j);
    return Array.from({length:u16(t+6+j*2)},(_,i)=>str(start+u16(start+2*i),256));
  });
  const result=[];
  for(let i=0;i<u32(t+14);i++){
    const p=i*size,k=u16(p+2),w=u32(p+4);
    result.push({freq:u16(p)&32767,name:tables[0][k&2047],rule:k>>>11,start:w&2047,end:w>>>11&2047,
      days:w>>>22&127,itu:tables[1][bytes[p+8]],lang:tables[2][bytes[p+9]+((w>>>29)&(compact?3:7))*256],src:compact?(u16(p)>>>15)|((w>>>31)<<1):1});
  }
  guideSeason=str(t+34,8);guideUpdated=str(t+42,16);
  return result;
}
function guideMatch(r,minute,date,day){
  if(r.src===4)return minute<0&&!date&&day<0;
  if(date&&day>=0&&(date.getUTCDay()+6)%7!==day)return false;
  const night=r.start>r.end;
  if(minute>=0&&(night?minute<r.start&&minute>=r.end:minute<r.start||minute>=r.end))return false;
  for(let prev=0;prev<2;prev++){
    if(prev&&(!night||!r.end||minute>=r.end))continue;
    if(!prev&&night&&minute>=0&&minute<r.start)continue;
    const d=date&&new Date(+date-86400000*prev);
    if(d&&/^[AB]\d\d$/.test(guideSeason)){
      const y=2000+Number(guideSeason.slice(1)),a=guideSeason[0]==='A';
      const last=(year,m)=>{const u=new Date(Date.UTC(year,m,31));return +u-u.getUTCDay()*86400000};
      if(d<last(y,a?2:9)||d>=last(a?y:y+1,a?9:2))continue;
    }
    const wd=d?(d.getUTCDay()+6)%7:day<0?-1:(day+7-prev)%7;
    if(r.rule&&r.rule<=12){
      if(!d||(d.getUTCMonth()+1===r.rule&&d.getUTCDate()===r.days))return true;
    }else if((wd<0||r.days&(1<<wd))&&(!d||!r.rule||13+Math.floor((d.getUTCDate()-1)/7)===r.rule))return true;
  }
  return false;
}
function guideClock(n){return String(Math.floor(n/60)).padStart(2,'0')+':'+String(n%60).padStart(2,'0')}
let guideResults=[];
const guideNames=new WeakMap(),guideLanguages=new WeakMap();
function guideText(cache,row){
  if(!cache.has(row)) cache.set(row,norm(cache===guideNames?row.name+' '+(row.site||''):langName(row.lang)+' '+row.lang));
  return cache.get(row);
}
function guideRender(){
  const [name,lang,freq,band,time,date,day,source]=guideKeys.map(k=>el('guide'+k).value||'');
  const minute=time?Number(time.slice(0,2))*60+Number(time.slice(3,5)):-1;
  const d=date?new Date(date+'T00:00:00Z'):null;
  const a=norm(name.trim()),b=norm(lang.trim());
  const rows=[...broadcasts,...sites].filter(r=>
    (!source||r.src&Number(source))&&(!freq||r.freq===Number(freq))&&
    (!band||band===(r.freq<520?'LW':r.freq<1800?'MW':'SW'))&&
    (!a||guideText(guideNames,r).includes(a))&&
    (!b||guideText(guideLanguages,r).includes(b))&&
    guideMatch(r,minute,d,day===''?-1:Number(day)));
  rows.sort((a,b)=>a.freq-b.freq||(a.start||0)-(b.start||0)||a.name.localeCompare(b.name));
  guideResults=rows;
  guideTotal=Math.ceil(rows.length/20);
  guideShowPage(0);
}
function guideShowPage(page){
  const rows=guideResults;
  guidePage=Math.max(0,Math.min(page,guideTotal-1));
  el('guideCount').textContent=rows.length+ ' wyników · strona '+(guideTotal?guidePage+1:0)+' / '+guideTotal+(rows.length?' · wybierz stację, aby dostroić AM':'');
  el('guidePrev').hidden=!guidePage;el('guideNext').hidden=guidePage+1>=guideTotal;
  el('guideRows').replaceChildren(...rows.slice(guidePage*20,guidePage*20+20).map(r=>{
    const button=document.createElement('button'),title=document.createElement('strong'),meta=document.createElement('small');
    title.textContent=r.freq+' kHz · '+r.name;
    let days=r.rule&&r.rule<=12?r.days+'.'+r.rule:(r.rule>12?(r.rule-12)+'. ':'')+(r.days===127?'codziennie':guideDays.filter((_,i)=>r.days&(1<<i)).join(' '));
    meta.textContent=[r.src===4?r.site:guideClock(r.start)+'–'+guideClock(r.end)+' UTC · '+days,langName(r.lang),r.itu,['','EiBi','Aoki','EiBi + Aoki','LW/MW'][r.src]].filter(Boolean).join(' · ');
    button.replaceChildren(title,meta);
    button.onclick=()=>request('broadcastTune',r.freq);
    return button;
  }));
}
async function guideLoad(){
  if(guideBusy)return;
  guideBusy=true;
  el('guideInfo').textContent='Odczytuję rozkład…';
  try{
    const get=async path=>{const r=await fetch('/api/'+path,{cache:'no-store'});if(!r.ok)throw Error();return r.text()};
    sites=(await get('am')).trimEnd().split('\n').map(line=>{
      const [f,name,site,lang='']=line.split('\t');return {freq:Number(f),name,site,lang,src:4};
    });
    languages=new Map((await get('languages')).trim().split('\n').map(s=>s.split('\t')));
    const r=await fetch('/api/eibi',{cache:'no-store'});
    if(!r.ok&&r.status!==404)throw Error();
    const file=r.ok?await r.arrayBuffer():null;
    broadcasts=file?readGuide(file):[];
    const legacy=file&&new Uint8Array(file)[file.byteLength-53]===0;
    el('guideInfo').textContent=(r.ok?guideSeason+' · EiBi '+guideUpdated+' · '+broadcasts.length+' audycji':'Wybierz Aktualizuj EiBi + Aoki')+' · '+sites.length+' obiektów LW/MW'+(legacy?' · Odśwież oba rozkłady, aby uwzględnić wyjątki dat.':'');
    guideRender();
  }catch(e){el('guideInfo').textContent='Błąd odczytu. Wczytaj dane ponownie.'}
  finally{guideBusy=false}
}
el('guide').ontoggle=()=>{if(el('guide').open)guideLoad()};
el('guideNext').onclick=()=>guideShowPage(guidePage+1);
el('guidePrev').onclick=()=>guideShowPage(guidePage-1);
for(const key of guideKeys)el('guide'+key).oninput=()=>guideRender();
el('guideDial').onclick=()=>{
  if(!radio || !(radio.hz>=1000 && radio.hz<=30000000))return;
  el('guideFreq').value=String(Math.round(radio.hz/1000));
  guideRender();
};
el('guideClear').onclick=()=>{for(const k of guideKeys)el('guide'+k).value='';guideRender()};
el('guideNow').onclick=()=>{
  const now=new Date().toISOString();
  el('guideDate').value=now.slice(0,10);el('guideTime').value=now.slice(11,16);el('guideDay').value='';guideRender();
};
el('guideUpdate').onclick=async()=>{
  if(guideBusy||pending||!radio)return;
  const msg=el('guideProgress');
  if(radio.busy||/^FT[842]$/.test(radio.mode)){
    msg.textContent='Wyjdź z FT i wróć na ekran główny odbiornika.';return;
  }
  guideBusy=true;
  ++serial;
  disable(true);
  msg.textContent='Łączenie z EiBi i Aoki…';
  let ok=false;
  try{
    const body=new URLSearchParams({token:radio.token});
    const response=await fetch('/api/schedule',{method:'POST',body});
    if(response.status===409)throw Error('Wyjdź z FT i wróć na ekran główny odbiornika.');
    if(!response.ok)throw Error('Sprawdź połączenie i odśwież stronę.');
    const reader=response.body.getReader(),decoder=new TextDecoder();
    let buffer='';
    for(;;){
      const part=await reader.read();
      if(part.done)break;
      buffer+=decoder.decode(part.value,{stream:true});
      const lines=buffer.split('\n');
      buffer=lines.pop();
      for(const line of lines){
        if(line==='OK')ok=true;
        else if(line.startsWith('ERROR ')){
          const reason=line.slice(6);
          const help={'Wi-Fi offline':'Brak połączenia Wi-Fi','EiBi incomplete':'Niepełne dane EiBi','Aoki incomplete':'Niepełne dane Aoki','Invalid schedule':'Nieprawidłowy rozkład','SPIFFS rename':'Błąd zmiany nazwy pliku','Merge / SPIFFS':'Błąd łączenia danych','Sync UTC (NTP/RDS)':'Zsynchronizuj zegar przez NTP lub RDS.',
            'Aoki HTTPS / UTC':'Nie udało się połączyć z Aoki. Sprawdź datę i UTC.',
            'Low RAM':'Za mało wolnej pamięci RAM.','SPIFFS full':'Za mało miejsca w pamięci radia.'};
          throw Error(help[reason]||reason);
        }
        else if(/^\d+$/.test(line))msg.textContent='EiBi + Aoki · '+line+'%';
      }
    }
    if(!ok)throw Error('Niepełna odpowiedź radia.');
    msg.textContent='Zapisano oba rozkłady.';
  }catch(err){msg.textContent='Błąd aktualizacji · '+err.message}
  finally{guideBusy=false;disable(false)}
  await guideLoad();
  request();
};
disable(true);
request();
setInterval(()=>{if(!document.hidden&&!pending&&!guideBusy)request()},1500);
</script></html>)HTML";
