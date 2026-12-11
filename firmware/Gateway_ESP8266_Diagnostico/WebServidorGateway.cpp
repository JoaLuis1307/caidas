#include "WebServidorGateway.h"

#include <ESP8266WiFi.h>
#include <ESP8266WebServer.h>
#include <ArduinoIoTCloud.h>
#include "EstadoGateway.h"
#include "ConexionCloud.h"
#include "ConfigGateway.h"
#include "LoRaGateway.h"
#ifndef CAIDAS_SECRET_HEADER
#define CAIDAS_SECRET_HEADER "arduino_secrets.h"
#endif
#include CAIDAS_SECRET_HEADER

namespace {
ESP8266WebServer server(80);
bool servidorIniciado = false;

const char PAGINA_HTML[] PROGMEM = R"rawliteral(<!DOCTYPE html>
<html lang="es">
<head>
<meta charset="utf-8">
<meta name="viewport" content="width=device-width, initial-scale=1, viewport-fit=cover">
<meta name="theme-color" content="#f8fafd">
<meta name="color-scheme" content="light">
<title>Gateway · Monitoreo de caídas</title>
<link rel="icon" href="data:,">
<style>
:root{color-scheme:light;--text:#1f1f1f;--muted:#5f6368;--secondary:#444746;--bg:#f8fafd;--surface:#fff;--line:#e1e5eb;--soft:#f1f3f4;--primary:#0b57d0;--primary-soft:#e8f0fe;--ok:#137333;--ok-soft:#e6f4ea;--warn:#8a5300;--warn-soft:#fef7e0;--alert:#874a43;--alert-soft:#f5eeec}
*,*::before,*::after{box-sizing:border-box}
html{-webkit-text-size-adjust:100%}
body{margin:0;background:var(--bg);color:var(--text);font:15px/1.55 Roboto,"Segoe UI",Arial,sans-serif}
a{color:var(--primary);text-decoration:none;text-underline-offset:4px}
a:hover{text-decoration:underline}
.sprite{position:absolute;width:0;height:0;overflow:hidden}
.icon{display:inline-block;width:18px;height:18px;flex:none;vertical-align:middle;fill:none;stroke:currentColor;stroke-width:1.8;stroke-linecap:round;stroke-linejoin:round}
button{font:inherit}
code{font:12px/1.6 Consolas,monospace;overflow-wrap:anywhere}
.muted,.na{color:var(--muted);font-weight:400}
.text-bad{color:var(--alert);font-weight:700}
.app-header{background:var(--bg)}
.header-inner,.shell{max-width:1200px;margin:0 auto;padding-left:28px;padding-right:28px}
.header-inner{display:flex;align-items:center;justify-content:space-between;gap:24px;padding-top:22px;padding-bottom:22px}
.brand{display:flex;align-items:center;gap:12px;min-width:0}
.brand-mark{display:grid;place-items:center;width:40px;height:40px;flex:none;color:var(--primary);background:var(--primary-soft);border-radius:12px}
.brand-mark .icon{width:23px;height:23px}
.brand h1{margin:0;font-size:23px;line-height:1.25;letter-spacing:-.5px;font-weight:500}
.brand p{margin:5px 0 0;color:var(--muted);font-size:13px}
.header-actions{display:flex;align-items:center;gap:10px;flex-wrap:wrap}
.btn{display:inline-flex;align-items:center;justify-content:center;gap:8px;min-height:42px;padding:8px 18px;border:1px solid var(--line);border-radius:22px;background:var(--surface);color:var(--primary);cursor:pointer;font-size:13px;font-weight:600}
.btn:hover{background:var(--primary-soft);border-color:#c4d5f6}
#refreshBtn{background:var(--primary);color:#fff;border-color:var(--primary)}
#refreshBtn:hover{background:#084bb7}
.btn:disabled{color:var(--muted);cursor:wait}
#refreshBtn:disabled{background:#dfe5ee;border-color:#dfe5ee;color:#596575}
.pill{display:inline-flex;align-items:center;padding:4px 10px;border-radius:6px;background:var(--soft);font-size:12px;line-height:1.4;color:var(--muted);white-space:nowrap}
.pill--bad{background:var(--alert-soft);color:var(--alert);font-weight:600}
.pill--ok{background:var(--ok-soft);color:var(--ok)}
.pill--warn{background:var(--warn-soft);color:var(--warn)}
.shell{padding-top:24px;padding-bottom:28px}
.summary{display:grid;grid-template-columns:repeat(4,minmax(0,1fr));gap:14px;margin:0 0 28px}
.tile{min-width:0;padding:16px 18px;background:var(--surface);border:1px solid var(--line);border-radius:14px}
.tile-copy{display:flex;flex-direction:column;gap:3px;min-width:0}
.tile-label{display:flex;align-items:center;gap:8px;margin-bottom:3px;font-size:13px;color:var(--muted)}
.tile-label .icon{color:var(--primary)}
.tile.is-ok .tile-label .icon{color:var(--ok)}
.tile.is-warn .tile-label .icon{color:var(--warn)}
.tile.is-bad .tile-label .icon{color:var(--alert)}
.tile-value{font-size:16px;font-weight:600;overflow-wrap:anywhere}
.tile-sub{font-size:12px;color:var(--muted);overflow-wrap:anywhere}
.banner{display:flex;align-items:flex-start;gap:10px;margin:0 0 18px;padding:12px 0;background:transparent;border:0;border-radius:0;font-size:14px}
.banner>.icon{color:var(--alert);width:19px;height:19px;margin-top:3px}
.banner[hidden]{display:none}
.banner strong{display:block;color:var(--alert);font-size:15px;font-weight:600;margin-bottom:2px}
.banner span{color:var(--secondary)}
.section-head{display:flex;justify-content:space-between;align-items:baseline;gap:20px;margin:0 0 14px}
.section-head h2{margin:0;font-size:18px;letter-spacing:-.2px;font-weight:600}
.section-note{font-size:13px;color:var(--muted)}
.nodes{display:grid;grid-template-columns:repeat(2,minmax(0,1fr));gap:18px;margin-bottom:28px}
.node{min-width:0;padding:22px;background:var(--surface);border:1px solid var(--line);border-radius:18px;box-shadow:0 1px 2px rgba(60,64,67,.05)}
.node.is-alert{border-color:transparent}
.node-head{display:flex;align-items:center;justify-content:space-between;gap:16px}
.node-head h3{display:flex;align-items:center;gap:9px;margin:0;font-size:17px;font-weight:600}
.node-head h3 .icon{color:var(--primary)}
.node.is-alert .node-head h3 .icon{color:var(--alert)}
.node.is-alert .node-head h3{font-weight:600}
.metrics{display:grid;grid-template-columns:1fr 1fr;gap:24px;padding:24px 0 22px}
.metric{display:flex;flex-direction:column;gap:6px}
.metric-label{display:flex;align-items:center;gap:6px;font-size:13px;color:var(--muted)}
.metric-label .icon{width:16px;height:16px}
.metric-value{font-size:34px;line-height:1.15;letter-spacing:-1px;font-weight:600;font-variant-numeric:tabular-nums}
.metric-value small{margin-left:6px;font-size:14px;letter-spacing:0;font-weight:400;color:var(--muted)}
.facts{display:grid;grid-template-columns:1fr 1fr;gap:16px 24px;margin:0;padding-top:18px;border-top:1px solid var(--line);font-size:13px}
.facts .wide{grid-column:1/-1}
.facts dt{font-size:13px;color:var(--muted)}
.facts dd{margin:3px 0 0;overflow-wrap:anywhere}
.gateway-details{margin:0 0 24px}
.gateway-details>summary{display:flex;align-items:center;justify-content:space-between;gap:16px;list-style:none;cursor:pointer;min-height:44px;padding:8px 0;font-size:17px;font-weight:600}
.gateway-details>summary::-webkit-details-marker{display:none}
.details-action{font-size:12px;font-weight:500;color:var(--primary)}
.details-action--hide{display:none}
.gateway-details[open] .details-action--show{display:none}
.gateway-details[open] .details-action--hide{display:inline}
.details-hint{margin:2px 0 18px;font-size:13px;color:var(--muted);max-width:75ch}
.grid{display:grid;grid-template-columns:repeat(2,minmax(0,1fr));gap:18px;margin:0 0 18px}
.card{min-width:0;padding:20px 22px;background:var(--surface);border:1px solid var(--line);border-radius:14px}
.card-head{margin-bottom:18px}
.card-head h2{display:flex;align-items:center;gap:9px;margin:0;font-size:16px;font-weight:600}
.card-head .icon{color:var(--primary)}
.kv{display:grid;grid-template-columns:minmax(100px,38%) minmax(0,1fr);gap:10px 18px;margin:0;font-size:13px}
.kv dt{color:var(--muted)}
.kv dd{margin:0;overflow-wrap:anywhere}
.stats{display:grid;grid-template-columns:repeat(3,minmax(0,1fr));gap:20px 28px}
.stat{display:flex;flex-direction:column;gap:4px;min-width:0}
.stat span{font-size:13px;color:var(--muted)}
.stat strong{font-size:17px;font-weight:600;font-variant-numeric:tabular-nums;overflow-wrap:anywhere}
.foot{display:flex;justify-content:space-between;gap:12px;flex-wrap:wrap;padding-top:4px;color:var(--muted);font-size:12px}
.signal-section{margin:0 0 28px}
.signal-grid{display:grid;grid-template-columns:repeat(2,minmax(0,1fr));gap:18px}
.signal-head{display:flex;align-items:center;justify-content:space-between;gap:12px}
.signal-head h3{margin:0;font-size:16px;font-weight:600}
.signal-values{display:grid;grid-template-columns:repeat(3,minmax(0,1fr));gap:12px;margin:18px 0 12px}
.signal-power{margin-top:4px;font-size:24px;line-height:1.2;font-weight:500;font-variant-numeric:tabular-nums}
.signal-power small{font-size:13px;color:var(--muted);margin-left:5px}
:focus-visible{outline:2px solid var(--primary);outline-offset:4px}
@media(max-width:760px){
  .header-inner,.shell{padding-left:20px;padding-right:20px}
  .header-inner{align-items:flex-start;flex-direction:column;padding-top:20px;padding-bottom:18px;gap:16px}
  .brand h1{font-size:22px}
  .header-actions{gap:10px}
  .summary{grid-template-columns:1fr 1fr;gap:12px;margin-bottom:24px}
  .section-head{flex-direction:column;gap:4px}
  .nodes{grid-template-columns:1fr;gap:16px;margin-bottom:24px}
  .grid{grid-template-columns:1fr;gap:16px}
  .signal-grid{grid-template-columns:1fr}
  .stats{grid-template-columns:1fr 1fr}
}
@media(max-width:380px){
  .header-inner,.shell{padding-left:14px;padding-right:14px}
  .tile{padding:13px 12px}
  .node,.card{padding:18px}
  .facts{grid-template-columns:1fr}
  .facts .wide{grid-column:auto}
  .kv{grid-template-columns:1fr;gap:3px}
  .kv dd{margin-bottom:10px}
}
</style>
</head>
<body>
<svg class="sprite" aria-hidden="true" focusable="false"><defs>
<symbol id="i-pulse" viewBox="0 0 24 24"><path d="M3 12h4l3-7 4 14 3-7h4"/></symbol>
<symbol id="i-wifi" viewBox="0 0 24 24"><path d="M3 8.5a15 15 0 0 1 18 0M6.5 12a9 9 0 0 1 11 0M10 15.5a3.5 3.5 0 0 1 4 0"/><circle cx="12" cy="19" r=".7"/></symbol>
<symbol id="i-cloud" viewBox="0 0 24 24"><path d="M7 18h10a4 4 0 0 0 .5-8 5.5 5.5 0 0 0-10.6-1A4.5 4.5 0 0 0 7 18Z"/></symbol>
<symbol id="i-radio" viewBox="0 0 24 24"><circle cx="12" cy="10" r="2"/><path d="M12 12v9M8 21h8M7 5a7 7 0 0 0 0 10M17 5a7 7 0 0 1 0 10"/></symbol>
<symbol id="i-node" viewBox="0 0 24 24"><rect x="5" y="5" width="14" height="14" rx="3"/><path d="M9 2v3M15 2v3M9 19v3M15 19v3M2 9h3M2 15h3M19 9h3M19 15h3"/><rect x="9" y="9" width="6" height="6" rx="1"/></symbol>
<symbol id="i-refresh" viewBox="0 0 24 24"><path d="M20 10a8 8 0 1 0-1 7M20 4v6h-6"/></symbol>
<symbol id="i-pause" viewBox="0 0 24 24"><path d="M9 5v14M15 5v14"/></symbol>
<symbol id="i-play" viewBox="0 0 24 24"><path d="m8 5 11 7-11 7Z"/></symbol>
<symbol id="i-drop" viewBox="0 0 24 24"><path d="M12 3s-7 8-7 12a7 7 0 0 0 14 0c0-4-7-12-7-12Z"/></symbol>
<symbol id="i-alert" viewBox="0 0 24 24"><path d="m10.3 4-8 14a2 2 0 0 0 1.7 3h16a2 2 0 0 0 1.7-3l-8-14a2 2 0 0 0-3.4 0ZM12 9v4M12 17h.01"/></symbol>
<symbol id="i-chart" viewBox="0 0 24 24"><path d="M4 4v16h16M8 16v-4M12 16V8M16 16v-6"/></symbol>
</defs></svg>

<header class="app-header">
  <div class="header-inner">
    <div class="brand">
      <span class="brand-mark"><svg class="icon" aria-hidden="true"><use href="#i-pulse"/></svg></span>
      <div class="brand-copy">
        <h1>Monitoreo de caídas</h1>
        <p>Supervisión de caminatas y exploraciones</p>
      </div>
    </div>
    <div class="header-actions">
      <button class="btn" id="pauseBtn" type="button" aria-pressed="false" aria-label="Pausar actualización"><svg class="icon" aria-hidden="true"><use href="#i-pause"/></svg><span class="btn-label">Pausar</span></button>
      <button class="btn" id="refreshBtn" type="button" aria-label="Actualizar ahora" title="Actualizar ahora"><svg class="icon" aria-hidden="true"><use href="#i-refresh"/></svg><span class="btn-label">Actualizar</span></button>
    </div>
  </div>
</header>

<main class="shell" id="main">
  <div class="banner" id="banner" role="alert" aria-live="assertive" hidden></div>

  <section class="summary" aria-label="Resumen del sistema">
    <article class="tile" id="tileWifi">

      <span class="tile-copy"><span class="tile-label"><svg class="icon" aria-hidden="true"><use href="#i-wifi"/></svg>Wi-Fi</span><span class="tile-value" id="wifiValue">—</span><span class="tile-sub" id="wifiSub">—</span></span>
    </article>
    <article class="tile" id="tileCloud">

      <span class="tile-copy"><span class="tile-label"><svg class="icon" aria-hidden="true"><use href="#i-cloud"/></svg>Arduino Cloud</span><span class="tile-value" id="cloudValue">—</span><span class="tile-sub" id="cloudSub">—</span></span>
    </article>
    <article class="tile" id="tileLora">

      <span class="tile-copy"><span class="tile-label"><svg class="icon" aria-hidden="true"><use href="#i-radio"/></svg>Radio LoRa</span><span class="tile-value" id="loraValue">—</span><span class="tile-sub" id="loraSub">—</span></span>
    </article>
    <article class="tile" id="tileNodes">

      <span class="tile-copy"><span class="tile-label"><svg class="icon" aria-hidden="true"><use href="#i-node"/></svg>Personas</span><span class="tile-value" id="nodesValue">—</span><span class="tile-sub" id="nodesSub">—</span></span>
    </article>
  </section>

  <section aria-labelledby="nodesTitle">
    <div class="section-head"><h2 id="nodesTitle">Personas en seguimiento</h2><span class="section-note" id="nodesNote">—</span></div>
    <div class="nodes" id="nodes"></div>
  </section>

  <section class="signal-section" aria-labelledby="signalTitle">
    <div class="section-head"><h2 id="signalTitle">Alcance y señal LoRa</h2><span class="section-note">Recepción de cada persona en el gateway</span></div>
    <div class="signal-grid" id="signalCards"><p class="muted">Esperando las primeras mediciones de los dispositivos.</p></div>
  </section>

  <details class="gateway-details">
    <summary><span>Información del gateway</span><span class="details-action details-action--show">Mostrar</span><span class="details-action details-action--hide">Ocultar</span></summary>
    <p class="details-hint">Conexiones, información del dispositivo y contadores de recepción.</p>
  <section class="grid" aria-label="Detalle del gateway">
    <article class="card">
      <header class="card-head"><h2><svg class="icon" aria-hidden="true"><use href="#i-node"/></svg>Dispositivo</h2></header>
      <div class="card-body"><dl class="kv" id="dev"></dl></div>
    </article>
    <article class="card">
      <header class="card-head"><h2><svg class="icon" aria-hidden="true"><use href="#i-wifi"/></svg>Red Wi-Fi</h2></header>
      <div class="card-body"><dl class="kv" id="wifi"></dl></div>
    </article>
    <article class="card">
      <header class="card-head"><h2><svg class="icon" aria-hidden="true"><use href="#i-cloud"/></svg>Arduino Cloud</h2></header>
      <div class="card-body"><dl class="kv" id="cloud"></dl></div>
    </article>
    <article class="card">
      <header class="card-head"><h2><svg class="icon" aria-hidden="true"><use href="#i-radio"/></svg>Radio LoRa</h2></header>
      <div class="card-body"><dl class="kv" id="lora"></dl></div>
    </article>
  </section>
  <section class="card" aria-label="Contadores y diagnóstico">
    <header class="card-head"><h2><svg class="icon" aria-hidden="true"><use href="#i-chart"/></svg>Contadores y diagnóstico</h2></header>
    <div class="card-body"><div class="stats" id="stats"></div></div>
  </section>
  </details>

  <footer class="foot">
    <span id="lastUpdate">Esperando datos…</span>
    <span id="autoNote">Actualización automática adaptativa</span>
    <span>Gateway LoRa · 433 MHz</span>
  </footer>
</main>

<script>
(function(){
  "use strict";
  var $=function(id){return document.getElementById(id)};
  var esc=function(v){
    return String(v==null?"":v).replace(/[&<>"']/g,function(c){
      return {"&":"&amp;","<":"&lt;",">":"&gt;",'"':"&quot;","'":"&#39;"}[c];
    });
  };
  var icon=function(name){
    return '<svg class="icon" aria-hidden="true"><use href="#i-'+name+'"/></svg>';
  };

  var badge=function(ok,textOk,textBad){
    return '<span class="pill '+(ok?"pill--ok":"pill--bad")+'">'+esc(ok?textOk:textBad)+'</span>';
  };
  var dl=function(rows){
    return Object.keys(rows).map(function(k){
      return "<dt>"+esc(k)+"</dt><dd>"+rows[k]+"</dd>";
    }).join("");
  };

  var timer=null, ctrl=null, seq=0, errors=0, paused=false, updatedAt=0;

  var signalStates={
    good:["Buena","pill--ok"],
    caution:["Atención","pill--warn"],
    weak:["Débil","pill--warn"],
    critical:["Crítica","pill--bad"],
    checking:["Evaluando","pill--muted"],
    waiting:["Sin mediciones","pill--muted"]
  };

  function renderSignals(d){
    var guide=d.lora.signalGuide;
    if(!guide) return;
    $("signalCards").innerHTML=d.nodes.map(function(n){
      var link=n.link||{status:"waiting",samples:0,ageMs:0,history:[],pauses:0,maxGapMs:0};
      var rssi=link.samples&&n.rssi!=null&&String(n.rssi).trim()!==""?Number(n.rssi):NaN;
      var snr=link.samples&&n.snr!=null&&String(n.snr).trim()!==""?Number(n.snr):NaN;
      var hasValue=Number.isFinite(rssi),hasSnr=Number.isFinite(snr);
      var kind=link.status;
      if(kind==="offline"||kind==="intermittent"){
        kind=!hasValue?"waiting":(rssi<guide.weak?"critical":
          (rssi<guide.caution?"weak":(rssi<guide.good?"caution":"good")));
      }
      var state=signalStates[kind]||signalStates.waiting;
      var margin=hasValue?rssi-guide.nominal:null;
      return '<article class="card">'
        +'<header class="signal-head"><h3>Persona '+esc(n.id)+'</h3><span class="pill '+state[1]+'">'+state[0]+'</span></header>'
        +'<div class="signal-values">'
        +'<div><div class="tile-sub">Último RSSI</div><div class="signal-power">'+(hasValue?rssi:'—')+'<small>dBm</small></div></div>'
        +'<div><div class="tile-sub">Último SNR</div><div class="signal-power">'+(hasSnr?esc(n.snr):'—')+'</div></div>'
        +'<div><div class="tile-sub">Ganancia (margen)</div><div class="signal-power">'+(hasValue?margin:'—')+'<small>dB</small></div><div class="tile-sub">sobre '+esc(guide.nominal)+' dBm</div></div>'
        +'</div>'
        +'</article>';
    }).join('');
  }

  function setTile(id,state,value,sub){
    var el=$(id);
    el.classList.remove("is-ok","is-warn","is-bad");
    if(state) el.classList.add("is-"+state);
    var valueEl=el.querySelector(".tile-value");
    var subEl=el.querySelector(".tile-sub");
    if(valueEl.textContent!==value) valueEl.textContent=value;
    if(subEl.textContent!==sub) subEl.textContent=sub;
  }

  function quality(rssi){
    if(typeof rssi!=="number"||!rssi) return ["Sin dato","pill--muted"];
    if(rssi>=-55) return ["Excelente","pill--ok"];
    if(rssi>=-67) return ["Buena","pill--ok"];
    if(rssi>=-78) return ["Regular","pill--warn"];
    return ["Débil","pill--bad"];
  }

  function render(d){
    renderSignals(d);
    var alerts=d.nodes.filter(function(n){return n.fall});
    var q=quality(d.wifi.rssi);

    setTile("tileWifi",d.wifi.connected?"ok":"bad",
      d.wifi.connected?d.wifi.ssid:"Sin conexión",
      d.wifi.connected?d.wifi.ip+" · "+d.wifi.rssi+" dBm":"Revisa SSID y 2.4 GHz");
    setTile("tileCloud",d.cloud.connected?"ok":(d.cloud.started?"warn":"bad"),
      d.cloud.connected?"Conectado":(d.cloud.started?"Conectando":"Detenido"),
      d.cloud.credentials?"Credenciales completas":"Faltan credenciales");
    setTile("tileLora",d.lora.ready?"ok":"warn",
      d.lora.ready?"Listo":"Configurando",
      d.lora.baud+" baudios · "+d.lora.band);
    setTile("tileNodes",alerts.length?"bad":"ok",
      d.nodes.length+" dispositivos",
      alerts.length?alerts.length+" alerta(s) de auxilio":"Sin alertas activas");

    $("nodesNote").textContent=alerts.length?"Se necesita auxilio":"Lecturas principales";

    $("dev").innerHTML=dl({
      "Modelo":esc(d.device.model),
      "Firmware":esc(d.device.firmware),
      "Chip ID":"<code>"+esc(d.device.chip_id)+"</code>",
      "Uptime":esc(d.device.uptime),
      "Último reinicio":esc(d.device.reset_reason),
      "Memoria libre":esc(d.device.free_heap)
    });

    $("wifi").innerHTML=dl({
      "Estado":badge(d.wifi.connected,"Conectado","Desconectado"),
      "SSID":esc(d.wifi.ssid||"—"),
      "Dirección IP":"<code>"+esc(d.wifi.ip)+"</code>",
      "Máscara":esc(d.wifi.mask),
      "Puerta de enlace":esc(d.wifi.gateway),
      "DNS":esc(d.wifi.dns),
      "MAC":"<code>"+esc(d.wifi.mac)+"</code>",
      "Canal":d.wifi.connected?esc(d.wifi.channel):"—",
      "Señal":d.wifi.connected?(esc(d.wifi.rssi)+" dBm <span class=\"pill "+q[1]+"\">"+q[0]+"</span>"):"—"
    });

    var cloudPill=d.cloud.connected?'<span class="pill pill--ok pill--live">Conectado</span>':
      (d.cloud.started?'<span class="pill pill--warn">Conectando</span>':'<span class="pill pill--bad">Detenido</span>');
    $("cloud").innerHTML=dl({
      "Credenciales":badge(d.cloud.credentials,"Completas","Incompletas"),
      "Servicio":cloudPill,
      "Device ID":"<code>"+esc(d.cloud.device)+"</code>",
      "Thing ID":"<code>"+esc(d.cloud.thing)+"</code>"
    });

    $("lora").innerHTML=dl({
      "Estado":badge(d.lora.ready,"Listo","Configurando"),
      "UART":esc(d.lora.baud)+" baudios",
      "Pines":esc(d.lora.pins),
      "Banda":esc(d.lora.band),
      "Potencia configurada": "0 dBm (nodos y gateway)",
      "Referencia de recepción":d.lora.signalGuide?esc(d.lora.signalGuide.nominal)+" dBm (ficha REYAX)":"—",
      "Señal y alcance":'<a href="#signalTitle">Ver indicadores por persona</a>',
      "Parámetros":"<code>"+esc(d.lora.params)+"</code>",
      "Paso de configuración":esc(d.lora.step)
    });

    $("nodes").innerHTML=d.nodes.map(function(n){
      var cls="node "+(n.fall?"is-alert":"");
      var bpm=n.bpm==="-"?('<span class="na">—</span>'):(esc(n.bpm)+"<small>lpm</small>");
      var spo2=n.spo2==="-"?('<span class="na">—</span>'):(esc(n.spo2)+"<small>%</small>");
      var gps=(n.gpsValid&&n.lat!==null&&n.lon!==null)
        ?('<a href="https://www.google.com/maps?q='+n.lat+','+n.lon+'" target="_blank" rel="noopener noreferrer">'+esc(n.gps)+'</a>')
        :esc(n.gps);
      var statePill=n.fall?'<span class="pill pill--bad">Alerta</span>':"";
      return '<article class="'+cls+'">'
        +'<header class="node-head"><h3>'+icon("node")+'Persona '+esc(n.id)+'</h3>'+statePill+'</header>'
        +'<div class="metrics">'
        +'<div class="metric"><span class="metric-label">'+icon("pulse")+'Pulso</span><span class="metric-value">'+bpm+'</span></div>'
        +'<div class="metric"><span class="metric-label">'+icon("drop")+'Oxígeno</span><span class="metric-value">'+spo2+'</span></div>'
        +'</div>'
        +'<dl class="facts">'
        +'<div><dt>Estado de alerta</dt><dd class="'+(n.fall?"text-bad":"")+'">'+(n.fall?(n.manualHelp?"Solicita rescate":"Posible caída"):"Sin alertas")+'</dd></div>'
        +'<div><dt>Ubicación</dt><dd>'+gps+'</dd></div>'
        +'</dl></article>';
    }).join("");

    $("stats").innerHTML=[
      ["Paquetes válidos",d.stats.valid],
      ["Paquetes inválidos",d.stats.invalid],
      ["Pruebas HOLA",d.stats.hello],
      ["Errores UART",d.stats.uart],
      ["Diagnóstico",d.stats.diag?"Activo":"Inactivo"],
      ["Memoria libre",d.device.free_heap]
    ].map(function(row){
      return '<div class="stat"><span>'+esc(row[0])+'</span><strong>'+esc(row[1])+'</strong></div>';
    }).join("");

    document.title=(alerts.length?"Se necesita auxilio · ":"")+"Gateway · Monitoreo de caídas";
  }

  function updateBanner(d){
    var b=$("banner"), msg="", cls="banner";
    if(d){
      var alerts=d.nodes.filter(function(n){return n.fall});
      if(alerts.length){
        msg="<strong>Se necesita auxilio</strong><span>"+alerts.map(function(n){return esc(n.notice)}).join("<br>")+"</span>";
        cls+=" banner--bad";
      }
    }
    if(!msg){
      b.hidden=true;
      b.innerHTML="";
      return;
    }
    b.hidden=false;
    b.className=cls;
    b.innerHTML=icon("alert")+"<div>"+msg+"</div>";
  }

  function delayFor(d){
    if(document.hidden) return 0;
    if(!d) return Math.min(30000,5000*Math.pow(1.7,Math.max(0,errors-1)));
    if(d.nodes.some(function(n){return n.fall})) return 2500;
    return 3000;
  }

  function schedule(ms){
    clearTimeout(timer);
    timer=null;
    if(paused||document.hidden) return;
    timer=setTimeout(function(){refresh(false)},ms);
  }

  async function refresh(force){
    if(paused&&!force) return;
    clearTimeout(timer);
    timer=null;
    var my=++seq;
    if(ctrl) ctrl.abort();
    var localCtrl=new AbortController();
    ctrl=localCtrl;
    var limit=setTimeout(function(){localCtrl.abort()},8000);
    var btn=$("refreshBtn");
    btn.querySelector(".btn-label").textContent="Actualizando…";
    btn.disabled=true;
    var stage="request";
    try{
      var res=await fetch("/api/estado",{cache:"no-store",signal:localCtrl.signal,headers:{"Accept":"application/json"}});
      if(!res.ok) throw new Error("HTTP "+res.status);
      stage="json";
      var d=await res.json();
      if(my!==seq) return;
      stage="render";
      errors=0;
      updatedAt=Date.now();
      render(d);
      updateBanner(d);
      schedule(delayFor(d));
    }catch(err){
      if(my!==seq) return;
      errors++;
      console.warn("No se pudo actualizar el panel del gateway; se reintentará.",stage,err);
      schedule(delayFor(null));
    }finally{
      clearTimeout(limit);
      if(my===seq){
        btn.querySelector(".btn-label").textContent="Actualizar";
        btn.disabled=false;
        ctrl=null;
      }
    }
  }

  function setPaused(p){
    paused=p;
    var btn=$("pauseBtn");
    btn.setAttribute("aria-pressed",p?"true":"false");
    btn.setAttribute("aria-label",p?"Reanudar actualización":"Pausar actualización");
    btn.title=btn.getAttribute("aria-label");
    btn.querySelector(".btn-label").textContent=p?"Reanudar":"Pausar";
    btn.querySelector("use").setAttribute("href",p?"#i-play":"#i-pause");
    if(p){
      clearTimeout(timer);
      timer=null;
      $("autoNote").textContent="Actualización pausada";
    }else{
      $("autoNote").textContent="Actualización automática adaptativa";
      refresh(false);
    }
  }

  $("refreshBtn").addEventListener("click",function(){refresh(true)});
  $("pauseBtn").addEventListener("click",function(){setPaused(!paused)});

  document.addEventListener("visibilitychange",function(){
    if(document.hidden){
      clearTimeout(timer);
      timer=null;
    }else if(!paused){
      refresh(false);
    }
  });

  setInterval(function(){
    if(!updatedAt) return;
    var s=Math.max(0,Math.floor((Date.now()-updatedAt)/1000));
    $("lastUpdate").textContent=s<2?"Actualizado ahora":"Actualizado hace "+s+" s";
  },1000);

  refresh(false);
})();
</script>
</body>
</html>)rawliteral";

String jsonEsc(const String& s) {
  String o; o.reserve(s.length() + 8);
  for (size_t i = 0; i < s.length(); ++i) {
    char c = s[i];
    if (c == '\\' || c == '"') { o += '\\'; o += c; }
    else if (c == '\n') o += "\\n";
    else if (c == '\r') o += "\\r";
    else if (c == '\t') o += "\\t";
    else if ((uint8_t)c < 0x20) { char b[7]; snprintf(b, sizeof(b), "\\u%04x", c); o += b; }
    else o += c;
  }
  return o;
}

String uptimeStr(uint32_t ms) {
  uint32_t s = ms / 1000;
  uint32_t d = s / 86400; s %= 86400;
  uint32_t h = s / 3600; s %= 3600;
  uint32_t m = s / 60; s %= 60;
  char b[48];
  snprintf(b, sizeof(b), "%lud %02lu:%02lu:%02lu", (unsigned long)d, (unsigned long)h, (unsigned long)m, (unsigned long)s);
  return String(b);
}

String memoriaStr() {
  char b[36];
  snprintf_P(b, sizeof(b), PSTR("%.1f kB (max %.1f kB)"),
    ESP.getFreeHeap() / 1024.0, ESP.getMaxFreeBlockSize() / 1024.0);
  return String(b);
}

String edadNodo(const PanelNodos::Estado& n, uint32_t ahora) {
  if (!n.recibido) return String(F("sin recepcion"));
  uint32_t ms = ahora - n.ultimoPaquete;
  char b[32];
  if (ms < 1000) snprintf_P(b, sizeof(b), PSTR("hace %lu ms"), (unsigned long)ms);
  else snprintf_P(b, sizeof(b), PSTR("hace %lu s"), (unsigned long)(ms / 1000));
  return String(b);
}

String gpsTexto(const PanelNodos::Estado& n, uint32_t ahora) {
  if (!n.reciente(ahora)) return String(F("Sin ubicación reciente"));
  if (!n.lectura.gpsValido) return String(F("Ubicación no disponible"));
  char b[48];
  snprintf_P(b, sizeof(b), PSTR("%.5f, %.5f"), n.lectura.latitud, n.lectura.longitud);
  return String(b);
}

// No construir la respuesta completa en el heap: Cloud y TCP comparten la RAM.
// Print conserva las conversiones numericas y F() mantiene los literales en flash.
class JsonPorBloques : public Print {
 public:
  size_t write(uint8_t c) override {
    bloque[usados++] = static_cast<char>(c);
    if (usados == sizeof(bloque)) enviar();
    return 1;
  }

  template<typename T> JsonPorBloques& operator+=(const T& valor) {
    print(valor);
    return *this;
  }

  void enviar() {
    if (!usados) return;
    server.sendContent(bloque, usados);
    usados = 0;
  }

 private:
  char bloque[256];
  size_t usados = 0;
};

void manejarRaiz() {
  server.sendHeader(F("Cache-Control"), F("no-store, max-age=0"));
  server.sendHeader(F("X-Content-Type-Options"), F("nosniff"));
  server.sendHeader(F("Referrer-Policy"), F("no-referrer"));
  server.send_P(200, "text/html; charset=utf-8", PAGINA_HTML);
}

void manejarEstado() {
  uint32_t ahora = millis();
  server.sendHeader(F("Cache-Control"), F("no-store, max-age=0"));
  server.sendHeader(F("X-Content-Type-Options"), F("nosniff"));
  if (!server.chunkedResponseModeStart(200, "application/json; charset=utf-8")) {
    server.send(505, "application/json", "{\"error\":\"Se requiere HTTP/1.1\"}");
    return;
  }
  JsonPorBloques json;
  json += '{';

  char chip[16];
  snprintf_P(chip, sizeof(chip), PSTR("%08X"), (unsigned)ESP.getChipId());
  json += F("\"device\":{\"model\":\"ESP8266 D1 mini\",\"gateway_addr\":\"100\",\"firmware\":\"Gateway_ESP8266_Diagnostico\",\"chip_id\":\"");
  json += chip;
  json += F("\",\"uptime\":\""); json += jsonEsc(uptimeStr(ahora));
  json += F("\",\"free_heap\":\""); json += jsonEsc(memoriaStr());
  json += F("\",\"reset_reason\":\""); json += jsonEsc(ESP.getResetReason());
  json += F("\"},");

  bool wifiConectado = WiFi.status() == WL_CONNECTED;
  json += F("\"wifi\":{\"connected\":");
  json += wifiConectado ? F("true") : F("false");
  json += F(",\"ssid\":\""); json += jsonEsc(WiFi.SSID());
  json += F("\",\"ip\":\""); json += (wifiConectado ? WiFi.localIP().toString() : String(F("0.0.0.0")));
  json += F("\",\"mask\":\""); json += (wifiConectado ? WiFi.subnetMask().toString() : String('-'));
  json += F("\",\"gateway\":\""); json += (wifiConectado ? WiFi.gatewayIP().toString() : String('-'));
  json += F("\",\"dns\":\""); json += (wifiConectado ? WiFi.dnsIP().toString() : String('-'));
  json += F("\",\"mac\":\""); json += WiFi.macAddress();
  json += F("\",\"rssi\":"); json += wifiConectado ? String(WiFi.RSSI()) : String('0');
  json += F(",\"channel\":\""); json += wifiConectado ? String(WiFi.channel()) : String('-');
  json += F("\"},");

  String thingEfectivo = ArduinoCloud.getThingId();
  if (!thingEfectivo.length() || thingEfectivo.startsWith("xxxx")) thingEfectivo = String(F(CLOUD_THING_ID));
  json += F("\"cloud\":{\"credentials\":");
  json += credencialesCloudCompletas() ? F("true") : F("false");
  json += F(",\"started\":"); json += cloudIniciado ? F("true") : F("false");
  json += F(",\"connected\":"); json += cloudConectado() ? F("true") : F("false");
  json += F(",\"device\":\""); json += jsonEsc(String(F(DEVICE_LOGIN_NAME)));
  json += F("\",\"thing\":\""); json += jsonEsc(thingEfectivo);
  json += F("\"},");

  char paso[48];
  snprintf_P(paso, sizeof(paso), PSTR("%u/8 fase %u"), (unsigned)datosGateway.radio.pasoRadio, (unsigned)datosGateway.radio.faseRadio);
  json += F("\"lora\":{\"ready\":");
  json += datosGateway.radio.loraDisponible ? F("true") : F("false");
  json += F(",\"baud\":"); json += String(baudLoRaGateway());
  json += F(",\"pins\":\"RX D6/GPIO12, TX D5/GPIO14\",\"band\":\"433 MHz\",\"params\":\"SF9 BW7 CR1 P12\",\"step\":\"");
  json += jsonEsc(String(paso));
  json += F("\",\"signalGuide\":{\"nominal\":"); json += CalidadEnlace::SENSIBILIDAD;
  json += F(",\"good\":"); json += CalidadEnlace::BUENA;
  json += F(",\"caution\":"); json += CalidadEnlace::ATENCION;
  json += F(",\"weak\":"); json += CalidadEnlace::DEBIL;
  json += F(",\"gapMs\":"); json += CalidadEnlace::PAUSA;
  json += F(",\"staleMs\":"); json += CalidadEnlace::SIN_CONEXION;
  json += F("}},\"nodes\":[");

  for (unsigned i = 0; i < ProtocoloLoRa::NUM_NODOS; ++i) {
    const PanelNodos::Estado& n = datosGateway.nodos[i];
    bool reciente = n.reciente(ahora);
    bool gpsValido = reciente && n.lectura.gpsValido;
    if (i) json += ',';
    json += F("{\"id\":"); json += String(i + 1);
    json += F(",\"recent\":"); json += reciente ? F("true") : F("false");
    json += F(",\"bpm\":\""); json += n.ultimoPulso >= 0 ? String(n.ultimoPulso) : String('-');
    json += F("\",\"spo2\":\""); json += n.ultimaSaturacion >= 0 ? String(n.ultimaSaturacion) : String('-');
    json += F("\",\"fall\":"); json += n.lectura.caida ? F("true") : F("false");
    json += F(",\"manualHelp\":"); json += n.auxilioManual ? F("true") : F("false");
    json += F(",\"gps\":\""); json += jsonEsc(gpsTexto(n, ahora));
    json += F("\",\"gpsValid\":"); json += gpsValido ? F("true") : F("false");
    json += F(",\"lat\":"); if (gpsValido) { char b[20]; snprintf_P(b, sizeof(b), PSTR("%.6f"), n.lectura.latitud); json += b; } else json += F("null");
    json += F(",\"lon\":"); if (gpsValido) { char b[20]; snprintf_P(b, sizeof(b), PSTR("%.6f"), n.lectura.longitud); json += b; } else json += F("null");
    json += F(",\"rssi\":\""); json += n.recibido ? String(n.lectura.rssi) : String('-');
    char snr[16];
    if (n.recibido) snprintf_P(snr, sizeof(snr), PSTR("%.1f"), n.lectura.snr); else strcpy(snr, "-");
    json += F("\",\"snr\":\""); json += snr;
    json += F("\",\"pkts\":"); json += String(n.paquetes);
    json += F(",\"rxIntervalMs\":");
    if (n.paquetes >= 2) json += n.intervaloRecepcion; else json += F("null");
    json += F(",\"dup\":"); json += String(n.duplicados);
    json += F(",\"event\":\""); json += jsonEsc(reciente ? String(n.lectura.evento) : String(F("SIN DATOS")));
    char aviso[PanelNodos::CAPACIDAD_AVISO];
    PanelNodos::resumen(n, i + 1, ahora, aviso, sizeof(aviso));
    json += F("\",\"notice\":\""); json += jsonEsc(String(aviso));
    json += F("\",\"age\":\""); json += jsonEsc(edadNodo(n, ahora));
    json += F("\",\"link\":{\"status\":\""); json += CalidadEnlace::clave(n.enlace.nivel(ahora));
    json += F("\",\"samples\":"); json += n.enlace.cantidad;
    json += F(",\"ageMs\":"); json += n.enlace.edad(ahora);
    json += F(",\"pauses\":"); json += n.enlace.pausasRecientes(ahora);
    json += F(",\"maxGapMs\":"); json += n.enlace.mayorPausa(ahora);
    json += F("}}");
  }

  json += F("],\"stats\":{\"valid\":"); json += String(datosGateway.paquetesRecibidos);
  json += F(",\"invalid\":"); json += String(datosGateway.paquetesInvalidos);
  json += F(",\"hello\":"); json += String(datosGateway.pruebasRecibidas);
  json += F(",\"uart\":"); json += String(datosGateway.radio.erroresUART);
  json += F(",\"diag\":"); json += datosGateway.monitor.diagnosticoDetallado ? F("true") : F("false");
  json += F("}}");

  json.enviar();
  server.chunkedResponseFinalize();
}

void manejarNoEncontrado() {
  if (server.uri().startsWith("/api/")) {
    server.send(404, "application/json; charset=utf-8", "{\"error\":\"no encontrado\"}");
    return;
  }
  server.sendHeader("Location", "/");
  server.send(302, "text/plain", "");
}
} // namespace

void iniciarWebServidor() {
  server.on("/", HTTP_GET, manejarRaiz);
  server.on("/api/estado", HTTP_GET, manejarEstado);
  server.on("/favicon.ico", HTTP_GET, []() { server.send(204, "image/x-icon", ""); });
  server.onNotFound(manejarNoEncontrado);
  server.begin();
  servidorIniciado = true;
  Serial.println(F("WEB: servidor iniciado en puerto 80"));
}

void atenderWebServidor() {
  if (!servidorIniciado) return;
  static String ultimaIP;
  if (WiFi.status() == WL_CONNECTED) {
    String ip = WiFi.localIP().toString();
    if (ip != ultimaIP) {
      ultimaIP = ip;
      Serial.print(F("WEB: abra http://"));
      Serial.print(ip);
      Serial.println('/');
    }
  } else {
    ultimaIP = "";
  }
  server.handleClient();
}
