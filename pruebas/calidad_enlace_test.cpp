#include "../firmware/Gateway_ESP8266_Diagnostico/EstadoNodos.h"
#include <cassert>
#include <iostream>
#include <limits>
using namespace CalidadEnlace;

int main() {
  Historial inicial;
  assert(inicial.nivel(1000) == Nivel::SIN_DATOS);
  inicial.registrar(1000, -80, 9);
  assert(inicial.nivel(1000) == Nivel::EVALUANDO);
  assert(inicial.nivel(7001) == Nivel::INTERMITENTE);
  assert(inicial.nivel(13001) == Nivel::DESCONECTADO);

  struct Caso { int rssi; Nivel nivel; };
  for (const Caso& caso : {Caso{-60,Nivel::BUENO}, {-105,Nivel::BUENO},
      {-106,Nivel::ATENCION}, {-115,Nivel::ATENCION}, {-116,Nivel::DEBIL},
      {-122,Nivel::DEBIL}, {-123,Nivel::CRITICO}, {-129,Nivel::CRITICO}, {-135,Nivel::CRITICO}}) {
    Historial h;
    for (uint32_t t=1000;t<=13000;t+=3000) h.registrar(t,caso.rssi,9);
    assert(h.nivel(13000) == caso.nivel);
    // Ni una lectura fuerte permite conservar "buena" al perder la conexion.
    assert(h.nivel(25001) == Nivel::DESCONECTADO);
  }
  Historial pausas;
  for (uint32_t t=1000;t<=13000;t+=3000) pausas.registrar(t,-90,10);
  pausas.registrar(22000,-90,10);
  assert(pausas.nivel(22000) == Nivel::INTERMITENTE && pausas.pausasRecientes(22000) == 1);
  assert(pausas.mayorPausa(22000) == 9000);
  for (uint32_t t=25000;t<=55000;t+=3000) pausas.registrar(t,-90,10);
  assert(pausas.nivel(55000) == Nivel::BUENO && pausas.pausasRecientes(55000) == 0);

  Historial circular;
  Historial variable;
  for(uint32_t t=1000;t<=13000;t+=3000) variable.registrar(t,-120,9);
  variable.registrar(16000,-90,9);
  assert(variable.nivel(16000)==Nivel::ATENCION);
  for(uint32_t t=19000;t<=28000;t+=3000) variable.registrar(t,-90,9);
  assert(variable.nivel(28000)==Nivel::BUENO);
  for (uint32_t i=0;i<90;i++) circular.registrar(i*3000,-70-(int)i,(float)i/10);
  assert(circular.cantidad == CAPACIDAD);
  assert(circular.muestra(0).instante == 90000 && circular.muestra(59).instante == 267000);
  assert(circular.muestra(0).rssi == -100 && circular.muestra(59).rssi == -159);

  Historial vuelta;
  uint32_t base = std::numeric_limits<uint32_t>::max()-7000;
  for (uint32_t i=0;i<5;i++) vuelta.registrar(base+i*3000,-90,9);
  assert(vuelta.nivel(base+12000) == Nivel::BUENO && vuelta.pausasRecientes(base+12000) == 0);
  assert(vuelta.nivel(base+24001) == Nivel::DESCONECTADO);

  PanelNodos::Estado personas[2];
  ProtocoloLoRa::Lectura dato;
  for(uint32_t t=1000;t<=13000;t+=3000){
    dato.rssi=-90; personas[0].actualizar(dato,t);
    dato.rssi=-120; personas[1].actualizar(dato,t);
  }
  assert(personas[0].enlace.nivel(13000)==Nivel::BUENO);
  assert(personas[1].enlace.nivel(13000)==Nivel::DEBIL);
  std::cout << "OK: rangos, evaluacion inicial, pausas, desconexion, historial circular, millis y personas independientes\n";
}
