#pragma once
#include <stddef.h>
#include "ConfigNodo.h"

enum EstadoCaida { NORMAL, POSIBLE_CAIDA, VERIFICANDO, ALERTA, REARMANDO };
struct PaqueteLoRa {
  char datos[200] = {};
  uint8_t intentos = 0;
  bool prioritario = false, accesoProgramado = false;
  uint32_t accesoDesde = 0;
};

// Cada bloque lo actualiza su modulo propietario. El monitor solo lo consulta.
struct DatosBiometria {
  bool maxDisponible=false;
  uint32_t irBuffer[NUM_MUESTRAS]={}, redBuffer[NUM_MUESTRAS]={};
  int32_t spo2=0, bpm=0;
  int8_t spo2Valido=0, bpmValido=0;
  int indice=0;
  uint32_t red=0, ir=0, ultimoReporteMAX=0, ultimaMuestraMAX=0, ultimaBiometria=0;
};
struct DatosMovimiento {
  bool mpuDisponible=false;
  float ax=0,ay=0,az=0,gx=0,gy=0,gz=0,roll=0,pitch=0,temperatura=0;
  float aceleracionG=1.0f,velocidadAngular=0;
  float offsetGX=0,offsetGY=0,offsetGZ=0,escalaAccel=1.0f;
  uint32_t ultimaLecturaMPU=0,ultimoReporteMPU=0;
};
struct DatosCaidas {
  EstadoCaida estado=NORMAL;
  uint32_t tiempoEstado=0,inicioReposo=0;
  bool huboCaidaLibre=false;
  float refX=0,refY=0,refZ=1,cambioOrientacion=0;
  bool alertaActiva=false,estadoBuzzer=false,auxilioManual=false;
  uint32_t ultimoBuzzer=0;
};
struct DatosGPS {
  bool ubicacionSolicitada=false;
  uint32_t inicioSolicitudGPS=0,ultimoReporteGPS=0;
};
struct DatosMonitorNodo {
  bool diagnosticoDetallado=false,panelAutomatico=true;
  uint8_t vistaPanel=1;
  uint32_t ultimoPanel=0;
};
struct DatosRadioNodo {
  bool transmisionHabilitada=true;
  uint32_t ultimoEnvioPeriodico=0,secuencia=0;
  uint32_t intervaloPeriodico=PERIODO_LORA;
  PaqueteLoRa colaLoRa[CAPACIDAD_COLA];
  uint8_t cabezaLoRa=0,cantidadLoRa=0;
  bool esperandoRadio=false;
  uint32_t inicioEnvioLoRa=0,proximoEnvioLoRa=0;
  char lineaRadio[330]={};
  size_t indiceRadio=0;
  bool desbordeRadio=false;
  uint32_t intentosTX=0,enviosOK=0,enviosFallidos=0,paquetesDescartados=0,ultimoEnvioOK=0;
  char ultimaTramaTX[200]={};
  char ultimoResultadoTX[48]="AUN SIN ENVIOS";
  bool loraDisponible=false;
  uint8_t pasoRadio=0,faseRadio=0;
  bool esperaConfig=false;
  uint32_t inicioConfig=0,proximaConfig=0;
};
struct DatosNodo {
  DatosBiometria biometria;
  DatosMovimiento movimiento;
  DatosCaidas caidas;
  DatosGPS gps;
  DatosMonitorNodo monitor;
  DatosRadioNodo radio;
};
extern DatosNodo datosNodo;
