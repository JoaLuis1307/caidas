#pragma once
#include <Arduino.h>

// Limites de plausibilidad de la biometria. Una lectura fuera de este rango
// se descarta (se reporta NA) aunque el algoritmo del sensor la de por valida.
// 40-180 BPM y 85-100 % cubren a un adulto en reposo y en esfuerzo.
const int32_t BPM_MIN_VALIDO = 40;
const int32_t BPM_MAX_VALIDO = 180;
const int32_t SPO2_MIN_VALIDO = 85;
const int32_t SPO2_MAX_VALIDO = 100;

// Niveles de calibracion del MAX30102 aplicables desde el monitor serial:
// 9 = SUAVE, 0 = NORMAL, f = FUERTE. Se guardan en Preferences.
enum class PerfilMAX30102 : uint8_t { SUAVE = 0, NORMAL = 1, FUERTE = 2 };

struct ConfigMAX30102 {
  const char* nombre;
  uint8_t brilloLED;          // 0-255, corriente de los LED
  uint8_t muestrasPromedio;   // 1, 2, 4, 8, 16 o 32 muestras
  uint16_t frecuenciaHz;      // 50, 100, 200, 400, 800...
  uint16_t anchoPulsoUS;      // 69, 118, 215 o 411 us
  uint16_t rangoADCNanoA;     // 2048, 4096, 8192 o 16384 nA
  uint32_t umbralDedoIR;      // IR minimo para considerar dedo presente
};

bool perfilMAXValido(uint8_t perfil);
const ConfigMAX30102& configuracionMAX(uint8_t perfil);
const char* nombrePerfilMAX(uint8_t perfil);
uint8_t perfilMAXActivo();
void fijarPerfilMAXActivo(uint8_t perfil);
uint8_t perfilMAXGuardado();
bool guardarPerfilMAX(uint8_t perfil);
bool bpmDentroDeRango(int32_t bpm);
bool spo2DentroDeRango(int32_t spo2);
void mostrarCalibracionMAX();
