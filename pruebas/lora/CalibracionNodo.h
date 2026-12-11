#pragma once
#include <stdint.h>

// Version minima de la API de calibracion para las pruebas de LoRa.
enum class PerfilSensibilidad : uint8_t { BAJO = 0, MEDIO = 1, ALTO = 2 };

struct UmbralesCaida {
  float caidaLibre;
  float impacto;
  float impactoFuerte;
  float inclinacion;
  float giroReposo;
  float reposoMin;
  float reposoMax;
  uint32_t ventanaImpacto;
  uint32_t ventanaConfirmacion;
  uint32_t tiempoInmovilidad;
};

extern UmbralesCaida umbralesCaida;

bool perfilSensibilidadValido(uint8_t perfil);
const char* nombrePerfilSensibilidad(uint8_t perfil);
uint8_t perfilSensibilidadActual();
bool iniciarCalibracionNodo();
bool aplicarPerfilSensibilidad(uint8_t perfil, bool guardar = true);
void mostrarCalibracionNodo();
