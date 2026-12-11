// Ejecuta el JavaScript real del panel con reloj, red y DOM simulados.
const fs = require('node:fs');
const path = require('node:path');
const vm = require('node:vm');
const assert = require('node:assert/strict');
const source = fs.readFileSync(path.join(__dirname,'../firmware/Gateway_ESP8266_Diagnostico/WebServidorGateway.cpp'),'utf8');
const html = source.match(/R"rawliteral\(([\s\S]*?)\)rawliteral"/)[1];
const script = [...html.matchAll(/<script>([\s\S]*?)<\/script>/g)].map(m=>m[1]).join('\n');
function element(){return {children:{},events:{},attrs:{},textContent:'',innerHTML:'',className:'',hidden:false,
  classList:{add(){},remove(){}},querySelector(k){return this.children[k]||(this.children[k]=element());},
  setAttribute(k,v){this.attrs[k]=v;},getAttribute(k){return this.attrs[k];},addEventListener(k,v){this.events[k]=v;}};}
const elements = Object.fromEntries([...html.matchAll(/\bid="([^"]+)"/g)].map(m=>[m[1],element()]));
let now=100000, fail=false, badJson=false, badData=false, tick;
const guide={nominal:-129,good:-105,caution:-115,weak:-122,gapMs:6000,staleMs:12000};
function person(id,rssi,status){return {id,recent:true,bpm:'78',spo2:'98',fall:false,gpsValid:false,rssi:String(rssi),snr:'9.5',notice:'Sin alertas',
  link:{status,samples:5,ageMs:0,pauses:0,maxGapMs:3000,history:[[12000,rssi,9.5],[9000,rssi,9.5],[6000,rssi,9.5],[3000,rssi,9.5],[0,rssi,9.5]]}};}
const data={device:{},wifi:{connected:true,rssi:-60},cloud:{},lora:{ready:true,signalGuide:guide},stats:{},nodes:[person(1,-90,'good'),person(2,-120,'weak')]};
const context=vm.createContext({document:{getElementById(id){assert(elements[id],id);return elements[id];},hidden:false,addEventListener(){}},
  AbortController,Date:{now:()=>now},Math,Number,Object,console:{warn(){}},setTimeout(){return 1;},clearTimeout(){},setInterval(fn){tick=fn;},
  fetch:async()=>{if(fail)throw Error('sin gateway');return {ok:true,json:async()=>{
    if(badJson)throw new SyntaxError('JSON truncado');return badData?null:data;
  }};}});
const drain=async()=>{for(let i=0;i<12;i++)await Promise.resolve();};
async function refresh(){elements.refreshBtn.events.click();await drain();}
(async()=>{
  new vm.Script(script).runInContext(context);await drain();
  let cards=elements.signalCards.innerHTML;
  assert(elements.nodes.innerHTML.includes('Pulso')&&elements.nodes.innerHTML.includes('Oxígeno'));
  assert(elements.nodes.innerHTML.includes('78<small>lpm')&&elements.nodes.innerHTML.includes('98<small>%'));
  assert(elements.nodes.innerHTML.includes('Sin alertas')&&!elements.nodes.innerHTML.includes('Sin conexión'));
  assert(cards.includes('Persona 1')&&cards.includes('Persona 2')&&cards.includes('Buena')&&cards.includes('Débil'));
  assert(cards.includes('39<small>dB')&&cards.includes('-90')&&cards.includes('9.5')&&!/NaN|Infinity|undefined/.test(cards));
  assert(cards.includes('Último RSSI')&&cards.includes('Último SNR')&&cards.includes('Ganancia (margen)'));
  assert(!/<svg|<polyline|signal-scale|signal-axis/.test(cards));
  // Los valores corresponden al ultimo paquete, incluso con historial distinto.
  data.nodes[0].rssi='-52';data.nodes[0].snr='-2.5';
  await refresh();
  const firstCard=()=>elements.signalCards.innerHTML.split('</article>')[0];
  assert(firstCard().includes('-52<small>dBm')&&firstCard().includes('77<small>dB')&&firstCard().includes('>-2.5<'));
  now+=7000;tick();assert(elements.signalCards.innerHTML.includes('>Buena<'));
  now+=6000;tick();assert(elements.signalCards.innerHTML.includes('>Buena<'));
  assert(!elements.signalCards.innerHTML.includes('Sin conexión'));
  data.nodes[0].recent=false;data.nodes[0].link.status='offline';await refresh();
  assert(elements.nodes.innerHTML.includes('78<small>lpm')&&elements.nodes.innerHTML.includes('98<small>%'));
  assert(!elements.nodes.innerHTML.includes('Sin conexión'));
  assert(elements.signalCards.innerHTML.includes('>Buena<'));
  assert(!elements.signalCards.innerHTML.includes('Sin conexión'));
  data.nodes[0].link.status='intermittent';await refresh();
  assert(elements.signalCards.innerHTML.includes('>Buena<'));
  data.nodes[0].recent=true;data.nodes[0].link.status='good';
  assert(firstCard().includes('-52<small>dBm')&&firstCard().includes('>-2.5<'));
  assert(!elements.signalCards.innerHTML.includes('signal-marker'));
  await refresh();elements.pauseBtn.events.click();
  assert(elements.signalCards.innerHTML.includes('>Buena<')&&!elements.signalCards.innerHTML.includes('signal-marker'));
  elements.pauseBtn.events.click();await drain();
  fail=true;await refresh();assert(elements.signalCards.innerHTML.includes('>Buena<'));
  assert(firstCard().includes('77<small>dB')&&firstCard().includes('>-2.5<'));
  assert(elements.banner.hidden);
  fail=false;badJson=true;await refresh();
  assert(elements.banner.hidden&&elements.signalCards.innerHTML.includes('>Buena<'));
  badJson=false;badData=true;await refresh();
  assert(elements.banner.hidden&&elements.signalCards.innerHTML.includes('>Buena<'));
  badData=false;await refresh();assert(elements.banner.hidden);
  data.nodes[0].fall=true;data.nodes[0].notice='Persona 1: se ha detectado una posible caída. Necesita auxilio.';
  await refresh();assert(!elements.banner.hidden&&elements.banner.innerHTML.includes('Se necesita auxilio'));
  data.nodes[0].fall=false;data.nodes[0].notice='Sin alertas';await refresh();assert(elements.banner.hidden);
  fail=false;data.nodes[0].snr='0.0';await refresh();assert(firstCard().includes('>0.0<'));
  data.nodes[0].snr='-';await refresh();assert(firstCard().includes('Último SNR</div><div class="signal-power">—</div>'));
  fail=false;data.nodes[0]=person(1,-90,'waiting');Object.assign(data.nodes[0].link,{samples:0,history:[]});
  await refresh();assert(elements.signalCards.innerHTML.includes('Sin mediciones'));
  assert.equal((firstCard().match(/signal-power">—/g)||[]).length,3);
  assert(!/NaN|Infinity|undefined/.test(elements.signalCards.innerHTML));
  console.log('OK: tarjetas sin graficas, ultimos valores, pausa, fallos de red/JSON/vista y recuperacion');
})().catch(e=>{console.error(e);process.exitCode=1;});
