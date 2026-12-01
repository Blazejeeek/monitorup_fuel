// MonitorUp - aplikacja WWW po zalogowaniu (pulpit, logi, ustawienia) + mapa Modbus CSV
#pragma once
#include <Arduino.h>

static const char APP_HTML[] PROGMEM = R"HTML(<!DOCTYPE html><html lang="pl"><head><meta charset="utf-8">
<meta name="viewport" content="width=device-width,initial-scale=1"><title>MonitorUp.pl</title>
<link rel="icon" href="/logo.svg"><link rel="stylesheet" href="/style.css"></head><body>
<header><div class="hwrap"><div class="brand"><img src="/logo.svg" alt=""><span>MonitorUp<b>.pl</b></span></div>
<nav><a href="#pulpit" data-p="pulpit">Pulpit</a><a href="#logi" data-p="logi">Logi</a><a href="#ustawienia" data-p="ustawienia">Ustawienia</a>
<a href="#" id="lo">Wyloguj</a></nav></div></header>
<main>
<section class="page" id="pulpit">
 <div class="alarmbar" id="ab"><b>ALARM</b><span id="abt"></span><button class="btn red ackb" id="ackb">Kasuj alarm</button></div>
 <div class="warnbar" id="tw"><span>Czas urządzenia nie jest ustawiony. Logi i wykresy wymagają poprawnej daty.</span><button class="btn sec" id="tsync">Ustaw czas z przeglądarki</button></div>
 <div class="grid" id="tanks"></div>
 <div class="card" style="margin-top:16px"><h2>Wyjścia <span class="muted" style="font-size:13px;font-weight:400">OUT1–OUT8</span></h2><div class="outs" id="outs"></div>
 <h2 style="margin-top:16px">Wejścia <span class="muted" style="font-size:13px;font-weight:400">DI1–DI8</span></h2><div class="outs" id="dis"></div></div>
</section>
<section class="page" id="logi">
 <div class="card"><h2>Wykres poziomu</h2>
  <div class="row"><div><label>Widok</label><select id="lv"><option value="years">Wszystkie lata (do 10)</option><option value="year">Rok – 12 miesięcy</option><option value="month">Miesiąc – kolejne dni</option><option value="day" selected>Dzień – pomiary</option></select></div>
  <div id="lvy"><label>Rok</label><input type="number" id="ly" min="2020" max="2100" step="1"></div><div id="lvm"><label>Miesiąc</label><input type="month" id="lm"></div><div id="lvd"><label>Dzień</label><input type="date" id="ld"></div>
  <div style="flex:2" class="btns"><button class="btn sm" id="lshow">Pokaż</button><button class="btn sec sm" id="lraw">Pobierz pomiary (CSV)</button><button class="btn sec sm" id="lcsv">Pobierz podsumowanie (CSV)</button></div></div>
  <div class="legend" id="lleg"></div><div class="chartbox"><canvas id="lch" height="320"></canvas><div class="tip" id="ltip"></div></div>
  <p class="muted" style="font-size:12px;margin:6px 0 0" id="lnote"></p></div>
 <div class="card" style="margin-top:16px"><h2><span id="btitle">Zużycie</span> <select id="stk" style="width:auto"></select></h2><div class="chartbox" id="bbox"><canvas id="bch" height="220"></canvas><div class="tip" id="btip"></div></div><div class="live" id="bday" style="display:none"></div></div>
 <div class="grid" style="margin-top:16px">
  <div class="card"><h2>Dziennik zdarzeń <select id="evm" style="width:auto"></select></h2><div style="max-height:420px;overflow:auto"><table id="evt"></table></div></div>
  <div class="card"><h2>Pliki na karcie SD</h2><div id="sdinfo" class="muted"></div><div style="max-height:380px;overflow:auto"><table id="sdf"></table></div></div>
 </div>
</section>
<section class="page" id="ustawienia"><div class="subnav" id="snav"></div><div id="sbody"></div></section>
</main>
<div class="status"><div id="sb">Łączenie…</div></div>
<div class="toast" id="toast"></div>
<div class="modal" id="mc"><div class="lbox"><div class="logo"><img src="/logo.svg" alt="" style="width:56px;height:56px"><h1 style="font-size:20px">Zmień hasło</h1>
<div class="sub">Ze względów bezpieczeństwa ustaw własne hasło zamiast startowego. Do tego czasu panel działa tylko w trybie podglądu.</div></div>
<label>Nowe hasło (min. 6 znaków)</label><input type="password" id="m1" autocomplete="new-password"><label>Powtórz nowe hasło</label><input type="password" id="m2" autocomplete="new-password">
<button class="btn" id="mb">Zapisz hasło</button><div class="err" id="me"></div></div></div>
<div class="modal" id="md"><div class="lbox" style="max-width:520px"><h2 id="mdt" style="margin-top:0"></h2><div id="mdb"></div><div class="btns"><button class="btn" id="mdc">Zamknij</button></div></div></div>
<script src="/app.js"></script></body></html>)HTML";

