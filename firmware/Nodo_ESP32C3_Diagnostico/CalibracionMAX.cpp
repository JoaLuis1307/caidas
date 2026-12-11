#include "CalibracionMAX.h"
#include "EstadoNodo.h"
#include <Preferences.h>
#include <stdio.h>

namespace {
Preferences preferenciasMAX;
const char* NAMESPACIO_MAX = "biometria";
const char* CLAVE_PERFIL_MAX = "perfil";
const uint8_t PERFIL_MAX_DEFECTO = (uint8_t)PerfilMAX30102::NORMAL;
uint8_t perfilActivoMAX = PERFIL_MAX_DEFECTO;

// La frecuencia se mantiene en 100 Hz en todos los niveles porque el
// algoritmo de SpO2 trabaja sobre ventanas de 100 muestras.
// SUAVE: dedo fino o poca perfusion (mas brillo, promedia mas muestras).
// NORMAL: valores de fabrica (equivalente al setup original).
// FUERTE: dedo grueso o mucha luz ambiente (mas brillo y rango ADC).
const ConfigMAX30102 PERFILES_MAX[] = {
  {"SUAVE", 120, 8, 100, 411, 8192, 8000},
  {"NORMAL", 60, 4, 100, 411, 4096, 10000},
  {"FUERTE", 200, 2, 100, 411, 16384, 15000}
};
const uint8_t TOTAL_PERFILES_MAX = sizeof(PERFILES_MAX) / sizeof(PERFILES_MAX[0]);
} // namespace

bool perfilMAXValido(uint8_t perfil) {
  return perfil < TOTAL_PERFILES_MAX;
}

const ConfigMAX30102& configuracionMAX(uint8_t perfil) {
  return PERFILES_MAX[perfilMAXValido(perfil) ? perfil : PERFIL_MAX_DEFECTO];
}

const char* nombrePerfilMAX(uint8_t perfil) {
  return perfilMAXValido(perfil) ? PERFILES_MAX[perfil].nombre : "DESCONOCIDO";
}

uint8_t perfilMAXActivo() {
  return perfilActivoMAX;
}

void fijarPerfilMAXActivo(uint8_t perfil) {
  if (perfilMAXValido(perfil)) perfilActivoMAX = perfil;
}

uint8_t perfilMAXGuardado() {
  if (!preferenciasMAX.begin(NAMESPACIO_MAX, false)) return PERFIL_MAX_DEFECTO;
  uint8_t guardado = preferenciasMAX.getUChar(CLAVE_PERFIL_MAX, PERFIL_MAX_DEFECTO);
  preferenciasMAX.end();
  return perfilMAXValido(guardado) ? guardado : PERFIL_MAX_DEFECTO;
}

bool guardarPerfilMAX(uint8_t perfil) {
  if (!perfilMAXValido(perfil)) return false;
  if (!preferenciasMAX.begin(NAMESPACIO_MAX, false)) return false;
  size_t escritos = preferenciasMAX.putUChar(CLAVE_PERFIL_MAX, perfil);
  preferenciasMAX.end();
  return escritos == sizeof(uint8_t);
}

bool bpmDentroDeRango(int32_t bpm) {
  return bpm >= BPM_MIN_VALIDO && bpm <= BPM_MAX_VALIDO;
}

bool spo2DentroDeRango(int32_t spo2) {
  return spo2 >= SPO2_MIN_VALIDO && spo2 <= SPO2_MAX_VALIDO;
}

void mostrarCalibracionMAX() {
  const ConfigMAX30102& c = configuracionMAX(perfilActivoMAX);

  if (!datosNodo.biometria.maxDisponible) {
    Serial.println(F("MAX30102: NO DETECTADO (nivel sin efecto)"));
    return;
  }

  Serial.printf("MAX30102: nivel %s (%u/2) | brillo=%u promedio=%u | %u Hz | pulso=%u us | rango=%u nA\n",
    c.nombre, (unsigned)perfilActivoMAX, (unsigned)c.brilloLED, (unsigned)c.muestrasPromedio,
    (unsigned)c.frecuenciaHz, (unsigned)c.anchoPulsoUS, (unsigned)c.rangoADCNanoA);
  Serial.printf("Dedo presente: IR >= %lu | limites validos: BPM %ld-%ld | SpO2 %ld-%ld %%\n",
    (unsigned long)c.umbralDedoIR, (long)BPM_MIN_VALIDO, (long)BPM_MAX_VALIDO,
    (long)SPO2_MIN_VALIDO, (long)SPO2_MAX_VALIDO);
  Serial.printf("Lectura: %s | BPM=%ld (%s) | SpO2=%ld %% (%s)\n",
    datosNodo.biometria.ir < c.umbralDedoIR ? "SIN DEDO" : "MUESTREANDO",
    (long)datosNodo.biometria.bpm, bpmDentroDeRango(datosNodo.biometria.bpm) ? "en rango" : "fuera de rango",
    (long)datosNodo.biometria.spo2, spo2DentroDeRango(datosNodo.biometria.spo2) ? "en rango" : "fuera de rango");
}
