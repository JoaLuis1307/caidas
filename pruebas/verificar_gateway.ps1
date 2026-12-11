# Pruebas de logica del gateway modular en PC (sin Arduino IoT Cloud real).
$ErrorActionPreference = 'Stop'
$base = Split-Path -Parent $PSScriptRoot
$salida = Join-Path $base '.verificacion'
New-Item -ItemType Directory -Path $salida -Force | Out-Null
$gateway = Join-Path $base 'firmware\Gateway_ESP8266_Diagnostico'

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

$nube = Get-Content -Raw -LiteralPath (Join-Path $gateway 'ConexionCloud.cpp')
$recepcion = Get-Content -Raw -LiteralPath (Join-Path $gateway 'RecepcionGateway.cpp')
$inicioGlobales = $nube.IndexOf('int bpmD1')
$finGlobales = $nube.IndexOf('bool cloudIniciado')
if ($inicioGlobales -lt 0 -or $finGlobales -lt $inicioGlobales) { throw 'No se encontraron las variables Cloud del gateway' }
$globales = $nube.Substring($inicioGlobales, $finGlobales - $inicioGlobales)

$soporte = @'
#include <string>
#include <sstream>
#include <iostream>
#include <cmath>
#include <cstring>
#include <cstdio>
#include <cstdint>
#include <cassert>
#include "EstadoGateway.h"
class String {
  std::string v;
  public:
  String(const char* s="") : v(s) {}
  const char* c_str() const { return v.c_str(); }
  String& operator=(const char* s) { v=s; return *this; }
  friend std::ostream& operator<<(std::ostream& o, const String& s) { return o<<s.v; }
};
struct Location { float lat, lon; Location(float a=0,float b=0):lat(a),lon(b){} };
struct CloudLocation {
  Location valor;
  CloudLocation& operator=(Location posicion) { valor=posicion; return *this; }
  Location getValue() { return valor; }
};
struct MonitorSerial {
  template<class T> void print(const T&) {}
  template<class T> void println(const T&) {}
  void println() {}
  template<class... T> void printf(const char*, T...) {}
} Serial;
uint32_t reloj = 10000;
uint32_t millis() { return reloj; }
void atenderCloud() {}
DatosGateway datosGateway;
'@

$pruebas = @'
void recibir(const std::string& p, const char* origen="2") {
  std::string r = "+RCV=" + std::string(origen) + "," + std::to_string(p.size()) + "," + p + ",-70,9.5";
  procesarPaquete(r.c_str());
}
int main() {
  prepararVariablesCloud(datosGateway.nodos, reloj);
  assert(!conectadoD1 && !conectadoD2 && bpmD1==-1 && bpmD2==-1);
  assert(bpm_t1==0 && oxino_t1==0 && bpm_t2==0 && oxigeno_t2==0);
  recibir("V2;DATA;4294967295;75;98;0;1;4.600000;-74.000000","1");
  assert(datosGateway.paquetesRecibidos==1 && conectadoD1 && !conectadoD2);
  assert(bpmD1==75 && spo2D1==98 && bpmD2==-1 && spo2D2==-1 && gpsValidoD1 && !gpsValidoD2);
  assert(fabs(ubicacionD1.getValue().lat-4.6f)<.0001 && ubicacionD1.getValue().lon==-74);
  assert(bpm_t1==75 && oxino_t1==98 && ubicacion_t1.getValue().lon==-74);
  recibir("V2;CAIDA;1;82;97;1;1;5.800000;-75.000000","2");
  assert(conectadoD2 && bpmD2==82 && spo2D2==97 && caidaD2 && !caidaD1);
  assert(bpmD1==75 && ubicacionD1.getValue().lon==-74 && ubicacionD2.getValue().lon==-75);
  assert(bpm_t2==82 && oxigeno_t2==97 && ubicacion_t2.getValue().lon==-75);
  assert(strcmp(texto_aviso.c_str(), avisos.c_str())==0);
  assert(strstr(avisos.c_str(),"D2 [CAIDA]") && strstr(avisos.c_str(),"ALERTA DE CAIDA"));
  std::cout<<"OK: 13 variables Cloud y D1/D2 independientes\n";

  reloj += 2000;
  recibir("INVALIDO");
  recibir("DATA;2;75;999;1;0;0;0;0;0;NA;NA;8");
  recibir("DATA;2;75;98;1;0;0;0;0;0;NA;NA;8","99");
  assert(datosGateway.paquetesRecibidos==2 && datosGateway.paquetesInvalidos==3);
  assert(bpmD1==75 && spo2D1==98 && caidaD2);
  recibir("HOLA DESDE EL NODO 2");
  assert(datosGateway.pruebasRecibidas==1 && datosGateway.paquetesRecibidos==2);
  std::cout<<"OK: tramas invalidas y HOLA no alteran medidas ni vigencia\n";

  reloj = 22001;
  prepararVariablesCloud(datosGateway.nodos, reloj);
  assert(!conectadoD1 && !conectadoD2 && bpmD1==-1 && bpmD2==-1 && caidaD2);
  assert(!gpsValidoD1 && !gpsValidoD2);
  assert(ubicacionD1.getValue().lon==-74 && ubicacionD2.getValue().lon==-75);
  assert(bpm_t1==0 && bpm_t2==0 && ubicacion_t1.getValue().lon==-74 && ubicacion_t2.getValue().lon==-75);
  assert(strstr(avisos.c_str(),"SIN DATOS LoRa"));
  recibir("V2;DATA;2;76;99;0;0;NA;NA","1");
  assert(conectadoD1 && !conectadoD2 && bpmD1==76 && spo2D1==99 && bpmD2==-1 && caidaD2);
  std::cout<<"OK: vigencia de 12 s, alarma conservada y mapas con ultimo fix\n";

  recibir("V2;CANCELADA;3;NA;NA;0;0;NA;NA","2");
  assert(conectadoD2 && !caidaD2 && bpmD2==-1 && bpmD1==76);
  std::cout<<"OK: cancelacion por nodo apaga solo su alarma\n";
}
'@

$codigo = @($soporte, $globales,
  (ExtraerFuncion $nube 'void prepararVariablesCloud('),
  (ExtraerFuncion $recepcion 'void procesarPaquete('),
  $pruebas) -join "`n"
$destino = Join-Path $salida 'gateway_logica_actual.cpp'
[IO.File]::WriteAllText($destino, $codigo)
$ejecutable = Join-Path $salida 'gateway_logica_actual.exe'
& g++ -std=c++17 -Wall -Wextra -Werror "-I$gateway" $destino -o $ejecutable
if ($LASTEXITCODE -ne 0) { throw 'Fallo de compilacion de las pruebas de logica del gateway' }
& $ejecutable
if ($LASTEXITCODE -ne 0) { throw 'Fallo de pruebas de logica del gateway' }
