// Ejecuta el generador JSON real; limita cada String a 512 bytes para detectar
// regresiones que vuelvan a construir la respuesta completa en el heap.
const fs = require('node:fs');
const path = require('node:path');
const cp = require('node:child_process');
const assert = require('node:assert/strict');
const root = path.resolve(__dirname, '..');
const build = path.join(root, '.verificacion', 'web-estado-test');
fs.mkdirSync(build, {recursive:true});
const source = fs.readFileSync(path.join(root, 'firmware/Gateway_ESP8266_Diagnostico/WebServidorGateway.cpp'), 'utf8');
const actual = source.slice(source.indexOf('String jsonEsc('), source.indexOf('void manejarNoEncontrado('));
const cpp = String.raw`
#include <algorithm>
#include <cassert>
#include <cmath>
#include <cstdint>
#include <cstdio>
#include <cstring>
#include <iostream>
#include <sstream>
#include <stdexcept>
#include <string>
#include <type_traits>
#include "EstadoNodos.h"
#define F(x) x
#define PSTR(x) x
#define PROGMEM
#define snprintf_P snprintf
#define CLOUD_THING_ID "thing-test"
#define DEVICE_LOGIN_NAME "device-test"
class String {
  std::string value;
  void check() const { if(value.size()>512) throw std::runtime_error("String supera 512 bytes"); }
 public:
  String() = default;
  String(const char* s):value(s) {check();}
  String(char c):value(1,c) {}
  template<class T,typename=std::enable_if_t<std::is_arithmetic_v<T>>> String(T n):value(std::to_string(n)) {check();}
  size_t length() const {return value.size();}
  void reserve(size_t n) {if(n>512) throw std::runtime_error("Reserva grande en el heap");value.reserve(n);}
  char operator[](size_t n) const {return value[n];}
  bool startsWith(const char* s) const {return value.rfind(s,0)==0;}
  String& operator+=(char c) {value+=c;check();return *this;}
  String& operator+=(const char* s) {value+=s;check();return *this;}
  friend std::ostream& operator<<(std::ostream& o,const String& s) {return o<<s.value;}
};
class Print {
 public:
  virtual ~Print()=default;
  virtual size_t write(uint8_t)=0;
  template<class T> size_t print(const T& v) {
    std::ostringstream o;
    if constexpr(std::is_same_v<T,uint8_t> || std::is_same_v<T,int8_t>) o<<+v;
    else o<<v;
    std::string s=o.str();for(uint8_t c:s) write(c);return s.size();
  }
};
struct MockServer {
  std::string body;size_t chunks=0,maxChunk=0;bool finished=false;
  void sendHeader(const char*,const char*) {}
  bool chunkedResponseModeStart(int code,const char*) {assert(code==200);return true;}
  void send(int,const char*,const char*) {throw std::runtime_error("Respuesta HTTP inesperada");}
  void send_P(int,const char*,const char*) {}
  void sendContent(const char* p,size_t n) {assert(n<=256);body.append(p,n);++chunks;maxChunk=std::max(maxChunk,n);}
  void chunkedResponseFinalize() {finished=true;}
} server;
const char PAGINA_HTML[]="";
struct MockESP {
  unsigned getChipId() {return 123;}
  unsigned getFreeHeap() {return 4936;}
  unsigned getMaxFreeBlockSize() {return 2400;}
  String getResetReason() {return "Prueba \"JSON\"\n\t\\ control:\x01";}
} ESP;
struct MockIP {String toString() {return "192.168.100.63";}};
constexpr int WL_CONNECTED=3;
bool wifiConnected=true,cloudIniciado=true;
struct MockWiFi {
  int status() {return wifiConnected?WL_CONNECTED:0;}
  String SSID() {return "Red \"local\"\\prueba";}
  MockIP localIP() {return {};}
  MockIP subnetMask() {return {};}
  MockIP gatewayIP() {return {};}
  MockIP dnsIP() {return {};}
  String macAddress() {return "00:11:22:33:44:55";}
  int RSSI() {return -60;}
  int channel() {return 6;}
} WiFi;
struct MockCloud {String getThingId() {return "xxxx";}} ArduinoCloud;
bool credencialesCloudCompletas() {return true;}
bool cloudConectado() {return true;}
uint32_t reloj=181000;
uint32_t millis() {return reloj;}
unsigned baudLoRaGateway() {return 9600;}
struct {
  PanelNodos::Estado nodos[ProtocoloLoRa::NUM_NODOS];
  struct {unsigned pasoRadio=8,faseRadio=0,erroresUART=0;bool loraDisponible=true;} radio;
  struct {bool diagnosticoDetallado=false;} monitor;
  unsigned paquetesRecibidos=120,paquetesInvalidos=0,pruebasRecibidas=0;
} datosGateway;
`;
const main = String.raw`
int main(int argc,char** argv) {
  std::string modo=argc>1?argv[1]:"normal";
  if(modo!="sin-datos") {
    for(unsigned i=0;i<ProtocoloLoRa::NUM_NODOS;++i) {
      ProtocoloLoRa::Lectura lectura;
      lectura.rssi=-56-i;lectura.snr=11.0f-i;lectura.bpm=68;lectura.spo2=99;
      lectura.gpsValido=true;lectura.latitud=4.123456;lectura.longitud=-74.123456;
      strcpy(lectura.evento,i?"SOS":"DATA");lectura.caida=i;
      for(uint32_t t=1000;t<=178000;t+=3000) datosGateway.nodos[i].actualizar(lectura,t);
      assert(datosGateway.nodos[i].enlace.cantidad==60);
      if(modo=="parciales") {
        lectura.bpm=i?-1:75;lectura.spo2=i?97:-1;
        datosGateway.nodos[i].actualizar(lectura,178001);
      }
      if(modo=="parciales" || modo=="desconectado") {
        lectura.bpm=-1;lectura.spo2=-1;
        datosGateway.nodos[i].actualizar(lectura,178002);
        assert(datosGateway.nodos[i].lectura.bpm==-1);
        assert(datosGateway.nodos[i].lectura.spo2==-1);
      }
    }
    if(modo=="desconectado") reloj=200001;
  } else {wifiConnected=false;}
  manejarEstado();
  assert(server.finished && server.chunks>1 && server.maxChunk<=256);
  std::cout<<server.body;
}
`;
const cppPath=path.join(build,'web_estado_test.cpp'), exePath=path.join(build,'web_estado_test.exe');
fs.writeFileSync(cppPath,cpp+actual+main);
cp.execFileSync('g++',['-std=c++17','-Wall','-Wextra','-Werror','-I'+path.join(root,'firmware/Gateway_ESP8266_Diagnostico'),cppPath,'-o',exePath],{stdio:'inherit'});
const data=JSON.parse(cp.execFileSync(exePath,{encoding:'utf8'}));
assert.equal(data.nodes.length,2);
assert.equal(data.nodes[0].rssi,'-56');assert.equal(data.nodes[0].snr,'11.0');
assert.equal(data.nodes[0].link.samples,60);assert.equal(data.nodes[0].link.status,'good');
assert.equal(data.nodes[1].manualHelp,true);assert(data.nodes[1].notice.includes('solicita rescate'));
assert.equal(data.nodes[0].lat,4.123456);assert.equal(data.nodes[0].lon,-74.123456);
assert.equal(data.wifi.ssid,'Red "local"\\prueba');
assert.equal(data.device.reset_reason,'Prueba "JSON"\n\t\\ control:\x01');
assert(!('history' in data.nodes[0].link));
assert.equal(data.cloud.thing,'thing-test');
assert.equal(data.nodes[0].bpm,'68');assert.equal(data.nodes[0].spo2,'99');
const partial=JSON.parse(cp.execFileSync(exePath,['parciales'],{encoding:'utf8'}));
assert.equal(partial.nodes[0].bpm,'75');assert.equal(partial.nodes[0].spo2,'99');
assert.equal(partial.nodes[1].bpm,'68');assert.equal(partial.nodes[1].spo2,'97');
const stale=JSON.parse(cp.execFileSync(exePath,['desconectado'],{encoding:'utf8'}));
assert(stale.nodes.every(n=>!n.recent&&n.bpm==='68'&&n.spo2==='99'));
const empty=JSON.parse(cp.execFileSync(exePath,['sin-datos'],{encoding:'utf8'}));
assert.equal(empty.wifi.connected,false);assert.equal(empty.wifi.rssi,0);
assert(empty.nodes.every(n=>n.rssi==='-'&&n.snr==='-'&&n.link.samples===0&&n.link.status==='waiting'));
assert(empty.nodes.every(n=>n.bpm==='-'&&n.spo2==='-'));
console.log('OK: JSON por bloques, GPS, SOS y ultimas mediciones validas independientes con paquetes NA y desconexion');
