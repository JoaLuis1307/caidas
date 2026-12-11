#include "CalibracionNodo.h"
#include "ConfigNodo.h"
#include <Preferences.h>
#include <stdio.h>
#include <string.h>

namespace {
Preferences preferencias;
const char* NAMESPACE_CALIBRACION = "caidas";
const char* CLAVE_PERFIL = "sensibilidad";
const uint8_t PERFIL_DEFECTO = (uint8_t)PerfilSensibilidad::MEDIO;
uint8_t perfilActivo = PERFIL_DEFECTO;

// Los perfiles se derivan de los valores originales del algoritmo.
// BAJO = menos sensible; ALTO = mas sensible.
const UmbralesCaida PERFILES[] = {
  {0.45f, 3.00f, 3.80f, 50.0f, 15.0f, 0.90f, 1.10f, 600, 2500, 800},
  {UMBRAL_CAIDA_LIBRE, UMBRAL_IMPACTO, UMBRAL_IMPACTO_FUERTE,
   UMBRAL_INCLINACION, UMBRAL_GIRO_REPOSO, REPOSO_MIN, REPOSO_MAX,
   VENTANA_IMPACTO, VENTANA_CONFIRMACION, TIEMPO_INMOVILIDAD},
  {0.75f, 2.20f, 2.80f, 25.0f, 35.0f, 0.75f, 1.25f, 1000, 3500, 450}
};
const uint8_t TOTAL_PERFILES = sizeof(PERFILES) / sizeof(PERFILES[0]);
} // namespace

UmbralesCaida umbralesCaida = PERFILES[PERFIL_DEFECTO];

bool perfilSensibilidadValido(uint8_t perfil) {
  return perfil < TOTAL_PERFILES;
}

const char* nombrePerfilSensibilidad(uint8_t perfil) {
  switch (perfil) {
    case 0: return "BAJO";
    case 1: return "MEDIO";
    case 2: return "ALTO";
    default: return "DESCONOCIDO";
  }
}

uint8_t perfilSensibilidadActual() {
  return perfilActivo;
}

bool aplicarPerfilSensibilidad(uint8_t perfil, bool guardar) {
  if (!perfilSensibilidadValido(perfil)) return false;

  if (guardar) {
    if (!preferencias.begin(NAMESPACE_CALIBRACION, false)) return false;
    size_t escritos = preferencias.putUChar(CLAVE_PERFIL, perfil);
    preferencias.end();
    if (escritos != sizeof(uint8_t)) return false;
  }

  umbralesCaida = PERFILES[perfil];
  perfilActivo = perfil;

  Serial.printf("SENSIBILIDAD CAIDAS: %s | caida libre <%.2f g | impacto >=%.2f g | inclinacion >=%.0f grados\n",
    nombrePerfilSensibilidad(perfil), umbralesCaida.caidaLibre,
    umbralesCaida.impacto, umbralesCaida.inclinacion);
  return true;
}

bool iniciarCalibracionNodo() {
  // Abrir en escritura tambien crea el espacio en el primer arranque.
  if (!preferencias.begin(NAMESPACE_CALIBRACION, false)) {
    aplicarPerfilSensibilidad(PERFIL_DEFECTO, false);
    return false;
  }
  uint8_t guardado = preferencias.getUChar(CLAVE_PERFIL, PERFIL_DEFECTO);
  preferencias.end();

  if (!perfilSensibilidadValido(guardado)) guardado = PERFIL_DEFECTO;
  return aplicarPerfilSensibilidad(guardado, false);
}

void mostrarCalibracionNodo() {
  Serial.printf("Sensibilidad de caidas: %s (perfil %u/2)\n",
    nombrePerfilSensibilidad(perfilActivo), (unsigned)perfilActivo);
  Serial.printf("Caida libre <%.2f g | impacto >=%.2f g | fuerte >=%.2f g | inclinacion >=%.0f grados\n",
    umbralesCaida.caidaLibre, umbralesCaida.impacto,
    umbralesCaida.impactoFuerte, umbralesCaida.inclinacion);
  Serial.printf("Reposo %.2f-%.2f g | giro <%.0f grados/s | impacto %lu ms | confirmacion %lu ms | inmovilidad %lu ms\n",
    umbralesCaida.reposoMin, umbralesCaida.reposoMax, umbralesCaida.giroReposo,
    (unsigned long)umbralesCaida.ventanaImpacto,
    (unsigned long)umbralesCaida.ventanaConfirmacion,
    (unsigned long)umbralesCaida.tiempoInmovilidad);
}
