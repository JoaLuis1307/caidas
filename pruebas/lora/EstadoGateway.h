#pragma once
#include <stdint.h>
#include <stdio.h>
#include <string.h>
struct DatosRadioGateway {
  bool loraDisponible=false; uint8_t pasoRadio=0,faseRadio=0;
  bool esperaConfig=false; uint32_t inicioConfig=0,proximaConfig=0;
  char linea[330]={}; size_t indice=0; bool desborde=false;
  uint32_t erroresUART=0;
};
struct DatosMonitorGateway { bool diagnosticoDetallado=false; };
struct DatosGateway {
  DatosRadioGateway radio; DatosMonitorGateway monitor;
  uint32_t paquetesRecibidos=0,paquetesInvalidos=0,pruebasRecibidas=0;
};
extern DatosGateway datosGateway;
namespace ProtocoloLoRa { constexpr unsigned DIRECCION_GATEWAY=100; }
