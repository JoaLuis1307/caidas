#pragma once

// MISMO FIRMWARE PARA AMBOS NODOS. Cambie solamente este ID: 1 = D1, 2 = D2.
#ifndef NODO_ID
#define NODO_ID 1
#endif

#if NODO_ID != 1 && NODO_ID != 2
#error "NODO_ID debe ser 1 (D1) o 2 (D2)"
#endif

#define DESTINO_LORA 100
#define TEXTO_LORA_INTERNO(x) #x
#define TEXTO_LORA(x) TEXTO_LORA_INTERNO(x)

// Pines, periodos y umbrales. Mantener las mismas unidades al modificarlos.
#include <stdint.h>
#define SDA_PIN       4
#define SCL_PIN       5
#define INT_MAX30102  3
#define INT_MPU6050   2
#define BUZZER_PIN    1
#define BOTON_CANCEL  0
#define BOTON_GPS     8
#define GPS_RX_PIN    20   // ESP32 RX <- GPS TX
#define GPS_TX_PIN    21   // ESP32 TX -> GPS RX
#define GPS_PPS_PIN   10   // Entrada PPS (opcional para posicion)
#define GPS_BAUD      9600
#define LORA_RX 6
#define LORA_TX 7
const uint32_t EDAD_MAX_GPS = 5000;
const uint32_t ESPERA_MAX_GPS = 120000;
const uint32_t INTERVALO_REPORTE_GPS = 5000;
const int NUM_MUESTRAS = 100;
const uint32_t UMBRAL_DEDO = 10000;   // Valor del nivel NORMAL (ver CalibracionMAX.h)
const uint32_t EDAD_MAX_MUESTRA = 500;
const uint32_t EDAD_MAX_BIOMETRIA = 6000;
const uint32_t INTERVALO_PANEL = 3000;
const float GRAVEDAD = 9.80665;
const uint32_t INTERVALO_MPU = 10;
const float UMBRAL_CAIDA_LIBRE = 0.60;
const float UMBRAL_IMPACTO = 2.60;
const float UMBRAL_IMPACTO_FUERTE = 3.20;
const float UMBRAL_INCLINACION = 35.0;
const float UMBRAL_GIRO_REPOSO = 25.0;
const float REPOSO_MIN = 0.85;
const float REPOSO_MAX = 1.15;
const uint32_t VENTANA_IMPACTO = 800;
const uint32_t VENTANA_CONFIRMACION = 3000;
const uint32_t TIEMPO_INMOVILIDAD = 600;
const uint32_t TIEMPO_REARME = 3000;
const uint32_t INTERVALO_BUZZER = 250;
const unsigned long LORA_BAUD = 115200;
const uint32_t PERIODO_LORA = 3000;
const uint32_t VARIACION_PERIODO_LORA = 600;
const uint32_t ESPERA_ACCESO_LORA = 300;
const uint8_t CAPACIDAD_COLA = 8;
