#pragma once
#include <stddef.h>
#include <stdint.h>
#include "EstadoNodos.h"
struct DatosRadioGateway {
  bool loraDisponible=false;
  uint8_t pasoRadio=0,faseRadio=0;
  bool esperaConfig=false;
  uint32_t inicioConfig=0,proximaConfig=0;
  char linea[330]={}; size_t indice=0; bool desborde=false;
  uint32_t erroresUART=0;
};
struct DatosMonitorGateway {
  uint32_t ultimoPanel=0;
  bool panelAutomatico=true,diagnosticoDetallado=false;
  uint8_t vistaPanel=1,nodoVista=0;
};
struct DatosGateway {
  PanelNodos::Estado nodos[ProtocoloLoRa::NUM_NODOS];
  uint32_t paquetesRecibidos=0,paquetesInvalidos=0,pruebasRecibidas=0;
  DatosRadioGateway radio;
  DatosMonitorGateway monitor;
};
extern DatosGateway datosGateway;
