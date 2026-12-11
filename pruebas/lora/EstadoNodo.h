#pragma once
#include <stdint.h>
#include <stdio.h>
#include <string.h>

#ifndef NODO_ID
#define NODO_ID 1
#endif
#define DESTINO_LORA 100
#define TEXTO_LORA_INTERNO(x) #x
#define TEXTO_LORA(x) TEXTO_LORA_INTERNO(x)
#define LORA_RX 6
#define LORA_TX 7
#define SERIAL_8N1 1
#define LORA_BAUD 115200
#define PERIODO_LORA 3000
#define VARIACION_PERIODO_LORA 600
#define ESPERA_ACCESO_LORA 300
#define CAPACIDAD_COLA 8

struct PaqueteLoRa {
  char datos[200] = {};
  uint8_t intentos = 0;
  bool prioritario = false, accesoProgramado = false;
  uint32_t accesoDesde = 0;
};
struct DatosRadioNodo {
  bool transmisionHabilitada = true;
  uint32_t ultimoEnvioPeriodico = 0, secuencia = 0;
  uint32_t intervaloPeriodico = PERIODO_LORA;
  PaqueteLoRa colaLoRa[CAPACIDAD_COLA];
  uint8_t cabezaLoRa = 0, cantidadLoRa = 0;
  bool esperandoRadio = false;
  uint32_t inicioEnvioLoRa = 0, proximoEnvioLoRa = 0;
  char lineaRadio[330] = {}; size_t indiceRadio = 0; bool desbordeRadio = false;
  uint32_t intentosTX = 0, enviosOK = 0, enviosFallidos = 0, paquetesDescartados = 0, ultimoEnvioOK = 0;
  char ultimaTramaTX[200] = {}; char ultimoResultadoTX[48] = "AUN SIN ENVIOS";
  bool loraDisponible = false; uint8_t pasoRadio = 0, faseRadio = 0;
  bool esperaConfig = false; uint32_t inicioConfig = 0, proximaConfig = 0;
};
struct DatosNodo {
  struct { bool diagnosticoDetallado = false; } monitor;
  struct { bool alertaActiva = false, auxilioManual = false; } caidas;
  struct { bool bpmValido = false; int32_t bpm = 0; bool spo2Valido = false; int32_t spo2 = 0; } biometria;
  DatosRadioNodo radio;
};
extern DatosNodo datosNodo;