static const char APP_JS[] PROGMEM = R"JS(
const $=id=>document.getElementById(id);
const ST=['STAN NORMALNY','POZIOM MINIMALNY','POZIOM KRYTYCZNY','PRZEPEŁNIENIE','AWARIA CZUJNIKA','WYŁĄCZONY','NAGŁY SPADEK POZIOMU'];
const COL=['#22c55e','#f59e0b','#ef4444','#a855f7','#64748b','#64748b','#ef4444'];
const TC=['#38bdf8','#f59e0b'];
const fc=(v,d)=>v==null||isNaN(v)?'—':Number(v).toFixed(d).replace('.',',');
const esc=s=>String(s??'').replace(/[&<>"]/g,c=>({'&':'&amp;','<':'&lt;','>':'&gt;','"':'&quot;'}[c]));
const pad=n=>String(n).padStart(2,'0');
const dstr=d=>d.getFullYear()+'-'+pad(d.getMonth()+1)+'-'+pad(d.getDate());
const tstr=t=>t?new Date(t*1000).toLocaleString('pl-PL'):'—';
let S=null,C=null;
function toast(m,err){const d=document.createElement('div');if(err)d.className='e';d.textContent=m;$('toast').appendChild(d);setTimeout(()=>d.remove(),err?7000:3500)}
async function api(u,o){const r=await fetch(u,o);if(r.status==401){location='/';throw 0}return r}
async function post(u,b){const r=await api(u,{method:'POST',headers:{'Content-Type':'application/json'},body:JSON.stringify(b||{})});
 let j={};try{j=await r.json()}catch(e){}if(!r.ok){toast(j.error||('Błąd '+r.status),1);throw 1}return j}
function modal(t,html){$('mdt').textContent=t;$('mdb').innerHTML=html;$('md').style.display='flex'}
$('mdc').onclick=()=>$('md').style.display='none';
function rebootWait(msg){modal('Restart urządzenia',`<p>${msg||'Urządzenie uruchamia się ponownie.'}</p><p class="muted" id="rbw">Czekam na urządzenie…</p>`);
 let n=0;const iv=setInterval(async()=>{n++;try{const r=await fetch('/api/v1/session');if(r.ok||r.status==401){clearInterval(iv);location.reload()}}catch(e){}
 if(n>40){clearInterval(iv);$('rbw').textContent='Urządzenie nie odpowiada pod tym adresem. Sprawdź nowy adres IP na wyświetlaczu OLED (ekran sieci).'}},3000)}

// ---------- nawigacja ----------
function show(p){const [m,s]=p.split('/');document.querySelectorAll('.page').forEach(x=>x.classList.toggle('on',x.id==m));
 document.querySelectorAll('nav a[data-p]').forEach(a=>a.classList.toggle('on',a.dataset.p==m));
 if(m=='logi')logsInit();if(m=='ustawienia')settingsShow(s||'siec')}
window.onhashchange=()=>show((location.hash||'#pulpit').slice(1));
$('lo').onclick=async e=>{e.preventDefault();await post('/api/v1/logout');location='/'};

// ---------- pulpit ----------
let hist=null;
function tankSvg(t,i){const h=150,top=20,lv=t.valid?t.pct/100:0,y=top+h-h*lv,c=COL[t.state];
 let m='';for(const [v,col] of [[t.thrCrit,'#ef4444'],[t.thrMin,'#f59e0b'],[t.thrHigh,'#a855f7']]){if(!t.height)break;
 const yy=top+h-h*Math.min(1,Math.max(0,v/t.height));m+=`<line x1="6" x2="22" y1="${yy}" y2="${yy}" stroke="${col}" stroke-width="2"/>`}
 return `<svg viewBox="0 0 120 190"><defs><clipPath id="tc${i}"><rect x="24" y="${top}" width="80" height="${h}" rx="12"/></clipPath>
 <linearGradient id="tg${i}" x1="0" y1="0" x2="0" y2="1"><stop offset="0" stop-color="${c}" stop-opacity=".95"/><stop offset="1" stop-color="${c}" stop-opacity=".45"/></linearGradient></defs>
 <rect x="24" y="${top}" width="80" height="${h}" rx="12" fill="#0b1324"/>
 <g clip-path="url(#tc${i})"><g class="wave"><path d="M0 ${y} q10 -5 20 0 t20 0 t20 0 t20 0 t20 0 t20 0 t20 0 t20 0 V190 H0Z" fill="url(#tg${i})"/></g></g>
 <rect x="24" y="${top}" width="80" height="${h}" rx="12" fill="none" stroke="#2f3d5c" stroke-width="3"/>${m}
 <text x="64" y="${top+h+16}" fill="#8b9bb8" font-size="11" text-anchor="middle">${t.height?fc(t.height,0)+' cm':''}</text></svg>`}
function trendTxt(t){if(t.trend==null)return '';const a=t.trend>0.3?'↑':t.trend<-0.3?'↓':'→';return `${a} ${fc(t.trend,1)} cm/h`}
function statsHtml(t,i){if(!t.statsEn||!t.stats)return '';const s=t.stats,u=s.unit,d=u=='l'?0:1;
 let f=s.forecast==null?'brak danych':(s.forecast>=365?'> rok':'ok. '+fc(s.forecast,1)+' dni');
 if(s.forecast!=null&&s.forecast<365){const dd=new Date(Date.now()+s.forecast*864e5);f+=` (do ${pad(dd.getDate())}.${pad(dd.getMonth()+1)})`}
 return `<div class="stats"><div>Zużycie dziś<b>${fc(s.today,d)} ${u}</b></div><div>Średnio 7 dni<b>${fc(s.avg7,d)} ${u}/d</b></div>
 <div>Ostatnie tankowanie<b>${s.lastRefT?'+'+fc(s.lastRef,d)+' '+u:'—'}</b>${s.lastRefT?new Date(s.lastRefT*1000).toLocaleDateString('pl-PL'):''}${s.refilling?' (w toku)':''}</div></div>`}
function spark(i){if(!hist||!hist.tanks[i])return '';const a=hist.tanks[i],v=a.filter(x=>x!=null);if(v.length<2)return '';
 let mn=Math.min(...v),mx=Math.max(...v);if(mx-mn<1){mn-=0.5;mx+=0.5}const W=300,H=40;let p='',st=false;
 a.forEach((x,k)=>{if(x==null){st=false;return}const X=k/(a.length-1)*W,Y=H-2-(x-mn)/(mx-mn)*(H-4);p+=(st?'L':'M')+X.toFixed(1)+' '+Y.toFixed(1);st=true});
 return `<div class="muted" style="font-size:12px;margin-top:10px">Ostatnie 24 h (${fc(mn,1)}–${fc(mx,1)} cm)</div><svg viewBox="0 0 ${W} ${H}" style="width:100%;height:40px"><path d="${p}" fill="none" stroke="${TC[i]}" stroke-width="1.8"/></svg>`}
function render(s){S=s;let html='',al=[];
 s.tanks.forEach((t,i)=>{if(!t.en)return;if(t.state==2||t.state==3||t.state==6)al.push(t.name+': '+ST[t.state]+(t.state==6&&t.dropCm?' ('+fc(t.dropCm,1)+' cm)':''));
 const vol=t.volEn&&t.vol!=null?`<span>Objętość</span><b>${fc(t.vol,0)} / ${fc(t.volTotal,0)} l</b>`:'';
 html+=`<div class="card"><h2>${esc(t.name)}<span class="badge s${t.state==6?2:t.state}">${s.alarm.acked&&[2,3,6].includes(t.state)?'SKASOWANY – ':''}${ST[t.state]}</span></h2><div class="tank">${tankSvg(t,i)}<div style="flex:1">
 <div class="big">${t.valid?fc(t.cm,1):'—'} <small>cm</small></div><div class="pct">${t.valid?fc(t.pct,0)+' %':'brak pomiaru'} <span style="font-size:14px">${trendTxt(t)}</span></div>
 <div class="kv">${vol}<span>Prąd</span><b>${fc(t.mA,2)} mA</b><span>Wejście</span><b>A${t.ch+1}</b>
 <span>Progi</span><b>${fc(t.thrCrit,0)} / ${fc(t.thrMin,0)} / ${fc(t.thrHigh,0)} cm</b></div></div></div>${statsHtml(t,i)}${spark(i)}</div>`});
 $('tanks').innerHTML=html;
 $('ab').style.display=s.alarm.active?'flex':'none';$('abt').textContent=al.join(' · ')+(s.alarm.acked?' – skasowany':'');$('ackb').style.display=(s.alarm.acked||s.alarm.auto)?'none':'';
 $('tw').style.display=s.timeOk?'none':'flex';
 const ON=['STAN NORMALNY','OSTRZEŻENIE','ALARM','sygnalizator','usterka zbiorcza','–','–','–'],DN=['kasowanie alarmu','–','–','–','–','–','–','–'];   // przypisanie stałe (0.4.8+), jak na nakładce
 let o='',d='';for(let k=0;k<8;k++){const lit=k==4?!(s.out>>4&1):(s.out>>k&1);   // WY5: przekaznik zasilony = brak usterki - podswietlamy usterke
  o+=`<div class="o ${lit?'on':''}">OUT${k+1}<br><small>${ON[k]}</small></div>`;d+=`<div class="o ${s.di>>k&1?'on':''}">DI${k+1}<br><small>${DN[k]}</small></div>`}
 $('outs').innerHTML=o;$('dis').innerHTML=d;
 const dt=s.timeOk?new Date(s.t*1000).toLocaleString('pl-PL'):'czas nieustawiony',up=s.up,n=s.net;
 $('sb').innerHTML=`<span><b>${dt}</b></span>
 <span><i class="dot ${n.eth.ip?'g':''}"></i>Ethernet <b>${n.eth.en?(n.eth.ip||(n.eth.link?'brak IP':'brak kabla')):'wyłączony'}</b></span>
 <span><i class="dot ${n.wifi.ip?'g':''}"></i>WiFi <b>${n.wifi.en?(n.wifi.ip?n.wifi.ip+' ('+n.wifi.rssi+' dBm)':'łączenie…'):'wyłączone'}</b></span>
 ${n.mdns?`<span>Adres <b>${esc(n.mdns)}</b></span>`:''}
 <span><i class="dot ${n.ap.on?'g':''}"></i>AP <b>${n.ap.on?esc(n.ap.ssid)+' ('+n.ap.cl+')':'wyłączony'}</b></span>
 <span><i class="dot ${s.sd.ok?'g':''}"></i>SD <b>${s.sd.ok?(s.sd.totalMB-s.sd.usedMB)+' MB wolne':'brak karty'}</b></span>
 <span><i class="dot ${s.cloud&&(s.cloud.st=='ok'||s.cloud.st=='noack')?'g':''}"></i>Chmura <b>${s.cloud?(s.cloud.en?({ok:'połączono',noack:'połączono',ota:'aktualizacja'}[s.cloud.st]||'brak połączenia'):'wyłączona'):''}</b></span><span>Modbus <b>${s.mb}</b></span>
 <span>Praca <b>${Math.floor(up/86400)?Math.floor(up/86400)+' d ':''}${Math.floor(up%86400/3600)} h ${Math.floor(up%3600/60)} min</b></span>${s.sn?`<span>SN <b>${esc(s.sn)}</b></span>`:''}<span>v<b>${s.fw}</b></span>`;
 if(window.onStatus)window.onStatus(s)}
async function tick(){try{const r=await api('/api/v1/status');render(await r.json())}catch(e){if(e!==0)$('sb').textContent='Brak połączenia z urządzeniem…'}}
async function histLoad(){try{hist=await (await api('/api/v1/history')).json()}catch(e){}}
$('ackb').onclick=async()=>{await post('/api/v1/alarm/ack');toast('Alarm skasowany');tick()};
async function tsync(){await post('/api/v1/time',{epoch:Math.floor(Date.now()/1000)});toast('Ustawiono czas z przeglądarki');tick()}
$('tsync').onclick=tsync;

// ---------- wykresy ----------
function niceTicks(mn,mx,n){const sp=(mx-mn)||1,st0=Math.pow(10,Math.floor(Math.log10(sp/n))),e=sp/n/st0,st=(e>5?10:e>2?5:e>1?2:1)*st0,a=[];
 for(let v=Math.ceil(mn/st)*st;v<=mx+1e-9;v+=st)a.push(v);return a}
function lineChart(cv,tip,series,opt){const ctx=cv.getContext('2d'),dpr=window.devicePixelRatio||1,W=cv.clientWidth,H=cv.height/ (cv._dpr||1);
 cv._dpr=dpr;cv.width=W*dpr;cv.height=H*dpr;cv.style.height=H+'px';ctx.scale(dpr,dpr);
 let t0=Infinity,t1=-Infinity,v0=Infinity,v1=-Infinity;series.forEach(s=>s.data.forEach(([t,v])=>{if(v==null)return;t0=Math.min(t0,t);t1=Math.max(t1,t);if(s.axis!='r'){v0=Math.min(v0,v);v1=Math.max(v1,v)}}));const hasR=series.some(s=>s.axis=='r');
 (opt.thr||[]).forEach(h=>{v0=Math.min(v0,h.v);v1=Math.max(v1,h.v)});
 if(opt.zoom){t0=opt.zoom[0];t1=opt.zoom[1]}
 if(!isFinite(t0)){ctx.fillStyle='#8b9bb8';ctx.font='14px system-ui';ctx.fillText('Brak danych w wybranym zakresie',20,40);return}
 if(v1-v0<1){v0-=1;v1+=1}const pv=(v1-v0)*0.08;v0-=pv;v1+=pv;if(t1==t0)t1=t0+60;
 const L=48,R=hasR?44:10,T=10,B=26,X=t=>L+(t-t0)/(t1-t0)*(W-L-R),Y=v=>T+(1-(v-v0)/(v1-v0))*(H-T-B),YR=v=>T+(1-v/100)*(H-T-B);
 if(hasR){const rc=series.find(s=>s.axis=='r').c;ctx.font='11px system-ui';ctx.fillStyle=rc;[0,25,50,75,100].forEach(p=>ctx.fillText(p+' %',W-R+4,YR(p)+4))}
 ctx.font='11px system-ui';ctx.fillStyle='#8b9bb8';ctx.strokeStyle='#26324d';ctx.lineWidth=1;
 niceTicks(v0,v1,5).forEach(v=>{ctx.beginPath();ctx.moveTo(L,Y(v));ctx.lineTo(W-R,Y(v));ctx.stroke();ctx.fillText(fc(v,v1-v0<10?1:0),4,Y(v)+4)});
 const span=t1-t0,tk=niceTicks(t0,t1,Math.max(2,Math.floor(W/110)));
 tk.forEach(t=>{const d=new Date(t*1000);const s=span>2*86400?pad(d.getDate())+'.'+pad(d.getMonth()+1):pad(d.getHours())+':'+pad(d.getMinutes());ctx.fillText(s,X(t)-14,H-8)});
 (opt.thr||[]).forEach(h=>{ctx.strokeStyle=h.c;ctx.setLineDash([5,4]);ctx.beginPath();ctx.moveTo(L,Y(h.v));ctx.lineTo(W-R,Y(h.v));ctx.stroke();ctx.setLineDash([])});
 ctx.save();ctx.beginPath();ctx.rect(L,T,W-L-R,H-T-B);ctx.clip();
 series.forEach(s=>{const YY=s.axis=='r'?YR:Y;ctx.strokeStyle=s.c;ctx.lineWidth=1.8;if(s.dash)ctx.setLineDash([6,4]);ctx.beginPath();let pen=false,lt=0;
  s.data.forEach(([t,v])=>{if(v==null||(pen&&t-lt>opt.gap)){pen=false}if(v==null)return;pen?ctx.lineTo(X(t),YY(v)):ctx.moveTo(X(t),YY(v));pen=true;lt=t});ctx.stroke();ctx.setLineDash([])});
 ctx.restore();
 let drag=null;
 cv.onmousemove=e=>{const r=cv.getBoundingClientRect(),mx=e.clientX-r.left;if(mx<L||mx>W-R){tip.style.display='none';return}
  const t=t0+(mx-L)/(W-L-R)*(t1-t0);let h=`<b>${new Date(t*1000).toLocaleString('pl-PL')}</b>`;
  series.forEach(s=>{let best=null;for(const p of s.data){if(best==null||Math.abs(p[0]-t)<Math.abs(best[0]-t))best=p}if(best&&best[1]!=null)h+=`<br><span style="color:${s.c}">■</span> ${esc(s.n)}: ${fc(best[1],s.u=='l'?0:1)} ${s.u||opt.unit}`});
  tip.innerHTML=h;tip.style.display='block';tip.style.left=Math.min(mx+12,W-170)+'px';tip.style.top='10px';
  if(drag!=null){ctx.fillStyle='#38bdf822';}};
 cv.onmouseleave=()=>tip.style.display='none';
 cv.onmousedown=e=>{const r=cv.getBoundingClientRect();drag=e.clientX-r.left};
 cv.onmouseup=e=>{const r=cv.getBoundingClientRect(),x2=e.clientX-r.left;if(drag!=null&&Math.abs(x2-drag)>10){const a=Math.min(drag,x2),b=Math.max(drag,x2);
  opt.zoom=[t0+(a-L)/(W-L-R)*(t1-t0),t0+(b-L)/(W-L-R)*(t1-t0)];lineChart(cv,tip,series,opt)}drag=null};
 cv.ondblclick=()=>{opt.zoom=null;lineChart(cv,tip,series,opt)}}
function catChart(cv,tip,labels,series,opt){const ctx=cv.getContext('2d'),dpr=window.devicePixelRatio||1,W=cv.clientWidth,H=cv.height/(cv._dpr||1);
 cv._dpr=dpr;cv.width=W*dpr;cv.height=H*dpr;cv.style.height=H+'px';ctx.scale(dpr,dpr);ctx.font='11px system-ui';const n=labels.length;
 if(!n){ctx.fillStyle='#8b9bb8';ctx.font='14px system-ui';ctx.fillText(opt.empty||'Brak danych w wybranym okresie',20,40);cv.onmousemove=null;return}
 let v0=Infinity,v1=-Infinity;series.filter(s=>s.axis!='r').forEach(s=>s.data.forEach((v,k)=>{[v,s.lo&&s.lo[k],s.hi&&s.hi[k]].forEach(x=>{if(x!=null){v0=Math.min(v0,x);v1=Math.max(v1,x)}})}));
 if(!isFinite(v0)){v0=0;v1=1}if(v1-v0<1){v0-=1;v1+=1}const pv=(v1-v0)*0.08;v0-=pv;v1+=pv;const hasR=series.some(s=>s.axis=='r');
 const L=48,R=hasR?44:10,T=10,B=26,cw=(W-L-R)/n,X=k=>L+(k+0.5)*cw,Y=v=>T+(1-(v-v0)/(v1-v0))*(H-T-B),YR=v=>T+(1-v/100)*(H-T-B);
 ctx.strokeStyle='#26324d';ctx.fillStyle='#8b9bb8';niceTicks(v0,v1,5).forEach(v=>{ctx.beginPath();ctx.moveTo(L,Y(v));ctx.lineTo(W-R,Y(v));ctx.stroke();ctx.fillText(fc(v,v1-v0<10?1:0),4,Y(v)+4)});
 if(hasR){ctx.fillStyle=series.find(s=>s.axis=='r').c;[0,25,50,75,100].forEach(p=>ctx.fillText(p+' %',W-R+4,YR(p)+4))}
 ctx.fillStyle='#8b9bb8';const ev=Math.ceil(n/14);labels.forEach((l,k)=>{if(k%ev==0)ctx.fillText(l,X(k)-ctx.measureText(l).width/2,H-8)});
 series.forEach(s=>{const YY=s.axis=='r'?YR:Y;if(s.lo){ctx.strokeStyle=s.c+'88';ctx.lineWidth=Math.max(2,Math.min(10,cw*0.3));s.lo.forEach((lo,k)=>{const hi=s.hi[k];if(lo==null||hi==null)return;ctx.beginPath();ctx.moveTo(X(k),YY(lo));ctx.lineTo(X(k),YY(hi));ctx.stroke()})}
  ctx.strokeStyle=s.c;ctx.lineWidth=1.8;if(s.dash)ctx.setLineDash([6,4]);ctx.beginPath();let pen=false;s.data.forEach((v,k)=>{if(v==null){pen=false;return}pen?ctx.lineTo(X(k),YY(v)):ctx.moveTo(X(k),YY(v));pen=true});ctx.stroke();ctx.setLineDash([]);
  s.data.forEach((v,k)=>{if(v==null)return;ctx.beginPath();ctx.arc(X(k),YY(v),3,0,7);if(opt.partial&&opt.partial[k]){ctx.strokeStyle=s.c;ctx.stroke()}else{ctx.fillStyle=s.c;ctx.fill()}})});
 cv.onmousemove=e=>{const r=cv.getBoundingClientRect(),k=Math.floor((e.clientX-r.left-L)/cw);if(k<0||k>=n){tip.style.display='none';return}
  let h=`<b>${esc(opt.full?opt.full[k]:labels[k])}</b>${opt.partial&&opt.partial[k]?' (w toku)':''}`;
  series.forEach(s=>{const v=s.data[k];if(v==null)return;h+=`<br><span style="color:${s.c}">■</span> ${esc(s.n)}: ${fc(v,s.u=='l'?0:1)} ${s.u}`+(s.lo&&s.lo[k]!=null?` (min ${fc(s.lo[k],1)}, max ${fc(s.hi[k],1)})`:'')});
  tip.innerHTML=h;tip.style.display='block';tip.style.left=Math.min(e.clientX-r.left+12,W-220)+'px';tip.style.top='10px'};
 cv.onmouseleave=()=>tip.style.display='none';cv.onmousedown=cv.onmouseup=cv.ondblclick=null}
function barChart(cv,tip,labels,vals,full,color,unit){const ctx=cv.getContext('2d'),dpr=window.devicePixelRatio||1,W=cv.clientWidth,H=cv.height/(cv._dpr||1);
 cv._dpr=dpr;cv.width=W*dpr;cv.height=H*dpr;cv.style.height=H+'px';ctx.scale(dpr,dpr);ctx.font='11px system-ui';
 if(!vals.length){ctx.fillStyle='#8b9bb8';ctx.font='14px system-ui';ctx.fillText('Brak danych w wybranym okresie',20,40);cv.onmousemove=null;return}
 const mx=Math.max(1,...vals.map(v=>v||0))*1.15,L=48,B=26,T=10,bw=(W-L-10)/vals.length;
 niceTicks(0,mx,4).forEach(v=>{const y=T+(1-v/mx)*(H-T-B);ctx.strokeStyle='#26324d';ctx.beginPath();ctx.moveTo(L,y);ctx.lineTo(W-10,y);ctx.stroke();ctx.fillStyle='#8b9bb8';ctx.fillText(fc(v,0),4,y+4)});
 vals.forEach((v,k)=>{const h=(v||0)/mx*(H-T-B);ctx.fillStyle=full[k]?color:color+'66';ctx.fillRect(L+k*bw+2,H-B-h,Math.max(2,bw-4),h);
  if(k%Math.ceil(vals.length/14)==0){ctx.fillStyle='#8b9bb8';ctx.fillText(labels[k],L+k*bw+Math.max(0,bw/2-8),H-8)}});
 cv.onmousemove=e=>{const r=cv.getBoundingClientRect(),k=Math.floor((e.clientX-r.left-L)/bw);if(k<0||k>=vals.length){tip.style.display='none';return}
  tip.innerHTML=`<b>${labels[k]}</b><br>${fc(vals[k],unit=='l'?0:1)} ${unit}${full[k]?'':' (niepełny okres)'}`;tip.style.display='block';tip.style.left=Math.min(e.clientX-r.left+10,W-150)+'px';tip.style.top='10px'};
 cv.onmouseleave=()=>tip.style.display='none'}

// ---------- logi: widoki Dzień / Miesiąc / Rok / Wszystkie lata (zawsze z jednego pliku) ----------
let logsReady=false,lastRows=null,sumData=null,dayCons=null;
const MN=['sty','lut','mar','kwi','maj','cze','lip','sie','wrz','paź','lis','gru'];
function lvShow(){const v=$('lv').value;$('lvy').style.display=v=='year'?'':'none';$('lvm').style.display=v=='month'?'':'none';$('lvd').style.display=v=='day'?'':'none';$('lraw').style.display=v=='years'?'none':'';$('lcsv').style.display=v=='day'?'none':''}
function logsRaw(){const v=$('lv').value,p=n=>String(n).padStart(2,'0'),t=new Date(),td=`${t.getFullYear()}-${p(t.getMonth()+1)}-${p(t.getDate())}`;let a,b;
 if(v=='day'){a=b=$('ld').value}else if(v=='month'){const [y,m]=($('lm').value||'').split('-').map(Number);if(!y){toast('Wybierz miesiąc',1);return}a=`${y}-${p(m)}-01`;b=`${y}-${p(m)}-${p(new Date(y,m,0).getDate())}`}
 else if(v=='year'){const y=+$('ly').value;if(!y){toast('Wybierz rok',1);return}a=`${y}-01-01`;b=`${y}-12-31`}else return;
 if(!a){toast('Wybierz dzień',1);return}if(a>td){toast('Brak danych – wybrany okres jest w przyszłości',1);return}if(b>td)b=td;
 if(v=='year')toast('Przygotowanie pliku z całego roku może potrwać do minuty');location=`/api/v1/logs/csv?from=${a}&to=${b}`}
async function logsLoad(){if(!S)return;const v=$('lv').value;lastRows=null;sumData=null;dayCons=null;
 try{if(v=='day'){const d=$('ld').value;const r=await api(`/api/v1/logs?from=${d}&to=${d}`);if(!r.ok){const j=await r.json();toast(j.error||'Błąd',1);return}lastRows=(await r.json()).rows;
   const [y,m]=d.split('-');const q=await api(`/api/v1/summary?view=month&y=${+y}&m=${+m}`);if(q.ok){const j=await q.json();dayCons=j.rows.find(x=>x.k==d||(x.k=='dziś'&&d==dstr(new Date())))||null}}
  else{const y=v=='month'?+$('lm').value.slice(0,4):+$('ly').value,m=v=='month'?+$('lm').value.slice(5,7):0;
   const r=await api(`/api/v1/summary?view=${v=='year'?'year':v=='month'?'month':'years'}&y=${y}&m=${m}`);const j=await r.json();if(!r.ok){toast(j.error||'Błąd',1);return}sumData=j}
  drawLogs();drawStats()}catch(e){}}
function tankOpts(){return S.tanks.map((t,i)=>({t,i})).filter(x=>x.t.en)}
function drawLogs(){if(!S)return;const ser=[],thr=[],en=tankOpts();let note='';
 if($('lv').value=='day'){if(!lastRows)return;
  en.forEach(({t,i})=>{const vol=t.volEn;ser.push({n:t.name+(vol?' – objętość':' – poziom'),c:TC[i],u:vol?'l':'cm',data:lastRows.map(r=>[r[0],vol?r[3+i]:r[1+i]])});
   if(vol&&t.height>0)ser.push({n:t.name+' – wypełnienie',c:'#22c55e',u:'%',axis:'r',dash:1,data:lastRows.map(r=>[r[0],r[1+i]==null?null:Math.max(0,Math.min(100,r[1+i]/t.height*100))])})});
  if(en.length==1&&!en[0].t.volEn){const t=en[0].t;thr.push({v:t.thrCrit,c:'#ef4444'},{v:t.thrMin,c:'#f59e0b'},{v:t.thrHigh,c:'#a855f7'})}
  note='Pomiary z pliku dnia (co '+(C&&C.logs?C.logs.intervalMin:5)+' min). Zaznacz myszą fragment, aby powiększyć; dwuklik przywraca całość.';
  lineChart($('lch'),$('ltip'),ser,{thr,unit:'cm',gap:3600})}
 else{if(!sumData)return;const v=$('lv').value,rows=sumData.rows;
  const lab=rows.map(r=>r.k=='dziś'?'dziś':v=='month'?r.k.slice(8,10):v=='year'?MN[+r.k.slice(5,7)-1]:r.k);
  const full=rows.map(r=>r.k=='dziś'?'dziś':v=='month'?r.k.split('-').reverse().join('.'):v=='year'?MN[+r.k.slice(5,7)-1]+' '+r.k.slice(0,4):'rok '+r.k);
  en.forEach(({t,i})=>{const vol=t.volEn,st=sumData.tanks[i];
   if(vol)ser.push({n:t.name+' – średnia objętość',c:TC[i],u:'l',data:rows.map(r=>r.t[i].lAvg)});
   else ser.push({n:t.name+' – średni poziom',c:TC[i],u:'cm',data:rows.map(r=>r.t[i].avg),lo:rows.map(r=>r.t[i].min),hi:rows.map(r=>r.t[i].max)});
   if(vol&&st.height>0)ser.push({n:t.name+' – średnie wypełnienie',c:'#22c55e',u:'%',axis:'r',dash:1,data:rows.map(r=>r.t[i].avg==null?null:Math.max(0,Math.min(100,r.t[i].avg/st.height*100)))})});
  note=(v=='years'?'Wartości roczne z pliku /stats/lata.csv':v=='year'?'Wartości miesięczne z pliku /stats/rok_RRRR.csv':'Wartości dobowe z pliku /stats/miesiac_RRRR-MM.csv')+
   '. Punkt pusty = okres w toku.'+(ser.some(s=>s.lo)?' Pionowy pasek: min–max poziomu.':'')+(sumData.catchUp?' Trwa uzupełnianie podsumowań z wcześniejszych plików – odśwież za chwilę.':'');
  catChart($('lch'),$('ltip'),lab,ser,{partial:rows.map(r=>!r.full),full})}
 $('lleg').innerHTML=ser.map(s=>`<span><i style="background:${s.c}"></i>${esc(s.n)}${s.axis=='r'?' (oś prawa)':''}</span>`).join('')+(thr.length?'<span>progi: przerywane linie</span>':'');
 $('lnote').textContent=note}
function drawStats(){if(!S)return;const sel=$('stk'),en=tankOpts();if(!sel.options.length)en.forEach(({t,i})=>sel.add(new Option(t.name,i)));sel.style.display=sel.options.length>1?'':'none';
 const i=+(sel.value||0),t=S.tanks[i],vol=t&&t.volEn,u=vol?'l':'cm',v=$('lv').value;
 if(v=='day'){$('bbox').style.display='none';$('bday').style.display='';$('btitle').textContent='Zużycie w dniu';
  const x=dayCons&&dayCons.t[i];$('bday').innerHTML=x?`Zużycie: <b>${fc(vol?x.consL:x.cons,vol?0:1)} ${u}</b><br>Tankowania: <b>${fc(vol?x.refL:x.ref,vol?0:1)} ${u}</b>${dayCons.full?'':'<br>(doba niepełna lub w toku)'}`:'Brak danych dla tego dnia';return}
 $('bbox').style.display='';$('bday').style.display='none';$('btitle').textContent=v=='years'?'Zużycie roczne':v=='year'?'Zużycie miesięczne':'Zużycie dzienne';
 if(!sumData)return;const rows=sumData.rows;
 barChart($('bch'),$('btip'),rows.map(r=>r.k=='dziś'?'dziś':v=='month'?r.k.slice(8,10)+'.'+r.k.slice(5,7):v=='year'?MN[+r.k.slice(5,7)-1]:r.k),rows.map(r=>vol?r.t[i].consL:r.t[i].cons),rows.map(r=>r.full),'#38bdf8',u)}
function logsCsv(){const v=$('lv').value;if(v=='day'){location=`/api/v1/logs/csv?from=${$('ld').value}&to=${$('ld').value}`;return}
 if(!sumData||!sumData.rows.length){toast('Najpierw pokaż dane',1);return}const en=tankOpts(),n=x=>x==null?'':String(x).replace('.',',');
 let h='okres';en.forEach(({t})=>{const z=t.name.replace(/;/g,',');h+=`;${z} min cm;${z} średnio cm;${z} max cm;${z} średnio l;${z} zużycie cm;${z} zużycie l;${z} tankowania cm;${z} tankowania l`});h+=';pełny okres';
 const lines=[h].concat(sumData.rows.map(r=>r.k+en.map(({i})=>{const x=r.t[i];return ';'+[x.min,x.avg,x.max,x.lAvg,x.cons,x.consL,x.ref,x.refL].map(n).join(';')}).join('')+';'+(r.full?1:0)));
 const a=document.createElement('a');a.href=URL.createObjectURL(new Blob(['﻿'+lines.join('\r\n')],{type:'text/csv'}));a.download='monitorup_'+v+'_'+(v=='years'?'lata':v=='year'?$('ly').value:$('lm').value)+'.csv';a.click();setTimeout(()=>URL.revokeObjectURL(a.href),5000)}
async function eventsLoad(){const m=$('evm').value;try{const j=await (await api('/api/v1/events'+(m?'?m='+m:''))).json();
 $('evt').innerHTML='<tr><th>Czas</th><th>Typ</th><th>Opis</th></tr>'+j.events.map(e=>`<tr><td style="white-space:nowrap">${tstr(e[0])}</td><td>${esc(e[1])}</td><td>${esc(e[2])}</td></tr>`).join('')}catch(e){}}
async function filesLoad(){try{const j=await (await api('/api/v1/logs/files')).json();
 $('sdinfo').textContent=j.sd?`Zajęte ${j.usedMB} MB z ${j.totalMB} MB`:'Brak karty SD';
 $('sdf').innerHTML='<tr><th>Dzień</th><th>Rozmiar</th><th></th></tr>'+(j.days||[]).sort().reverse().map(d=>`<tr><td>${d[0]}</td><td>${(d[1]/1024).toFixed(1)} kB</td><td><a href="/api/v1/logs/csv?from=${d[0]}&to=${d[0]}">CSV</a></td></tr>`).join('')}catch(e){}}
function logsInit(){if(!logsReady){logsReady=true;const d=new Date();$('ld').value=dstr(d);$('lm').value=d.getFullYear()+'-'+pad(d.getMonth()+1);$('ly').value=d.getFullYear();lvShow();
 $('lv').onchange=()=>{lvShow();logsLoad()};$('lshow').onclick=logsLoad;$('lcsv').onclick=logsCsv;$('lraw').onclick=logsRaw;$('stk').onchange=drawStats;
 const sel=$('evm');sel.add(new Option('bieżące (ostatnie 60)',''));
 for(let k=0;k<12;k++){const d=new Date();d.setDate(1);d.setMonth(d.getMonth()-k);const v=d.getFullYear()+'-'+pad(d.getMonth()+1);sel.add(new Option(v,v))}
 sel.onchange=eventsLoad;window.addEventListener('resize',()=>{drawLogs();drawStats()})}
 logsLoad();eventsLoad();filesLoad()}

// ---------- ustawienia: pola ----------
const F={txt:(id,l,v,ph='')=>`<div><label>${l}</label><input id="${id}" value="${esc(v)}" placeholder="${esc(ph)}"></div>`,
 num:(id,l,v,step='any')=>`<div><label>${l}</label><input id="${id}" type="number" step="${step}" value="${v??''}"></div>`,
 pw:(id,l,ph='')=>`<div><label>${l}</label><input id="${id}" type="password" autocomplete="new-password" placeholder="${esc(ph)}"></div>`,
 chk:(id,l,v)=>`<label class="chk"><input type="checkbox" id="${id}" ${v?'checked':''}>${l}</label>`,
 sel:(id,l,v,o)=>`<div><label>${l}</label><select id="${id}">${o.map(([k,t])=>`<option value="${k}" ${k==v?'selected':''}>${t}</option>`).join('')}</select></div>`};
const V=id=>$(id).value.trim(),N=id=>parseFloat(String($(id).value).replace(',','.')),B=id=>$(id).checked;
function netFields(p,n){return F.sel(p+'dhcp','Adres IP',n.dhcp?1:0,[[1,'automatycznie (DHCP)'],[0,'statyczny']])+
 `<div id="${p}st" class="g2" style="display:${n.dhcp?'none':'grid'}">`+F.txt(p+'ip','Adres IP',n.ip,'192.168.1.50')+F.txt(p+'mask','Maska',n.mask||'255.255.255.0')+
 F.txt(p+'gw','Brama',n.gw)+F.txt(p+'dns1','DNS 1',n.dns1)+F.txt(p+'dns2','DNS 2',n.dns2)+'</div>'}
function netBind(p){$(p+'dhcp').onchange=()=>$(p+'st').style.display=$(p+'dhcp').value=='1'?'none':'grid'}
function netVal(p){return {dhcp:$(p+'dhcp').value=='1',ip:V(p+'ip'),mask:V(p+'mask'),gw:V(p+'gw'),dns1:V(p+'dns1'),dns2:V(p+'dns2')}}
async function save(obj,msg){const j=await post('/api/v1/config',obj);if(j.reboot){rebootWait('Zapisano ustawienia sieci. Urządzenie uruchamia się ponownie z nowymi ustawieniami.')}else{toast(msg||'Zapisano');await cfgLoad()}}
async function cfgLoad(){C=await (await api('/api/v1/config')).json()}
const TABS=[['siec','Sieć'],['przetworniki','Przetworniki'],['alarmy','Alarmy'],['wyjscia','Wyjścia'],['statystyki','Statystyki'],['czas','Data i czas'],['logi','Logi'],['chmura','Chmura'],['mail','Powiadomienia'],['modbus','Modbus'],['api','API'],['konto','Konto'],['system','System']];
async function settingsShow(tab){window.onStatus=null;if(!C){$('sbody').innerHTML='<div class="card muted">Wczytywanie ustawień…</div>';try{await cfgLoad()}catch(e){$('sbody').innerHTML='<div class="card">Nie udało się wczytać ustawień. <a href="javascript:location.reload()">Odśwież stronę</a></div>';return}}
 $('snav').innerHTML=TABS.map(([k,t])=>`<a href="#ustawienia/${k}" class="${k==tab?'on':''}">${t}</a>`).join('');
 const fn=SET[tab]||SET.siec;$('sbody').innerHTML='';fn($('sbody'))}
const SET={};

SET.siec=el=>{const n=S?S.net:{eth:{},wifi:{},ap:{}};
 el.innerHTML=`<div class="grid"><div class="card"><h2>Ethernet</h2><div class="live" id="ethl"></div>${F.chk('een','Ethernet włączony',C.eth.en)}${netFields('e_',C.eth.net)}
 <div class="btns"><button class="btn" id="esv">Zapisz</button></div></div>
 <div class="card"><h2>WiFi (klient)</h2><div class="live" id="wfl"></div>${F.chk('wen','Łącz z siecią WiFi',C.wifi.en)}
 <div class="btns"><button class="btn sec sm" id="wsc">Szukaj sieci</button></div><div class="wifil" id="wlist"></div>
 ${F.txt('wss','Nazwa sieci (SSID)',C.wifi.ssid)}${F.pw('wpw','Hasło sieci',C.wifi.hasPass?'•••••• (bez zmian)':'')}${netFields('w_',C.wifi.net)}
 <div class="btns"><button class="btn" id="wsv">Połącz i zapisz</button></div></div>
 <div class="card"><h2>Access Point</h2>${F.sel('apm','Tryb',C.ap.mode,[[0,'zawsze włączony'],[1,'tylko awaryjnie (brak WiFi i Ethernetu przez 60 s)'],[2,'wyłączony']])}
 ${F.txt('aps','Nazwa sieci (SSID)',C.ap.ssid)}${F.pw('app','Hasło (min. 8 znaków)','•••••• (bez zmian)')}${F.num('apc','Kanał (1–13)',C.ap.channel,1)}
 <p class="muted" style="font-size:13px">Adres urządzenia w sieci AP: 192.168.4.1. Po połączeniu z WiFi AP pracuje na kanale routera.</p>
 <div class="btns"><button class="btn" id="asv">Zapisz</button></div></div></div>
 <p class="muted" style="font-size:13px">Zapis ustawień sieci uruchamia urządzenie ponownie. Jeśli adres się zmieni, nowy adres IP jest widoczny na wyświetlaczu (ekran sieci) i przez sieć AP.</p>`;
 netBind('e_');netBind('w_');
 window.onStatus=s=>{const e=s.net.eth,w=s.net.wifi;$('ethl')&&($('ethl').innerHTML=`Łącze: <b>${e.link?e.speed+' Mb/s':'brak kabla'}</b><br>IP: <b>${e.ip||'—'}</b>${e.gw?'<br>Brama: <b>'+e.gw+'</b>':''}<br>MAC: <b>${e.mac||'—'}</b>`);
  $('wfl')&&($('wfl').innerHTML=w.en?`Stan: <b>${w.ip?'połączono z '+esc(w.ssid):'łączenie z '+esc(w.ssid)+'…'}</b>${w.ip?'<br>IP: <b>'+w.ip+'</b><br>Sygnał <b>'+w.rssi+' dBm</b>':''}`:'WiFi wyłączone')};
 if(S)window.onStatus(S);
 $('esv').onclick=()=>{if(confirm('Zapisać ustawienia Ethernetu i uruchomić urządzenie ponownie?'))save({eth:{en:B('een'),net:netVal('e_')}})};
 $('wsv').onclick=()=>{const w={en:B('wen'),ssid:V('wss'),net:netVal('w_')};if(V('wpw'))w.pass=$('wpw').value;if(confirm('Zapisać ustawienia WiFi i uruchomić urządzenie ponownie?'))save({wifi:w})};
 $('asv').onclick=()=>{const a={mode:+V('apm'),ssid:V('aps'),channel:+V('apc')};if($('app').value)a.pass=$('app').value;if(confirm('Zapisać ustawienia Access Pointa i uruchomić urządzenie ponownie?'))save({ap:a})};
 $('wsc').onclick=async()=>{$('wlist').innerHTML='<div class="muted">Szukam sieci…</div>';await api('/api/v1/wifi/scan?start=1');
  for(let k=0;k<20;k++){await new Promise(r=>setTimeout(r,1000));const j=await (await api('/api/v1/wifi/scan')).json();if(!j.running){
   const l=(j.list||[]).sort((a,b)=>b.rssi-a.rssi);$('wlist').innerHTML=l.length?l.map(x=>`<div data-s="${esc(x.ssid)}"><span>${x.open?'':'🔒 '}${esc(x.ssid)}</span><span class="muted">${x.rssi} dBm · kanał ${x.ch}</span></div>`).join(''):'<div class="muted">Nie znaleziono sieci</div>';
   $('wlist').querySelectorAll('[data-s]').forEach(d=>d.onclick=()=>{$('wss').value=d.dataset.s;$('wen').checked=true;$('wpw').focus()});return}}
  $('wlist').innerHTML='<div class="muted">Skanowanie trwa zbyt długo</div>'}};

const SHAPES=[[0,'walec leżący'],[1,'walec stojący'],[2,'prostopadłościan'],[3,'tabela cm → litry']];
function volCalc(t,cm){const a=t.dimA,b=t.dimB;cm=Math.max(0,cm);if(t.shape==0){const r=a/2,h=Math.min(cm,a);return (r*r*Math.acos((r-h)/r)-(r-h)*Math.sqrt(Math.max(0,2*r*h-h*h)))*b/1000}
 if(t.shape==1)return Math.PI*(a/2)**2*cm/1000;if(t.shape==2)return a*b*cm/1000;const tb=t.table||[];if(tb.length<2)return 0;if(cm<=tb[0][0])return tb[0][1];
 for(let k=1;k<tb.length;k++)if(cm<=tb[k][0])return tb[k-1][1]+(cm-tb[k-1][0])*(tb[k][1]-tb[k-1][1])/(tb[k][0]-tb[k-1][0]);return tb[tb.length-1][1]}
SET.przetworniki=el=>{const t=C.tanks[0],i=0;el.innerHTML=`<div class="grid"><div class="card"><h2>Przetwornik zbiornika</h2>
 ${F.txt('tn0','Nazwa',t.name)}
 <p class="muted" style="font-size:12px">Wejście A4, sygnał 4–20 mA (rezystor pomiarowy 150 Ω na stałe).</p>
 <div class="g2">${F.num('tdn0','Gęstość cieczy [kg/m³] – woda 1000, olej napędowy ok. 840, benzyna ok. 740',t.density??1000)}${F.num('tsm0','Dodatkowe wygładzanie [%]',t.smooth,1)}</div>
 <div class="live" id="tl0"></div>
 <h2 style="margin-top:14px;font-size:15px">Zakres czujnika (słup wody)</h2>
 <div class="g2">${F.num('tminx0','Punkt MIN – prąd [mA]',t.minX)}${F.num('tminc0','Punkt MIN – słup wody [cm H₂O]',t.minCm)}
 ${F.num('tmaxx0','Punkt MAX – prąd [mA]',t.maxX)}${F.num('tmaxc0','Punkt MAX – słup wody [cm H₂O]',t.maxCm)}</div>
 <p class="muted" style="font-size:12px">Wpisz zakres z tabliczki czujnika, np. 4 mA = 0 cm H₂O, 20 mA = 200 cm H₂O. Poziom cieczy = słup wody × 1000 / gęstość + przesunięcie sondy.</p>
 <h2 style="margin-top:14px;font-size:15px">Kalibracja</h2>
 <div class="g2">${F.num('tlvl0','Aktualny poziom cieczy (zmierzony miarką) [cm]','')}<div style="display:flex;align-items:flex-end"><button class="btn" onclick="calib(0,'level')">Kalibruj</button></div></div>
 <p class="muted" style="font-size:12px">Zmierz poziom w zbiorniku, wpisz wartość w cm i kliknij „Kalibruj” – urządzenie poprawi przesunięcie sondy tak, żeby odczyt był równy pomiarowi. Zakres czujnika i gęstość zostają bez zmian (ustaw je wcześniej).</p>
 <details style="margin-top:6px"><summary class="muted" style="cursor:pointer;font-size:13px">Kalibracja dwupunktowa (zaawansowane)</summary>
 <div class="btns"><button class="btn sec sm" onclick="calib(0,'min')">Ustaw jako punkt MIN</button><button class="btn sec sm" onclick="calib(0,'max')">Ustaw jako punkt MAX</button></div>
 <p class="muted" style="font-size:12px">Gdy odczyt rozjeżdża się przy innym poziomie: przy niskim poziomie wpisz pomiar i kliknij „MIN”, przy wysokim – „MAX”. Punkty są zapisywane jako słup wody.</p></details>
 <div class="g2">${F.num('tof0','Przesunięcie montażowe sondy [cm]',t.offset)}${F.num('th0','Wysokość zbiornika (100 %) [cm]',t.height)}</div>
 <h2 style="margin-top:14px;font-size:15px">Litry</h2>${F.chk('tve0','Przeliczaj na litry',t.volEn)}
 <div id="tvb0">${F.sel('tsp0','Kształt zbiornika',t.shape,SHAPES)}<div class="g2" id="tdim0"></div>
 <div id="ttb0"><label>Tabela: w każdej linii „cm;litry” (min. 2 punkty)</label><textarea id="ttt0" rows="5" style="width:100%;background:#0d1626;color:var(--txt);border:1px solid var(--line);border-radius:10px;padding:8px">${(t.table||[]).map(p=>p[0]+';'+p[1]).join('\n')}</textarea></div>
 <div class="live" id="tcap0"></div></div>
 <div class="btns"><button class="btn" onclick="saveTank(0)">Zapisz</button></div></div>
 <div class="card"><h2>Kalibracja prądu (tabela)</h2><div class="live" id="calst">Wczytywanie…</div>
 <p class="muted" style="font-size:12px">Plik JSON z pomiaru wejścia A4 wzorcowym miernikiem (typ „monitorup-kalibracja-mA”, do ${24} punktów). Tabela poprawia odczyt prądu w całym zakresie; zakres czujnika i gęstość działają na poprawionym prądzie. Zapisywana osobno od ustawień (pamięć + kopia w EEPROM) – aktualizacja oprogramowania jej nie kasuje.</p>
 <input type="file" id="calf" accept=".json,application/json" style="display:none">
 <div class="btns"><button class="btn sec" id="calimp">Wczytaj plik kalibracji</button><button class="btn sec" id="calexp">Pobierz bieżącą</button><button class="btn sec" id="calclr">Usuń tabelę</button></div></div></div>`;
 const dims=()=>{const s=+V('tsp0');const d=$('tdim0');const cur={a:$('tda0')?N('tda0'):t.dimA,b:$('tdb0')?N('tdb0'):t.dimB};
  d.innerHTML=s==0?F.num('tda0','Średnica wewnętrzna [cm]',cur.a)+F.num('tdb0','Długość [cm]',cur.b):s==1?F.num('tda0','Średnica wewnętrzna [cm]',cur.a):s==2?F.num('tda0','Długość [cm]',cur.a)+F.num('tdb0','Szerokość [cm]',cur.b):'';
  $('ttb0').style.display=s==3?'':'none';$('tvb0').style.display=B('tve0')?'':'none';d.querySelectorAll('input').forEach(x=>x.oninput=cap);cap()};
 const cap=()=>{const o=tankForm(0);$('tcap0').innerHTML=`Pojemność całkowita: <b>${fc(volCalc(o,o.shape==0?o.dimA:o.height),0)} l</b>`};
 $('tsp0').onchange=dims;$('tve0').onchange=dims;$('ttt0').oninput=cap;$('th0').oninput=cap;dims();
 const calShow=async()=>{try{const c=await (await api('/api/v1/calib/ma')).json();const n=(c.punkty||[]).length;
  $('calst').innerHTML=n?`Tabela: <b>${n} punktów</b>${c.data?' · pomiar <b>'+esc(c.data)+'</b>':''}${c.wzorzec?' · wzorzec <b>'+esc(c.wzorzec)+'</b>':''} · źródło <b>${esc(c.zrodlo||'')}</b><br>Zakres: ${fc(c.punkty[0][1],2)}–${fc(c.punkty[n-1][1],2)} mA`:'Brak tabeli – prąd liczony ze wzoru: napięcie / 150 Ω.'}catch(e){$('calst').textContent='Nie udało się odczytać tabeli'}};
 calShow();
 $('calimp').onclick=()=>$('calf').click();
 $('calf').onchange=async()=>{const f=$('calf').files[0];if(!f)return;let j;try{j=JSON.parse(await f.text())}catch(e){toast('To nie jest poprawny plik JSON',1);return}
  const n=(j.punkty||[]).length;if(!confirm(`Wczytać tabelę kalibracji (${n} punktów${j.data?', pomiar '+j.data:''})? Zastąpi obecną.`))return;
  try{const r=await post('/api/v1/calib/ma',j);toast(r.warn?'Wczytano ('+r.warn+')':'Wczytano tabelę kalibracji: '+r.n+' punktów',!!r.warn);calShow()}catch(e){}$('calf').value=''};
 $('calexp').onclick=async()=>{const c=await (await api('/api/v1/calib/ma')).json();if(!(c.punkty||[]).length){toast('Brak tabeli do pobrania',1);return}
  const a=document.createElement('a');a.href=URL.createObjectURL(new Blob([JSON.stringify(c,null,1)],{type:'application/json'}));a.download='kalibracja-A4-'+(S&&S.net&&S.net.ap?S.net.ap.ssid:'MonitorUp')+'.json';a.click()};
 $('calclr').onclick=async()=>{if(!confirm('Usunąć tabelę kalibracji prądu? Prąd będzie liczony ze wzoru napięcie / 150 Ω.'))return;await post('/api/v1/calib/ma/clear',{});toast('Usunięto tabelę kalibracji');calShow()};
 window.onStatus=s=>{const a=s.tanks[0],e=$('tl0');if(e)e.innerHTML=`Na żywo: napięcie <b>${fc(a.v,3)} V</b> · prąd <b>${fc(a.mA,2)} mA</b>${a.cal?' (z tabeli kalibracji)':''} · poziom <b>${a.valid?fc(a.cm,1)+' cm':ST[a.state]}</b>`};
 if(S)window.onStatus(S)};
function tankForm(i){const s=+V('tsp'+i);const tb=V('ttt'+i).split('\n').map(l=>l.split(/[;\t]/).map(x=>parseFloat(x.replace(',','.')))).filter(p=>p.length>=2&&!isNaN(p[0])&&!isNaN(p[1])).sort((a,b)=>a[0]-b[0]);
 return {name:V('tn'+i),density:N('tdn'+i),smooth:+V('tsm'+i),minX:N('tminx'+i),minCm:N('tminc'+i),maxX:N('tmaxx'+i),maxCm:N('tmaxc'+i),
 offset:N('tof'+i),height:N('th'+i),volEn:B('tve'+i),shape:s,dimA:$('tda'+i)?N('tda'+i):C.tanks[i].dimA,dimB:$('tdb'+i)?N('tdb'+i):C.tanks[i].dimB,table:tb}}
window.saveTank=i=>{const t=C.tanks.map(()=>({}));t[i]=tankForm(i);save({tanks:t},'Zapisano ustawienia przetwornika')};
window.calib=async(i,p)=>{const cm=N('tlvl'+i);if(isNaN(cm)){toast('Wpisz zmierzony poziom cieczy [cm]',1);return}
 if(p=='level'){if(!confirm(`Skalibrować: aktualny poziom = ${fc(cm,1)} cm?`))return;const j=await post('/api/v1/calibrate',{tank:i,point:'level',cm});
  toast(`Skalibrowano: ${fc(j.before,1)} → ${fc(j.after,1)} cm (przesunięcie sondy ${fc(j.offset,1)} cm)`);await cfgLoad();settingsShow('przetworniki');return}
 if(!confirm(`Zapisać bieżący odczyt jako punkt ${p.toUpperCase()} = ${cm} cm cieczy (gęstość ${fc(C.tanks[0].density??1000,0)} kg/m³)?`))return;const j=await post('/api/v1/calibrate',{tank:i,point:p,cm});
 toast(`Zapisano punkt ${p.toUpperCase()}: ${fc(j.x,3)} mA → ${fc(j.water,1)} cm H₂O`);await cfgLoad();settingsShow('przetworniki')};

const ALMODES=[[1,'Zbiornik ppoż. wody'],[2,'Zbiornik ppoż. paliwa'],[0,'Własne']];
SET.alarmy=el=>{const t=C.tanks[0];const pc=t.pct||[10,20,95];el.innerHTML=`<div class="grid"><div class="card"><h2>${esc(t.name)}</h2>
 ${F.sel('amo0','Tryb alarmu',t.alarmMode??0,ALMODES)}
 <div class="g3">${F.num('ac0','Poziom krytyczny ≤ [%]',pc[0])}${F.num('am0','Poziom minimalny ≤ [%]',pc[1])}${F.num('ah0','Przepełnienie ≥ [%]',pc[2])}</div>
 <div class="live" id="acm0"></div>
 <div class="g2">${F.num('ahy0','Histereza [cm]',t.hyst)}${F.num('ad0','Opóźnienie alarmu [s]',t.delay,1)}</div>
 <div class="g2">${F.num('aht0','Wysokość zbiornika (100 %) [cm]',t.height)}<div></div></div>
 <p class="muted" style="font-size:12px">Progi w % wysokości zbiornika. Zbiorniki ppoż. mają progi stałe (zbiornik powinien być stale pełny); „Własne” – wpisz progi: krytyczny &lt; minimalny &lt; za duży ≤ 100 %.</p></div>
 <div class="card"><h2>Sygnalizator akustyczny i kasowanie alarmu</h2>
 <p class="muted" style="font-size:13px">OSTRZEŻENIE (WY2): ciągłe – poziom minimalny, przerywane – awaria czujnika. ALARM (WY3): ciągłe – poziom krytyczny, przerywane – przepełnienie, przerywane szybkie – nagły spadek poziomu.</p>
 <p class="muted" style="font-size:13px">Sygnalizator akustyczny (WY4) włącza się przy stanach ALARM (poziom krytyczny, przepełnienie, nagły spadek poziomu) i przy awarii czujnika – w rytmie migającej kontrolki (poziom krytyczny: sygnał ciągły). Kasowanie: przycisk KASOWANIE ALARMU na wejściu <b>DI1</b>, a także strona, Modbus, chmura Zdalio, API. Kontrolki świecą do ustąpienia przyczyny; nagły spadek poziomu trwa do skasowania – skasowanie kończy ten stan i przywraca wskazanie aktualnego poziomu.</p>
 ${F.num('arm','Przypomnienie: ponowne włączenie sygnalizatora po [min] od skasowania (0 = wyłączone)',C.alarm.reminderMin,1)}</div></div>
 <div class="btns"><button class="btn" id="asv2">Zapisz</button></div>`;
 const PR={1:(t.presets||[])[0],2:(t.presets||[])[1]};
 const amode=()=>{const m=+V('amo0');if(m&&PR[m])[['ac0',0],['am0',1],['ah0',2]].forEach(([id,k])=>$(id).value=PR[m][k]);
  ['ac0','am0','ah0'].forEach(id=>$(id).disabled=!!m);acm()};
 const acm=()=>{const h=N('aht0');$('acm0').innerHTML=h>0?`Przy wysokości ${fc(h,0)} cm: poziom krytyczny ≤ <b>${fc(N('ac0')*h/100,1)} cm</b> · poziom minimalny ≤ <b>${fc(N('am0')*h/100,1)} cm</b> · przepełnienie ≥ <b>${fc(N('ah0')*h/100,1)} cm</b>`:'Podaj wysokość zbiornika'};
 $('amo0').onchange=amode;['ac0','am0','ah0','aht0'].forEach(id=>$(id).oninput=acm);amode();
 $('asv2').onclick=()=>{const m=+V('amo0');const o={alarmMode:m,hyst:N('ahy0'),delay:+V('ad0'),height:N('aht0')};if(!m)o.pct=[N('ac0'),N('am0'),N('ah0')];
  save({tanks:[o,{}],alarm:{reminderMin:+V('arm')}})}};

const FAULTS=[[1,'awaria czujnika (przetwornik odłączony / prąd poza 3,6–21 mA)'],[2,'przetwornik A/C ADS1115 nie odpowiada'],[4,'brak lub błąd karty SD'],[8,'czas nieustawiony (RTC i NTP)'],[16,'brak sieci (Ethernet i WiFi)'],[32,'chmura włączona, ale brak połączenia dłużej niż ustawiony czas (zakładka Chmura)'],[64,'ekspander wyjść PCF8575 nie odpowiada']];
const OUTFIX=[['WY1','STAN NORMALNY – kontrolka zielona','stan normalny – praca bez zakłóceń'],['WY2','OSTRZEŻENIE – kontrolka pomarańczowa','światło ciągłe: poziom minimalny · przerywane (1× na sekundę): awaria czujnika'],
 ['WY3','ALARM – kontrolka czerwona','światło ciągłe: poziom krytyczny · przerywane (1× na sekundę): przepełnienie · przerywane szybkie (4× na sekundę): nagły spadek poziomu'],
 ['WY4','Sygnalizator akustyczny','stany ALARM i awaria czujnika, w rytmie migającej kontrolki (poziom krytyczny – sygnał ciągły); przy poziomie minimalnym nie działa; kasowanie przyciskiem (DI1)'],['WY5','Przekaźnik usterki zbiorczej','zasilony, gdy brak usterki; usterka lub brak zasilania = przekaźnik puszczony (styki zwarte)'],
 ['WY6–WY8','—','nieużywane']];
SET.wyjscia=el=>{const a=C.alarm;el.innerHTML=`<div class="card"><h2>Wyjścia (przypisanie stałe)</h2><div style="overflow:auto"><table><tr><th>Wyjście</th><th>Funkcja</th><th>Kiedy włączone</th><th>Teraz</th></tr>`+
 OUTFIX.map(([o,f,w],k)=>`<tr><td>${o}</td><td>${f}</td><td class="muted">${w}</td><td id="ol${k}">—</td></tr>`).join('')+`</table></div>
 <p class="muted" style="font-size:12px">Sygnalizacja jak na nakładce panelu. <b>STAN NORMALNY</b> – praca bez zakłóceń. <b>OSTRZEŻENIE</b>: ciągłe – poziom minimalny (zaplanować uzupełnienie), przerywane – awaria czujnika (wezwać serwis). <b>ALARM</b>: ciągłe – poziom krytyczny (uzupełnić zbiornik), przerywane – przepełnienie (wstrzymać napełnianie), przerywane szybkie – nagły spadek poziomu (sprawdzić szczelność). Sygnalizator akustyczny pracuje w rytmie migającej kontrolki przy stanach ALARM i awarii czujnika. Wejście DI1: przycisk KASOWANIE ALARMU.</p>
 <div class="btns"><button class="btn sec" id="otst">Test wyjść teraz</button></div></div>
 <div class="card" style="margin-top:16px"><h2>Usterka zbiorcza (WY5) – co ją wywołuje</h2><p class="muted" style="font-size:13px">Przekaźnik WY5 puszcza, gdy wystąpi którakolwiek z zaznaczonych przyczyn. Kolor kropki: stan teraz.</p>
 ${FAULTS.map(([b,t])=>`<label class="chk" style="display:flex;align-items:center;gap:8px;margin:6px 0;cursor:pointer"><input type="checkbox" id="fm${b}" ${(a.faultMask??7)&b?'checked':''} style="width:auto"><i class="dot" id="fd${b}"></i>${t}</label>`).join('')}
 <div class="btns"><button class="btn" id="fsv">Zapisz</button></div></div>
 <div class="card" style="margin-top:16px"><h2>Test wyjść przy starcie</h2>${F.chk('bte','Test przy włączeniu zasilania',a.bootTest)}
 <label>Wyjścia w teście</label><div class="outs">${[0,1,2,3,4].map(k=>`<label class="o" style="cursor:pointer"><input type="checkbox" id="bm${k}" ${a.bootMask>>k&1?'checked':''} style="width:auto"> WY${k+1}</label>`).join('')}</div>
 <div class="g2">${F.num('bms','Czas na wyjście [ms]',a.bootMs,100)}<div>${F.chk('bss','Pomijaj po restarcie programowym (watchdog, aktualizacja)',a.bootSkipSw)}</div></div>
 <div class="btns"><button class="btn" id="bsv">Zapisz</button></div></div>`;
 window.onStatus=s=>{for(let k=0;k<5;k++){const e=$('ol'+k);if(e)e.textContent=s.outLvl[k]?'wł.':'wył.'}const e5=$('ol5');if(e5)e5.textContent='—';
  const b=$('ol3');if(b&&s.buzzMuted)b.textContent='wyciszony';FAULTS.forEach(([b])=>{const d=$('fd'+b);if(d)d.className='dot '+((s.fault&b)?'r':'g')})};
 $('fsv').onclick=()=>save({alarm:{faultMask:FAULTS.reduce((m,[b])=>m|(B('fm'+b)?b:0),0)}});if(S)window.onStatus(S);
 $('otst').onclick=async()=>{await post('/api/v1/outputs',{test:true});toast('Test wyjść uruchomiony')};
 $('bsv').onclick=()=>{let m=0;for(let k=0;k<5;k++)if(B('bm'+k))m|=1<<k;save({alarm:{bootTest:B('bte'),bootMask:m,bootMs:+V('bms'),bootSkipSw:B('bss')}})}};

SET.statystyki=el=>{el.innerHTML='<div class="grid">'+C.tanks.map((t,i)=>!t.en?'':`<div class="card"><h2>${esc(t.name)}</h2>
 ${F.num('sr'+i,'Tankowanie: wzrost o ≥ [cm] w 15 min',t.refill)}
 <h2 style="margin-top:14px;font-size:15px">Alarm nagłego spadku (wyciek / kradzież)</h2>${F.chk('sd'+i,'Włączony',t.dropEn)}
 <div class="g2">${F.num('sdc'+i,'Spadek o ≥ [cm]',t.dropCm)}${F.num('sdm'+i,'w czasie [min]',t.dropMin,1)}</div>
 ${F.chk('sn'+i,'Okno nocne (czulszy próg)',t.nightEn)}<div class="g3">${F.num('snf'+i,'Od godziny',t.nightFrom,1)}${F.num('snt'+i,'Do godziny',t.nightTo,1)}${F.num('snc'+i,'Spadek o ≥ [cm]',t.nightCm)}</div></div>`).join('')+'</div><div class="btns"><button class="btn" id="ssv">Zapisz</button></div>';
 $('ssv').onclick=()=>save({tanks:C.tanks.map((t,i)=>!t.en?{}:({refill:N('sr'+i),dropEn:B('sd'+i),dropCm:N('sdc'+i),dropMin:+V('sdm'+i),
  nightEn:B('sn'+i),nightFrom:+V('snf'+i),nightTo:+V('snt'+i),nightCm:N('snc'+i)}))})};

SET.czas=el=>{const t=C.time;el.innerHTML=`<div class="grid"><div class="card"><h2>Data i czas</h2><div class="live" id="tml"></div>
 <div class="btns"><button class="btn sec" id="tbr">Ustaw czas z przeglądarki</button><button class="btn sec" id="tns">Synchronizuj NTP teraz</button></div>
 <label>Ręcznie</label><div class="row"><input type="datetime-local" id="tman"><button class="btn sec" id="tms" style="flex:0">Ustaw</button></div></div>
 <div class="card"><h2>Synchronizacja NTP</h2>${F.chk('tne','Synchronizuj z serwerem NTP',t.ntp)}${F.txt('ts1','Serwer NTP',t.server)}${F.txt('ts2','Serwer zapasowy',t.server2)}
 ${F.num('tin','Synchronizuj co [min]',t.intervalMin,1)}<p class="muted" style="font-size:12px">Strefa czasowa: Polska (CET/CEST, automatyczny czas letni). Zegar DS3231 z baterią podtrzymuje czas bez sieci.</p>
 <div class="btns"><button class="btn" id="tsv">Zapisz</button></div></div></div>`;
 window.onStatus=s=>{const e=$('tml');if(e)e.innerHTML=`Czas urządzenia: <b>${s.timeOk?new Date(s.t*1000).toLocaleString('pl-PL'):'nieustawiony'}</b><br>Źródło: <b>${esc(s.timeSrc)}</b><br>Przeglądarka: <b>${new Date().toLocaleString('pl-PL')}</b>`};if(S)window.onStatus(S);
 $('tbr').onclick=tsync;$('tns').onclick=async()=>{await post('/api/v1/time/sync');toast('Wysłano żądanie synchronizacji NTP')};
 $('tms').onclick=async()=>{const v=$('tman').value;if(!v)return;await post('/api/v1/time',{epoch:Math.floor(new Date(v).getTime()/1000),src:'ręcznie'});toast('Ustawiono czas')};
 $('tsv').onclick=()=>save({time:{ntp:B('tne'),server:V('ts1'),server2:V('ts2'),intervalMin:+V('tin')}})};

SET.logi=el=>{el.innerHTML=`<div class="card" style="max-width:560px"><h2>Logi na karcie SD</h2>${F.num('lgi','Zapis pomiarów co [min] (1–60)',C.logs.intervalMin,1)}
 ${F.num('lgr','Przechowuj pliki przez [dni]',C.logs.retentionDays,1)}<p class="muted" style="font-size:12px">Pliki dzienne /logs/RRRR/MM/RRRR-MM-DD.csv (separator ;, przecinek dziesiętny – otwierają się w Excelu). Dodatkowy wpis przy każdej zmianie stanu alarmu. Przy &lt; 10 % wolnego miejsca najstarsze pliki są usuwane.</p>
 <div class="btns"><button class="btn" id="lgs">Zapisz</button><button class="btn red" id="lgc">Usuń wszystkie logi</button></div></div>
 <div class="card" style="max-width:560px;margin-top:16px"><h2>Test karty SD</h2><p class="muted" style="font-size:13px">Sprawdza montowanie (20/10/4/1 MHz), typ i pojemność karty oraz zapis i odczyt pliku testowego.</p><div class="live" style="line-height:1.6"><b>Jak urządzenie pilnuje karty</b><br>Zamontowana karta jest sprawdzana co 10 s, a także przy każdym zapisie.<br>Bez karty urządzenie próbuje ją zamontować co 30 s.<br><b>Wyjęcie w trakcie pracy:</b> wykrycie w ciągu ok. 10 s albo przy najbliższym zapisie; zdarzenie „Utracono kartę SD”. Pomiar, alarmy, wyjścia i wykres 24 h (pamięć PSRAM) działają dalej. Pomiary z czasu bez karty nie trafiają do logów; może przepaść ostatni wiersz zapisywany w chwili wyjęcia. Po włożeniu karta montuje się sama (do 30 s).<br><b>Uszkodzona partycja lub karta niesformatowana:</b> karta traktowana jak brak karty, ponowne próby co 30 s. Urządzenie nie formatuje karty samo – sformatuj ją w komputerze jako FAT32.<br><b>Pełna karta:</b> stare logi są kasowane według ustawień rotacji (dni albo &lt; 10 % wolnego miejsca).<br>Brak karty może włączać usterkę zbiorczą (Ustawienia → Wyjścia).</div><div class="btns"><button class="btn sec" id="sdt">Testuj kartę</button></div><div class="live" id="sdr" style="display:none"></div></div>`;
 $('sdt').onclick=async()=>{$('sdr').style.display='';$('sdr').textContent='Testuję…';const r=await post('/api/v1/sd/test');
  $('sdr').innerHTML=`<b>${esc(r.result)}</b><br>Pin wykrywania karty (GPIO5): <b>${r.cdPin}</b><br>Montowanie: <b>${r.mounted?'OK ('+r.freqMHz+' MHz, '+r.mountMs+' ms)':'błąd ('+r.mountMs+' ms)'}</b>`+(r.mounted?`<br>Typ: <b>${r.type}</b><br>Karta: <b>${r.cardMB} MB</b><br>System plików: <b>${r.totalMB} MB</b>, zajęte <b>${r.usedMB} MB</b><br>Zapis: <b>${r.write?'OK':'BŁĄD'}</b><br>Odczyt: <b>${r.read?'OK':'BŁĄD'}</b> (${r.rwMs} ms)`:'')};
 $('lgs').onclick=()=>save({logs:{intervalMin:+V('lgi'),retentionDays:+V('lgr')}});
 $('lgc').onclick=async()=>{if(confirm('Usunąć WSZYSTKIE logi, dziennik zdarzeń i statystyki z karty SD? Tej operacji nie można cofnąć.')){await post('/api/v1/logs/clear');toast('Usunięto logi')}}};

SET.chmura=el=>{const c=C.cloud,s0=S&&S.cloud||{};
 const CMD={'sys/info':'odczyt danych urządzenia','sys/log':'odczyt dziennika','tank/ack':'kasowanie alarmu','sys/reboot':'restart','sys/ota':'aktualizacja programu','sys/rotate':'wymiana hasła chmury'};
 const live=s=>{const x=s.cloud||{};let h=`Stan: <b>${esc(x.msg||'—')}</b>`;
  h+=`<br>ID urządzenia (do dodania w Zdalio): <b>${esc(x.hw||'—')}</b>`+(x.host?`<br>Serwer: <b>${esc(x.host)}:${x.port}</b> (z danych fabrycznych)`:'')+
  (x.since?`<br>Połączono od: <b>${new Date(x.since*1000).toLocaleString('pl-PL')}</b>`:'')+
  `<br>Wysłane wiadomości: <b>${x.sent||0}</b> · zdarzenia czekające na potwierdzenie: <b>${x.buf||0}</b>${x.lost?` · utracone: <b>${x.lost}</b>`:''}`+
  `<br>Konfiguracja z chmury: <b>${x.cfgRev?'wersja '+x.cfgRev:'brak'}</b> · najstarsza wersja do cofnięcia: <b>${esc(x.fwMin||'')}</b>`;
  $('cll')&&($('cll').innerHTML=h);
  const t=(x.cmds||[]).map(k=>`<tr><td>${k.t>100000?new Date(k.t*1000).toLocaleString('pl-PL'):'—'}</td><td>${esc(CMD[k.name]||k.name)}</td><td>${esc(k.res)}</td></tr>`).join('');
  $('clc')&&($('clc').innerHTML=t||'<tr><td colspan="3" class="muted">brak</td></tr>')};
 el.innerHTML=`<div class="grid"><div class="card"><h2>Połączenie z chmurą Zdalio</h2><div class="live" id="cll"></div>
 ${s0.id===false?'<p class="muted" style="font-size:13px">Sterownik nie ma danych chmury (nie został zaprogramowany na stanowisku produkcyjnym) – połączenia nie da się włączyć.</p>':''}
 ${F.chk('cle','Połączenie z chmurą (wysyłanie danych i polecenia z aplikacji Zdalio)',c.en)}
 ${F.num('clf','Usterka zbiorcza po [min] bez połączenia',c.faultMin,1)}
 <div class="btns"><button class="btn" id="cls">Zapisz</button></div></div>
 <div class="card"><h2>Co robi chmura</h2><p class="muted" style="font-size:13px;line-height:1.6">Po włączeniu sterownik łączy się szyfrowanym połączeniem wychodzącym (TLS) z serwerem Zdalio i wysyła: stan połączenia, pomiary (domyślnie co 60 s) oraz wszystkie wpisy dziennika zdarzeń, w tym alarmy.<br>
 Z aplikacji Zdalio można tylko to, co pozwala ta strona: odczyt danych i dziennika, kasowanie alarmu, restart, aktualizację programu (tylko pliki podpisane kluczem MonitorUp.pl, także powrót do wcześniejszej wersji) i wybrane ustawienia (nazwa, progi i opóźnienia alarmów, histereza, nagły spadek, odbiorcy e-mail).<br>
 Chmura <b>nie może</b> sterować wyjściami, wyłączać alarmów ani zmieniać sieci, haseł i kalibracji. Każde polecenie z chmury trafia do dziennika zdarzeń.<br>
 Sieć obiektu musi pozwalać na połączenie wychodzące do serwera chmury (port podany wyżej) oraz HTTPS (443) do pobierania aktualizacji.<br>Integracja z BMS: Modbus TCP i API HTTP (bez zmian).</p></div>
 <div class="card"><h2>Ostatnie polecenia z chmury</h2><table><thead><tr><th>Czas</th><th>Polecenie</th><th>Wynik</th></tr></thead><tbody id="clc"></tbody></table></div></div>`;
 if(S)live(S);window.onStatus=live;
 $('cls').onclick=async()=>{const en=B('cle');try{if(en!==!!c.en){await post('/api/v1/cloud',{en})}await save({cloud:{faultMin:+V('clf')}},en?'Zapisano – łączenie z chmurą':'Zapisano')}catch(e){}}};

SET.mail=el=>{const m=C.mail;const K=[[1,'Poziom krytyczny'],[2,'Przepełnienie'],[4,'Nagły spadek poziomu'],[8,'Awaria czujnika'],[16,'Poziom minimalny'],[32,'Powrót do stanu normalnego'],[64,'Skasowanie alarmu'],[128,'Usterka zbiorcza'],[256,'Raport dzienny']];
 el.innerHTML=`<div class="grid"><div class="card"><h2>Serwer poczty (SMTP)</h2><div class="live">Ostatnia wysyłka: <b>${esc(S&&S.mailMsg||'—')}</b></div>
 ${F.chk('mle','Powiadomienia e-mail włączone',m.en)}<div class="g2">${F.txt('mlh','Serwer SMTP',m.host,'smtp.firma.pl')}${F.num('mlp','Port',m.port,1)}
 ${F.sel('mls','Szyfrowanie',m.sec,[[1,'SSL/TLS (port 465)'],[2,'STARTTLS (port 587)'],[0,'bez szyfrowania (port 25)']])}${F.txt('mlu','Użytkownik (login)',m.user)}
 ${F.pw('mlw','Hasło',m.hasPass?'•••••• (bez zmian)':'')}${F.txt('mlf','Adres nadawcy',m.from,'alarmy@firma.pl')}${F.txt('mln','Nazwa nadawcy',m.fromName)}
 ${F.num('mld','Raport dzienny o godzinie',m.dailyHour,1)}${F.num('mlg','Ten sam rodzaj zdarzenia najwyżej raz na [min]',m.gapMin,1)}</div>
 ${F.chk('mlv','Sprawdzaj certyfikat serwera',m.verify)}
 <p class="muted" style="font-size:12px">Sterownik wymaga połączenia wychodzącego do serwera SMTP (internet lub serwer poczty w sieci lokalnej). Nieudana wysyłka jest ponawiana przez 24 h.</p></div>
 <div class="card"><h2>Odbiorcy i rodzaj powiadomień</h2>${m.rcpt.map((r,i)=>`<div style="${i?'border-top:1px solid #24324d;':''}padding:8px 0">${F.txt('mra'+i,'Odbiorca '+(i+1)+' – adres e-mail',r.addr,'')}
 <div class="g2" style="gap:0 12px">${K.map(([b,t])=>F.chk('mrk'+i+'_'+b,t,r.mask&b)).join('')}</div></div>`).join('')}</div></div>
 <div class="card" style="margin-top:16px;max-width:640px"><h2>Wiadomość testowa</h2><div class="g2">${F.txt('mlt','Adres odbiorcy',(m.rcpt.find(r=>r.addr)||{}).addr||'')}
 <div style="display:flex;align-items:flex-end"><button class="btn sec" id="mltb">Wyślij test</button></div></div>
 <p class="muted" style="font-size:12px">Najpierw zapisz ustawienia serwera. Wynik pojawi się w polu „Ostatnia wysyłka” i w dzienniku zdarzeń.</p></div>
 <div class="btns"><button class="btn" id="mlsv">Zapisz</button></div>`;
 $('mls').onchange=()=>{const v=$('mls').value;$('mlp').value=v=='1'?465:v=='2'?587:25};
 $('mlsv').onclick=()=>{const o={en:B('mle'),host:V('mlh'),port:+V('mlp'),sec:+$('mls').value,user:V('mlu'),from:V('mlf'),fromName:V('mln'),verify:B('mlv'),dailyHour:+V('mld'),gapMin:+V('mlg'),
  rcpt:m.rcpt.map((r,i)=>({addr:V('mra'+i),mask:K.reduce((a,[b])=>a|(B('mrk'+i+'_'+b)?b:0),0)}))};if($('mlw').value)o.pass=$('mlw').value;save({mail:o})};
 $('mltb').onclick=async()=>{try{await post('/api/v1/mail/test',{to:V('mlt')});toast('Wysyłam wiadomość testową…')}catch(e){}}};

SET.modbus=el=>{const m=C.modbus;el.innerHTML=`<div class="card" style="max-width:640px"><h2>Modbus TCP</h2><div class="live">Połączeni klienci: <b>${S?S.mb:0}</b></div>
 ${F.chk('mbe','Serwer Modbus TCP włączony',m.en)}<div class="g2">${F.num('mbp','Port',m.port,1)}${F.num('mbu','Adres urządzenia (Unit ID)',m.unit,1)}</div>
 ${F.chk('mbw','Zezwól na zapis (cewki i rejestry holding)',m.write)}${F.txt('mba','Dozwolone adresy IP (oddzielone przecinkami, puste = wszystkie)',(m.allow||[]).join(', '))}
 <p class="muted" style="font-size:12px">Modbus nie ma haseł – zapis włączaj tylko w zaufanej sieci. Kalibracji nie da się zmienić przez Modbus.</p>
 <div class="btns"><button class="btn" id="mbs">Zapisz</button><a class="btn sec" href="/api/v1/modbus/map.csv">Pobierz mapę rejestrów (CSV)</a></div></div>`;
 $('mbs').onclick=()=>save({modbus:{en:B('mbe'),port:+V('mbp'),unit:+V('mbu'),write:B('mbw'),allow:V('mba').split(/[ ,;]+/).filter(x=>x)}})};

SET.api=async el=>{const j=await (await api('/api/v1/tokens')).json();const P=['odczyt','odczyt + sterowanie','konfiguracja'];
 el.innerHTML=`<div class="card"><h2>Tokeny API</h2><table><tr><th>Nazwa</th><th>Uprawnienia</th><th>Utworzony</th><th>Ważny do</th><th>IP</th><th>Ostatnie użycie</th><th></th></tr>`+
 (j.tokens.length?j.tokens.map(t=>`<tr><td>${esc(t.name)}</td><td>${P[t.perm]}</td><td>${tstr(t.created)}</td><td>${t.expires?tstr(t.expires):'bez terminu'}</td><td>${t.ip||'dowolny'}</td>
 <td>${t.lastUsed?tstr(t.lastUsed)+' ('+t.lastIp+')':'—'}</td><td style="white-space:nowrap"><button class="btn sec sm" onclick="tokRen(${t.id})">Odnów</button> <button class="btn red sm" onclick="tokRev(${t.id})">Odwołaj</button></td></tr>`).join(''):'<tr><td colspan="7" class="muted">Brak tokenów</td></tr>')+`</table>
 <h2 style="margin-top:18px;font-size:15px">Nowy token</h2><div class="g2">${F.txt('tkn','Nazwa (np. SCADA)','')}${F.sel('tkp','Uprawnienia','0',[[0,P[0]],[1,P[1]],[2,P[2]]])}
 ${F.num('tkd','Ważność [dni] (0 = bez terminu)',0,1)}${F.txt('tki','Tylko z adresu IP (opcjonalnie)','')}</div><div class="btns"><button class="btn" id="tkg">Generuj token</button></div></div>
 <div class="card" style="margin-top:16px"><h2>Ustawienia i użycie</h2>${F.chk('alr','Odczyt bez tokenu z sieci lokalnej (status, logi)',j.localRead)}<div class="btns"><button class="btn" id="als">Zapisz</button></div>
 <h2 style="margin-top:18px;font-size:15px">Jak używać API</h2>
 <p class="muted" style="font-size:13px">Adres: <code>http://${location.host}/api/v1/…</code>. Token wygeneruj wyżej i wysyłaj w nagłówku <code>Authorization: Bearer &lt;token&gt;</code>. Odpowiedzi w JSON, błędy jako <code>{"error":"opis"}</code> (401 brak tokenu, 403 za małe uprawnienia, 429 za dużo zapytań – limit 10/s).</p>
 <table><tr><th>Uprawnienie</th><th>Zapytanie</th><th>Co zwraca / robi</th></tr>
 <tr><td>odczyt</td><td><code>GET /api/v1/status</code></td><td>poziom (cm, %, litry), prąd mA, stan, alarm, wyjścia, wejścia, sieć, czas, karta SD</td></tr>
 <tr><td>odczyt</td><td><code>GET /api/v1/history</code></td><td>ostatnie 24 h co 5 min (do wykresu)</td></tr>
 <tr><td>odczyt</td><td><code>GET /api/v1/logs?from=RRRR-MM-DD&amp;to=RRRR-MM-DD</code></td><td>pomiary z karty SD (JSON)</td></tr>
 <tr><td>odczyt</td><td><code>GET /api/v1/logs/csv?from=…&amp;to=…</code></td><td>pomiary jako plik CSV (separator ;)</td></tr>
 <tr><td>odczyt</td><td><code>GET /api/v1/stats</code></td><td>zużycie dzienne (do 30 dni)</td></tr>
 <tr><td>odczyt</td><td><code>GET /api/v1/events</code></td><td>dziennik zdarzeń</td></tr>
 <tr><td>odczyt + sterowanie</td><td><code>POST /api/v1/alarm/ack</code></td><td>kasowanie alarmu (gdy kasowanie ręczne)</td></tr>
 <tr><td>odczyt + sterowanie</td><td><code>POST /api/v1/outputs {"n":4,"value":60}</code></td><td>wyjście w trybie „ręczne”, 0–100 %</td></tr>
 <tr><td>konfiguracja</td><td><code>POST /api/v1/config {"tanks":[{"thrMin":70}]}</code></td><td>zmiana progów i ustawień (sekcje tanks, alarm, logs)</td></tr></table>
 <p class="muted" style="font-size:13px;margin-top:10px">Przykłady (wiersz poleceń):</p>
 <div class="mono">curl -H "Authorization: Bearer ma_…" http://${location.host}/api/v1/status</div>
 <div class="mono">curl -H "Authorization: Bearer ma_…" -o logi.csv "http://${location.host}/api/v1/logs/csv?from=2026-11-01&amp;to=2026-11-11"</div>
 <div class="mono">curl -X POST -H "Authorization: Bearer ma_…" http://${location.host}/api/v1/alarm/ack</div>
 <p class="muted" style="font-size:12px">Kody stanu (<code>state</code>): 0 NORMALNY, 1 MINIMALNY, 2 KRYTYCZNY, 3 ZA DUŻY, 4 BŁĄD CZUJNIKA, 5 WYŁĄCZONY, 6 NAGŁY SPADEK. Hasło, tokeny, kopia ustawień i aktualizacja wymagają zalogowania na stronie. Połączenie HTTP nie jest szyfrowane – tylko sieć lokalna.</p></div>`;
 $('tkg').onclick=async()=>{const r=await post('/api/v1/tokens',{name:V('tkn'),perm:+V('tkp'),days:+V('tkd'),ip:V('tki')});
  modal('Nowy token API',`<p>Skopiuj token teraz – <b>nie będzie można go ponownie wyświetlić</b>.</p><div class="mono" id="tkv">${r.token}</div><div class="btns"><button class="btn sec" onclick="navigator.clipboard.writeText('${r.token}');toast('Skopiowano')">Kopiuj</button></div>`);settingsShow('api')};
 $('als').onclick=()=>save({api:{localRead:B('alr')}})};
window.tokRev=async id=>{if(confirm('Odwołać token? Integracje używające go przestaną działać.')){await post('/api/v1/tokens/revoke',{id});toast('Odwołano token');settingsShow('api')}};
window.tokRen=async id=>{if(!confirm('Wygenerować nowy token w miejsce starego? Stary przestanie działać.'))return;const r=await post('/api/v1/tokens/revoke',{id,renew:true});
 modal('Odnowiony token',`<p>Nowy token (skopiuj teraz):</p><div class="mono">${r.token}</div><div class="btns"><button class="btn sec" onclick="navigator.clipboard.writeText('${r.token}');toast('Skopiowano')">Kopiuj</button></div>`);settingsShow('api')};

SET.konto=el=>{el.innerHTML=`<div class="grid"><div class="card"><h2>Login i hasło</h2>${F.txt('ku','Login',C.user)}${F.pw('kop','Obecne hasło')}${F.pw('kn1','Nowe hasło (min. 6 znaków)')}${F.pw('kn2','Powtórz nowe hasło')}
 <div class="btns"><button class="btn" id="kps">Zmień</button></div><div class="err" id="kpe"></div></div>
 <div class="card"><h2>Sesja</h2>${F.num('kse','Wylogowanie po bezczynności [min]',C.device.sessionMin,1)}<div class="btns"><button class="btn" id="kss">Zapisz</button></div>
 <p class="muted" style="font-size:12px">Zapomniane hasło: przytrzymaj przycisk DOWNLOAD na płytce przez 10 s (odliczanie na OLED) – login wróci do admin, hasło do hasła startowego z naklejki (bez naklejki: admin), a sieć do ustawień fabrycznych. Kalibracja zostaje.</p></div></div>`;
 $('kps').onclick=async()=>{$('kpe').textContent='';if($('kn1').value!==$('kn2').value){$('kpe').textContent='Hasła nie są takie same';return}
  const r=await fetch('/api/v1/password',{method:'POST',headers:{'Content-Type':'application/json'},body:JSON.stringify({user:V('ku'),old:$('kop').value,new:$('kn1').value})});const j=await r.json();
  if(!r.ok){$('kpe').textContent=j.error;return}toast('Zmieniono login/hasło');cfgLoad()};
 $('kss').onclick=()=>save({device:{sessionMin:+V('kse')}})};

SET.system=el=>{const RR={1:'włączenie zasilania',2:'przycisk RESET',3:'restart programowy',4:'błąd programu',5:'watchdog (przerwania)',6:'watchdog zadania',7:'watchdog',9:'spadek napięcia',11:'USB'};
 el.innerHTML=`<div class="grid"><div class="card"><h2>Urządzenie</h2>${F.txt('sn','Nazwa urządzenia',C.device.name)}${F.num('sod','Przyciemnij OLED po [min] bez alarmu (0 = nigdy)',C.device.oledDimMin,1)}
 <div class="btns"><button class="btn" id="sns">Zapisz</button></div><div class="live" id="sinf"></div></div>
 <div class="card"><h2>Aktualizacja programu (OTA)</h2><p class="muted" style="font-size:13px">Wybierz plik <b>MonitorUp_v&lt;wersja&gt;.bin</b> z wydania. Urządzenie przyjmuje tylko pliki <b>podpisane kluczem MonitorUp.pl</b> – inny plik zostanie odrzucony, a dotychczasowa wersja zostaje. Po wgraniu urządzenie uruchomi się ponownie.</p>
 <input type="file" id="ofile" accept=".bin"><div class="btns"><button class="btn" id="oup">Wgraj</button></div><div id="oprog" class="muted"></div></div>
 <div class="card"><h2>Kopia ustawień</h2>${F.chk('bks','Dołącz hasła WiFi, AP i serwera poczty (kopia zaszyfrowana hasłem)',false)}<div class="g2">${F.pw('bkp','Hasło kopii (min. 8 znaków)')}${F.pw('bkp2','Powtórz hasło')}</div><div class="btns"><button class="btn sec" id="bkd">Pobierz kopię</button></div>
 <label>Wgraj kopię (plik .json)</label><input type="file" id="rfile" accept=".json">${F.pw('rpw','Hasło kopii (tylko dla kopii z hasłami)')}<div class="btns"><button class="btn" id="rup">Wgraj kopię</button></div>
 <p class="muted" style="font-size:12px">Kopia nie zawiera loginu, hasła ani tokenów API.</p></div>
 <div class="card"><h2>Restart i ustawienia fabryczne</h2><div class="btns"><button class="btn sec" id="srb">Uruchom ponownie</button></div>
 ${F.chk('fkc','Zachowaj kalibrację, progi i ustawienia zbiorników',true)}<div class="btns"><button class="btn red" id="sfr">Przywróć ustawienia fabryczne</button></div></div></div>`;
 window.onStatus=s=>{const e=$('sinf');if(e)e.innerHTML=`Numer seryjny: <b>${s.sn?esc(s.sn):'brak (sterownik niezaprogramowany)'}</b>${s.fab==='tylko_eeprom'?' – <b style="color:#e5484d">brak danych fabrycznych, wymagany serwis</b>':''}<br>Oprogramowanie: <b>${s.fw}</b><br>Płytka: <b>${esc(s.hw||'')}</b><br>Wolna pamięć: <b>${Math.round(s.heap/1024)} kB</b><br>PSRAM: <b>${Math.round(s.psram/1024)} kB</b><br>
  Ostatni restart: <b>${RR[s.reset]||s.reset}</b><br>Temp. płytki (DS3231): <b>${fc(s.rtcTemp,1)} °C</b><br>ADS1115: <b>${s.ads?'OK':'BŁĄD'}</b><br>PCF8575: <b>${s.pcf?'OK':'BŁĄD'}</b><br>SD: <b>${s.sd.ok?'OK':'brak'}</b>`};if(S)window.onStatus(S);
 $('sns').onclick=()=>save({device:{name:V('sn'),oledDimMin:+V('sod')}});
 $('oup').onclick=()=>{const f=$('ofile').files[0];if(!f){toast('Wybierz plik .bin',1);return}if(!confirm('Wgrać nowy program '+f.name+'?'))return;
  const fd=new FormData();fd.append('file',f,f.name);const x=new XMLHttpRequest();x.open('POST','/api/v1/ota');
  x.upload.onprogress=e=>$('oprog').textContent='Wysyłanie: '+Math.round(e.loaded/e.total*100)+' %';
  x.onload=()=>{let j={};try{j=JSON.parse(x.responseText)}catch(e){}if(x.status==200)rebootWait('Aktualizacja wgrana. Urządzenie uruchamia się ponownie.');else{$('oprog').textContent='';toast(j.error||'Błąd aktualizacji',1)}};
  x.onerror=()=>toast('Błąd połączenia',1);x.send(fd)};
 $('bkd').onclick=async()=>{if(!B('bks')){location='/api/v1/backup';return}const p=V('bkp');if(p.length<8){toast('Hasło kopii: min. 8 znaków',1);return}if(p!==V('bkp2')){toast('Hasła kopii są różne',1);return}
  toast('Szyfrowanie kopii…');const r=await api('/api/v1/backup',{method:'POST',headers:{'Content-Type':'application/json'},body:JSON.stringify({pass:p})});if(!r.ok){let j={};try{j=await r.json()}catch(e){}toast(j.error||'Błąd kopii',1);return}
  const b=await r.blob(),a=document.createElement('a');a.href=URL.createObjectURL(b);a.download=(r.headers.get('Content-Disposition')||'').match(/filename="([^"]+)"/)?.[1]||'monitorup_ustawienia.json';a.click();setTimeout(()=>URL.revokeObjectURL(a.href),5000);$('bkp').value=$('bkp2').value=''};
 $('rup').onclick=async()=>{const f=$('rfile').files[0];if(!f){toast('Wybierz plik kopii',1);return}let o;try{o=JSON.parse(await f.text())}catch(e){toast('Plik nie jest poprawnym JSON',1);return}
  if(o.enc){const p=V('rpw');if(!p){toast('Ta kopia jest zaszyfrowana – podaj jej hasło',1);return}o._pass=p}
  if(!confirm('Wgrać ustawienia z pliku i uruchomić urządzenie ponownie?'))return;const rr=await api('/api/v1/restore',{method:'POST',headers:{'Content-Type':'application/json'},body:JSON.stringify(o)});if(!rr.ok){let j={};try{j=await rr.json()}catch(e){}toast(j.error||'Błąd wgrywania kopii',1);return}rebootWait('Wgrano kopię ustawień.')};
 $('srb').onclick=async()=>{if(confirm('Uruchomić urządzenie ponownie?')){await post('/api/v1/reboot');rebootWait()}};
 $('sfr').onclick=async()=>{if(confirm('Przywrócić ustawienia fabryczne? Login wróci do admin, hasło do hasła startowego z naklejki, sieć do ustawień domyślnych.')){await post('/api/v1/factory',{keepCal:B('fkc')});rebootWait('Przywrócono ustawienia fabryczne. Zaloguj się: admin i hasło startowe z naklejki.')}}};

// ---------- start ----------
async function chpw(a,b,err){err.textContent='';if(a!==b){err.textContent='Hasła nie są takie same';return false}
 const r=await fetch('/api/v1/password',{method:'POST',headers:{'Content-Type':'application/json'},body:JSON.stringify({new:a})});const j=await r.json();if(!r.ok){err.textContent=j.error||'Błąd';return false}return true}
$('mb').onclick=async()=>{if(await chpw($('m1').value,$('m2').value,$('me')))$('mc').style.display='none'};
api('/api/v1/session').then(r=>r.json()).then(j=>{if(j.mustChange)$('mc').style.display='flex'});
onhashchange();tick();setInterval(tick,1500);histLoad().then(tick);setInterval(histLoad,60000);
)JS";

static const char MODBUS_CSV[] PROGMEM = R"CSV(typ;adres;adres_SCADA;nazwa;typ_danych;jednostka_opis
FC04 rejestr wejsciowy;0;30001;Wersja programu;UINT16;20 = 0.2.0
FC04 rejestr wejsciowy;1;30002;Status urzadzenia;UINT16 bity;b0 SD, b1 ADS1115, b2 RTC, b3 czas OK, b4 Ethernet, b5 WiFi, b6 chmura Zdalio połączona, b7 alarm aktywny, b8 alarm skasowany, b9 test wyjsc
FC04 rejestr wejsciowy;2-3;30003;Czas pracy;UINT32;s
FC04 rejestr wejsciowy;4;30005;Rok;UINT16;czas lokalny
FC04 rejestr wejsciowy;5;30006;Miesiac;UINT16;1-12
FC04 rejestr wejsciowy;6;30007;Dzien;UINT16;1-31
FC04 rejestr wejsciowy;7;30008;Godzina;UINT16;0-23
FC04 rejestr wejsciowy;8;30009;Minuta;UINT16;0-59
FC04 rejestr wejsciowy;9;30010;Sekunda;UINT16;0-59
FC04 rejestr wejsciowy;10;30011;Alarm zbiorczy (najgorszy stan);UINT16;kody stanu
FC04 rejestr wejsciowy;11;30012;Stan wyjsc OUT1-8;UINT16 bity;b0=OUT1
FC04 rejestr wejsciowy;12;30013;Stan wejsc DI1-8;UINT16 bity;b0=DI1
FC04 rejestr wejsciowy;13;30014;Wolne miejsce SD;UINT16;MB
FC04 rejestr wejsciowy;14;30015;Temperatura DS3231;INT16;C x10
FC04 rejestr wejsciowy;15;30016;Numer seryjny - rok i miesiac produkcji (RRMM);UINT16;MU-RRMM-NNNN, 0 = niezaprogramowany
FC04 rejestr wejsciowy;16;30017;Numer seryjny - numer kolejny (NNNN);UINT16;0 = niezaprogramowany
FC04 rejestr wejsciowy;17;30018;Wersja sprzetu;UINT16;x10 (10 = HW 1.0)
FC04 rejestr wejsciowy;18;30019;Dane fabryczne;UINT16;0 brak, 1 OK, 2 tylko numer z kopii EEPROM (wymagany serwis)
FC04 rejestr wejsciowy;20-27;30021;Numer seryjny (tekst);ASCII 16 znakow;2 znaki na rejestr, starszy bajt pierwszy
FC04 rejestr wejsciowy;100 / 200;30101 / 30201;Poziom (zbiornik 1 / 2);INT16;cm x10
FC04 rejestr wejsciowy;101 / 201;30102 / 30202;Wypelnienie;INT16;% x10
FC04 rejestr wejsciowy;102 / 202;30103 / 30203;Prad przetwornika;INT16;mA x100
FC04 rejestr wejsciowy;103 / 203;30104 / 30204;Stan;UINT16;0 NORMALNY 1 MINIMALNY 2 KRYTYCZNY 3 ZA DUZY 4 BLAD CZUJNIKA 5 WYLACZONY 6 NAGLY SPADEK
FC04 rejestr wejsciowy;104 / 204;30105 / 30205;Flagi;UINT16 bity;b0 skasowany, b1 pomiar wazny, b2 kalibracja
FC04 rejestr wejsciowy;105 / 205;30106 / 30206;Trend;INT16;cm/h x10
FC04 rejestr wejsciowy;106 / 206;30107 / 30207;Surowy odczyt ADC;INT16;ADS1115
FC04 rejestr wejsciowy;107 / 207;30108 / 30208;Napiecie wejscia;INT16;mV
FC04 rejestr wejsciowy;108-109 / 208-209;30109 / 30209;Poziom;FLOAT32 ABCD;cm
FC04 rejestr wejsciowy;110-111 / 210-211;30111 / 30211;Wypelnienie;FLOAT32 ABCD;%
FC04 rejestr wejsciowy;112-113 / 212-213;30113 / 30213;Prad;FLOAT32 ABCD;mA
FC04 rejestr wejsciowy;114 / 214;30115 / 30215;Zuzycie dzis;INT16;cm x10
FC04 rejestr wejsciowy;115 / 215;30116 / 30216;Zuzycie wczoraj;INT16;cm x10
FC04 rejestr wejsciowy;116 / 216;30117 / 30217;Srednie zuzycie 7 dni;INT16;cm/dobe x10
FC04 rejestr wejsciowy;117 / 217;30118 / 30218;Srednie zuzycie 30 dni;INT16;cm/dobe x10
FC04 rejestr wejsciowy;118 / 218;30119 / 30219;Prognoza wystarczy na;UINT16;dni x10, 65535 = brak danych
FC04 rejestr wejsciowy;119 / 219;30120 / 30220;Ostatnie tankowanie;INT16;cm x10
FC04 rejestr wejsciowy;120-121 / 220-221;30121 / 30221;Objetosc;UINT32;l (0xFFFFFFFF = przeliczanie wylaczone)
FC04 rejestr wejsciowy;122-123 / 222-223;30123 / 30223;Pojemnosc calkowita;UINT32;l
FC04 rejestr wejsciowy;124-125 / 224-225;30125 / 30225;Zuzycie dzis;FLOAT32 ABCD;l
FC04 rejestr wejsciowy;126-127 / 226-227;30127 / 30227;Srednie zuzycie 7 dni;FLOAT32 ABCD;l/dobe
FC02 wejscie dyskretne;0-7;10001-10008;DI1-DI8;BIT;1 = styk zwarty
FC02 wejscie dyskretne;8;10009;Alarm aktywny;BIT;
FC02 wejscie dyskretne;9;10010;Alarm skasowany;BIT;
FC02 wejscie dyskretne;10-13;10011-10014;Z1 KRYTYCZNY / MINIMALNY / ZA DUZY / BLAD CZUJNIKA;BIT;
FC02 wejscie dyskretne;14-17;10015-10018;Z2 KRYTYCZNY / MINIMALNY / ZA DUZY / BLAD CZUJNIKA;BIT;
FC02 wejscie dyskretne;18;10019;Karta SD OK;BIT;
FC02 wejscie dyskretne;19;10020;Czas zsynchronizowany;BIT;
FC02 wejscie dyskretne;20-21;10021-10022;Z1 / Z2 NAGLY SPADEK;BIT;
FC02 wejscie dyskretne;22-23;10023-10024;Z1 / Z2 prognoza ponizej N dni;BIT;
FC01/05/15 cewka;0-7;00001-00008;OUT1-OUT8;BIT;zapis tylko dla wyjsc w trybie reczne
FC01/05/15 cewka;100;00101;Kasuj alarm;BIT;zapis 1 = kwitowanie
FC01/05/15 cewka;101;00102;Test wyjsc;BIT;zapis 1 = uruchom test
FC03/06/16 rejestr holding;0-7;40001-40008;Jasnosc PWM OUT1-8 przed skasowaniem;UINT16;0-100 %
FC03/06/16 rejestr holding;8-15;40009-40016;Jasnosc PWM OUT1-8 po skasowaniu;UINT16;0-100 %
FC03/06/16 rejestr holding;16;40017;Interwal zapisu logu;UINT16;1-60 min
FC03/06/16 rejestr holding;100 / 200;40101 / 40201;Prog KRYTYCZNY;INT16;cm x10
FC03/06/16 rejestr holding;101 / 201;40102 / 40202;Prog MINIMALNY;INT16;cm x10
FC03/06/16 rejestr holding;102 / 202;40103 / 40203;Prog ZA DUZY;INT16;cm x10
FC03/06/16 rejestr holding;103 / 203;40104 / 40204;Histereza;INT16;cm x10
FC03/06/16 rejestr holding;104 / 204;40105 / 40205;Opoznienie alarmu;UINT16;s
FC03/06/16 rejestr holding;105 / 205;40106 / 40206;Wysokosc zbiornika;INT16;cm x10
FC03/06/16 rejestr holding;106 / 206;40107 / 40207;Nagly spadek: prog Y;INT16;cm x10
FC03/06/16 rejestr holding;107 / 207;40108 / 40208;Nagly spadek: czas T;UINT16;min
FC03/06/16 rejestr holding;108 / 208;40109 / 40209;Prog tankowania;INT16;cm x10
FC03/06/16 rejestr holding;109 / 209;40110 / 40210;Ostrzezenie prognozy;UINT16;dni
)CSV";
