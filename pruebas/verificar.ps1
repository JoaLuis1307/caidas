# Script heredado: espera el sketch monolitico antiguo y ya no se usa.
# Para el codigo modular actual ejecute verificar_lora.ps1.
$ErrorActionPreference = 'Stop'
$base = Split-Path -Parent $PSScriptRoot
$salida = Join-Path $base '.verificacion'
New-Item -ItemType Directory -Path $salida -Force | Out-Null
$nodo = Get-Content -Raw -LiteralPath (Join-Path $base 'firmware\Nodo_ESP32C3_Diagnostico/Nodo_ESP32C3_Diagnostico.ino')
$menu = Get-Content -Raw -LiteralPath (Join-Path $base 'firmware\Nodo_ESP32C3_Diagnostico/MenuSerialNodo.h')
$gateway = Get-Content -Raw -LiteralPath (Join-Path $base 'firmware\Gateway_ESP8266_Diagnostico/Gateway_ESP8266_Diagnostico.ino')
$cloud = Get-Content -Raw -LiteralPath (Join-Path $base 'firmware\Gateway_ESP8266_Diagnostico/ConexionCloud.h')
function ExtraerFuncion([string]$codigo, [string]$firma) {
    $inicio = $codigo.IndexOf($firma)
    if ($inicio -lt 0) { throw "Funcion ausente: $firma" }
    $llave = $codigo.IndexOf('{', $inicio)
    $nivel = 1
    $fin = $llave + 1
    while ($nivel -gt 0) {
        if ($codigo[$fin] -eq '{') { $nivel++ }
        if ($codigo[$fin] -eq '}') { $nivel-- }
        $fin++
    }
    return $codigo.Substring($inicio, $fin - $inicio)
}
$soporte = @'
#include <string>
#include <sstream>
#include <iostream>
#include <algorithm>
#include <cmath>
#include <cstring>
#include <cstdio>
#include <cstdint>
#include <cassert>
#include "../firmware/Gateway_ESP8266_Diagnostico/EstadoNodos.h"
#include "../firmware/Nodo_ESP32C3_Diagnostico/ConfigNodo.h"
class String {
 std::string v;
 public:
 String(const char* s=""):v(s){}
 String(unsigned long n):v(std::to_string(n)){}
 const char* c_str()const{return v.c_str();}
 void trim(){auto a=v.find_first_not_of(" \t\r\n");auto b=v.find_last_not_of(" \t\r\n");v=a==std::string::npos?"":v.substr(a,b-a+1);}
 bool startsWith(const char* s)const{return v.rfind(s,0)==0;}
 bool operator==(const char* s)const{return v==s;}
 friend std::ostream& operator<<(std::ostream& o,const String& s){return o<<s.v;}
};
struct Location {float lat,lon;Location(float a,float b):lat(a),lon(b){}};
struct CloudLocation {
 Location valor{0,0};
 CloudLocation& operator=(Location posicion){valor=posicion;return *this;}
 Location getValue(){return valor;}
};
struct Monitor {
 std::ostringstream texto;
 template<class T> void print(const T& x){texto<<x;}
 template<class T> void print(const T& x,int){texto<<x;}
 template<class T> void println(const T& x){texto<<x<<'\n';}
 template<class T> void println(const T& x,int){texto<<x<<'\n';}
 void println(){texto<<'\n';}
 template<class... T> void printf(const char*,T...){}
} Serial;
class HardwareSerial {
 public:
 explicit HardwareSerial(int){}
 std::string entrada, ultimaTX;
 unsigned escrituras=0;
 int available(){return entrada.size();}
 int read(){char c=entrada[0];entrada.erase(0,1);return c;}
 size_t write(const uint8_t* datos,size_t n){ultimaTX.assign((const char*)datos,n);escrituras++;return n;}
};
uint32_t reloj=10000;
uint32_t millis(){return reloj;}
void digitalWrite(int,bool){}
template<class T> T constrain(T x,T lo,T hi){return std::max(lo,std::min(x,hi));}
#define F(x) x
#define RAD_TO_DEG 57.29577951308232
#define BUZZER_PIN 1
#define HIGH true
#define LOW false
bool maxDisponible=true,mpuDisponible=false,diagnosticoDetallado=false;
int32_t bpm=75,spo2=98;
int8_t bpmValido=1,spo2Valido=1;
int indice=0;
const int NUM_MUESTRAS=100;
uint32_t irBuffer[NUM_MUESTRAS],redBuffer[NUM_MUESTRAS];
uint32_t red=0,ir=0,ultimoReporteMAX=0,ultimaMuestraMAX=10000,ultimaBiometria=10000;
const uint32_t UMBRAL_DEDO=10000,EDAD_MAX_GPS=5000,EDAD_MAX_MUESTRA=500,EDAD_MAX_BIOMETRIA=6000;
struct Posicion {double lat(){return 0;}double lng(){return 0;}};
struct Satelites {bool isValid(){return false;}uint32_t age(){return 0;}uint32_t value(){return 0;}};
struct GPS {Posicion location;Satelites satellites;} gps;
bool ubicacionGPSValida(){return false;}
struct Sensor {void check(){}bool available(){return false;}uint32_t getFIFORed(){return 0;}uint32_t getFIFOIR(){return 0;}void nextSample(){}} sensor;
void calcularBiometria(){}
void encolarEvento(const char*,bool=true);
void atenderConfiguracion(){}
'@
$variables = $nodo.Substring($nodo.IndexOf('float ax, ay, az;'), $nodo.IndexOf('// ANTIRREBOTE')-$nodo.IndexOf('float ax, ay, az;'))
$radio = $nodo.Substring($nodo.IndexOf('#define LORA_RX'), $nodo.IndexOf('bool ubicacionGPSValida();')-$nodo.IndexOf('#define LORA_RX'))
$funciones = @(
  'void quitarPrimeroLoRa()', 'void quitarPosicionLoRa(uint8_t posicion)', 'bool biometriaReciente()',
  'void encolarEvento(const char* evento, bool incluirGPS) {', 'void resultadoRadio(bool ok)',
  'void atenderLoRa()', 'void leerMAX30102()', 'void activarAlerta()', 'void cancelarAlerta()',
  'float calcularOrientacion()', 'void registrarImpacto()', 'void detectarCaida()'
) | ForEach-Object { ExtraerFuncion $nodo $_ }
$funcionesMenu = @('void pausarTransmision()', 'void reanudarTransmision()') | ForEach-Object { ExtraerFuncion $menu $_ }
$pruebas = @'
void reiniciar(){
 reloj=10000;estado=NORMAL;alertaActiva=false;aceleracionG=1;velocidadAngular=0;
 refX=0;refY=0;refZ=9.80665;ax=0;ay=0;az=9.80665;inicioReposo=0;huboCaidaLibre=false;
 cantidadLoRa=0;cabezaLoRa=0;esperandoRadio=false;transmisionHabilitada=true;loraDisponible=true;
 ultimoEnvioPeriodico=reloj;proximoEnvioLoRa=0;LoRaSerial.entrada="";
 ultimaMuestraMAX=reloj;ultimaBiometria=reloj;bpmValido=1;spo2Valido=1;
}
ProtocoloLoRa::Lectura decodificar(const char* payload){
 std::string p(payload);auto r="+RCV="+std::to_string(NODO_ID)+","+std::to_string(p.size())+","+p+",-70,9";
 ProtocoloLoRa::Lectura v;const char* error;
 assert(ProtocoloLoRa::analizar(r.c_str(),v,error)==ProtocoloLoRa::Resultado::Datos);return v;
}
int main(){
 assert(PERIODO_LORA==3000 && transmisionHabilitada);
 reiniciar();ultimoEnvioPeriodico=1000;reloj=3999;unsigned inicial=LoRaSerial.escrituras;
 atenderLoRa();assert(LoRaSerial.escrituras==inicial);
 reloj=4000;atenderLoRa();assert(LoRaSerial.escrituras==inicial+1 && esperandoRadio);
 assert(LoRaSerial.ultimaTX.rfind("AT+SEND=100,",0)==0);
 LoRaSerial.entrada="+OK\r\n";reloj=4050;atenderLoRa();assert(cantidadLoRa==0 && !esperandoRadio);
 reloj=6999;atenderLoRa();assert(LoRaSerial.escrituras==inicial+1);
 reloj=7000;atenderLoRa();assert(LoRaSerial.escrituras==inicial+2);
 std::cout<<"OK: transmision automatica cada 3000 ms y respuesta AT no bloqueante\n";

 reiniciar();for(int i=0;i<8;i++)encolarEvento("GPS_PEND",false);
 assert(cantidadLoRa==8);encolarEvento("CAIDA",false);
 assert(cantidadLoRa==1 && colaLoRa[cabezaLoRa].prioritario);
 assert(std::string(colaLoRa[cabezaLoRa].datos).rfind("V2;CAIDA;",0)==0);
 std::cout<<"OK: alarma conservada ante cola llena de GPS\n";

 reiniciar();for(int i=0;i<8;i++)encolarEvento("GPS_PEND",false);
 esperandoRadio=true;colaLoRa[cabezaLoRa].intentos=1;
 std::string enVuelo=colaLoRa[cabezaLoRa].datos;
 encolarEvento("CAIDA",false);assert(cantidadLoRa==2);
 assert(enVuelo==colaLoRa[cabezaLoRa].datos);
 resultadoRadio(true);assert(cantidadLoRa==1 && colaLoRa[cabezaLoRa].prioritario);
 std::cout<<"OK: prioridad respeta el paquete ya en vuelo\n";

 reiniciar();encolarEvento("GPS_PEND",false);activarAlerta();cancelarAlerta();
 assert(cantidadLoRa==2);
 auto caida=decodificar(colaLoRa[cabezaLoRa].datos);
 auto cancelada=decodificar(colaLoRa[(cabezaLoRa+1)%CAPACIDAD_COLA].datos);
 assert(caida.caida && !cancelada.caida && caida.secuencia<cancelada.secuencia);
 std::cout<<"OK: tramas reales del nodo compatibles con gateway; alarma/cancelacion en orden\n";

 reiniciar();encolarEvento("DATA",false);esperandoRadio=true;colaLoRa[cabezaLoRa].intentos=1;
 pausarTransmision();assert(cantidadLoRa==1 && esperandoRadio && !transmisionHabilitada);
 alertaActiva=true;reanudarTransmision();assert(cantidadLoRa==2);
 resultadoRadio(true);assert(cantidadLoRa==1 && colaLoRa[cabezaLoRa].intentos==0);
 assert(std::string(colaLoRa[cabezaLoRa].datos).rfind("V2;CAIDA;",0)==0);
 std::cout<<"OK: d/e y +OK tardio no eliminan el paquete nuevo\n";

 reiniciar();reloj+=501;leerMAX30102();assert(!bpmValido && !spo2Valido && !biometriaReciente());
 encolarEvento("DATA",false);auto sinMuestra=decodificar(colaLoRa[cabezaLoRa].datos);
 assert(sinMuestra.bpm==-1 && sinMuestra.spo2==-1);
 reiniciar();reloj+=6001;ultimaMuestraMAX=reloj;assert(!biometriaReciente());
 encolarEvento("DATA",false);assert(decodificar(colaLoRa[cabezaLoRa].datos).bpm==-1);
 std::cout<<"OK: biometria sin muestras o calculo vencido se transmite como NA\n";

 reiniciar();detectarCaida();assert(estado==NORMAL);
 aceleracionG=.3;detectarCaida();assert(estado==POSIBLE_CAIDA);
 reloj+=100;aceleracionG=3;detectarCaida();assert(estado==VERIFICANDO);
 reloj+=10;aceleracionG=1;detectarCaida();reloj+=600;detectarCaida();assert(estado==ALERTA);
 cancelarAlerta();reloj+=3000;detectarCaida();assert(estado==NORMAL && !alertaActiva);
 reiniciar();aceleracionG=.3;detectarCaida();reloj+=801;aceleracionG=1;detectarCaida();assert(estado==NORMAL);
 std::cout<<"OK: deteccion, cancelacion, rearme y rechazo de caida libre sin impacto\n";

 reiniciar();for(int i=0;i<20;i++)encolarEvento(i%2?"CAIDA":"CANCELADA",false);
 assert(cantidadLoRa==CAPACIDAD_COLA);
 for(unsigned i=0;i<cantidadLoRa;i++) assert(colaLoRa[(cabezaLoRa+i)%CAPACIDAD_COLA].prioritario);
 std::cout<<"OK: rafaga de eventos criticos respeta capacidad de cola\n";
}
'@
$codigo = @($soporte, $variables, $radio, 'bool loraDisponible=true; void responderConfiguracion(String){} void reiniciarConfiguracion(){loraDisponible=false;}', ($funciones -join "`n"), ($funcionesMenu -join "`n"), $pruebas) -join "`n"
[IO.File]::WriteAllText((Join-Path $salida 'nodo_pruebas.cpp'),$codigo)
$globalesCloud = $cloud.Substring($cloud.IndexOf('int bpmD1'), $cloud.IndexOf('bool cloudIniciado')-$cloud.IndexOf('int bpmD1'))
$globalesGateway = $gateway.Substring($gateway.IndexOf('PanelNodos::Estado nodos['), $gateway.IndexOf('void procesarPaquete(')-$gateway.IndexOf('PanelNodos::Estado nodos['))
$funcionesGateway = @((ExtraerFuncion $cloud 'void prepararVariablesCloud('), (ExtraerFuncion $gateway 'void procesarPaquete(')) -join "`n"
$pruebasGateway = @'
void recibir(const std::string& p,const char* origen="2"){
 std::string r="+RCV="+std::string(origen)+","+std::to_string(p.size())+","+p+",-70,9.5";
 procesarPaquete(r.c_str());
}
int main(){
 prepararVariablesCloud(nodos,reloj);
 assert(!conectadoD1 && !conectadoD2 && bpmD1==-1 && bpmD2==-1);
 recibir("V2;DATA;4294967295;75;98;0;1;4.600000;-74.000000","1");
 assert(paquetesRecibidos==1 && conectadoD1 && !conectadoD2 && bpmD1==75 && spo2D1==98);
 assert(bpmD2==-1 && gpsValidoD1 && !gpsValidoD2);
 assert(fabs(ubicacionD1.getValue().lat-4.6f)<.0001 && ubicacionD1.getValue().lon==-74);
 recibir("V2;CAIDA;1;82;97;1;1;5.800000;-75.000000","2");
 assert(conectadoD2 && bpmD2==82 && spo2D2==97 && caidaD2 && !caidaD1);
 assert(bpmD1==75 && ubicacionD1.getValue().lon==-74 && ubicacionD2.getValue().lon==-75);
 assert(strstr(avisos.c_str(),"D2: ALERTA DE CAIDA"));
 std::cout<<"OK: D1 y D2 mantienen biometria, mapa y alarma independientes\n";
 reloj+=2000;
 recibir("INVALIDO");
 recibir("DATA;2;75;999;1;0;0;0;0;0;NA;NA;8");
 recibir("DATA;2;75;98;1;0;0;0;0;0;NA;NA;8","99");
 assert(paquetesRecibidos==2 && paquetesInvalidos==3 && nodos[1].ultimoPaquete==10000);
 assert(bpmD1==75 && spo2D1==98 && caidaD2);
 recibir("HOLA DESDE EL NODO 2");
 assert(pruebasRecibidas==1 && paquetesRecibidos==2 && nodos[1].ultimoPaquete==10000);
 reloj=22001;
 recibir("V2;DATA;2;76;99;0;0;NA;NA","1");
 assert(conectadoD1 && !conectadoD2 && bpmD1==76 && bpmD2==-1 && caidaD2);
 assert(!gpsValidoD1 && !gpsValidoD2 && ubicacionD1.getValue().lon==-74 && ubicacionD2.getValue().lon==-75);
 assert(strstr(avisos.c_str(),"SIN DATOS LoRa"));
 std::cout<<"OK: vigencia independiente y mapas conservan ultimo fix real\n";
 recibir("V2;CANCELADA;3;NA;NA;0;0;NA;NA","2");
 assert(conectadoD2 && !caidaD2 && bpmD2==-1 && bpmD1==76);
 std::cout<<"OK: perdida de enlace conserva alarma por nodo y cancelacion valida la apaga\n";
}
'@
[IO.File]::WriteAllText((Join-Path $salida 'gateway_pruebas.cpp'),(@($soporte,$globalesCloud,$globalesGateway,$funcionesGateway,$pruebasGateway)-join "`n"))
foreach ($caso in @(@('protocolo_test',(Join-Path $PSScriptRoot 'protocolo_test.cpp')), @('nodo_pruebas',(Join-Path $salida 'nodo_pruebas.cpp')), @('gateway_pruebas',(Join-Path $salida 'gateway_pruebas.cpp')))) {
    $ejecutable = Join-Path $salida ($caso[0]+'.exe')
    & g++ -std=c++17 -Wall -Wextra -Werror $caso[1] -o $ejecutable
    if ($LASTEXITCODE -ne 0) { throw "Fallo de compilacion: $($caso[0])" }
    & $ejecutable
    if ($LASTEXITCODE -ne 0) { throw "Fallo de prueba: $($caso[0])" }
}
& g++ -std=c++17 -Wall -Wextra -Werror -DNODO_ID=2 (Join-Path $salida 'nodo_pruebas.cpp') -o (Join-Path $salida 'nodo_d2_pruebas.exe')
if ($LASTEXITCODE -ne 0) { throw 'Fallo de compilacion de pruebas D2' }
& (Join-Path $salida 'nodo_d2_pruebas.exe')
if ($LASTEXITCODE -ne 0) { throw 'Fallo de pruebas D2' }
