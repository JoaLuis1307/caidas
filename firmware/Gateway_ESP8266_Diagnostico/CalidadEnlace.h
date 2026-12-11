#pragma once
#include <stdint.h>
#include <stddef.h>

namespace CalidadEnlace {
// Referencia: ficha RYLR498_EN.pdf de REYAX, sensibilidad publicada -129 dBm.
// Los rangos de prueba son criterios del proyecto, no limites certificados.
constexpr int SENSIBILIDAD = -129;
constexpr int BUENA = -105, ATENCION = -115, DEBIL = -122;
constexpr uint32_t PAUSA = 6000, SIN_CONEXION = 12000, ESTABILIDAD = 30000;
constexpr uint8_t CAPACIDAD = 60, MIN_MUESTRAS = 5;

struct Muestra { uint32_t instante = 0; int16_t rssi = 0; float snr = 0; };
enum class Nivel { SIN_DATOS, EVALUANDO, BUENO, ATENCION, DEBIL, CRITICO, INTERMITENTE, DESCONECTADO };

struct Historial {
  Muestra muestras[CAPACIDAD];
  uint8_t inicio = 0, cantidad = 0;

  const Muestra& muestra(uint8_t i) const { return muestras[(inicio + i) % CAPACIDAD]; }
  void registrar(uint32_t ahora, int rssi, float snr) {
    uint8_t pos = (inicio + cantidad) % CAPACIDAD;
    if (cantidad == CAPACIDAD) inicio = (inicio + 1) % CAPACIDAD;
    else ++cantidad;
    muestras[pos] = {ahora, (int16_t)rssi, snr};
  }
  uint32_t edad(uint32_t ahora) const {
    return cantidad ? (uint32_t)(ahora - muestra(cantidad - 1).instante) : 0;
  }
  unsigned pausasRecientes(uint32_t ahora) const {
    unsigned pausas = 0;
    for (uint8_t i = 1; i < cantidad; ++i) {
      if ((uint32_t)(ahora - muestra(i).instante) <= ESTABILIDAD &&
          (uint32_t)(muestra(i).instante - muestra(i - 1).instante) > PAUSA) ++pausas;
    }
    return pausas;
  }
  uint32_t mayorPausa(uint32_t ahora) const {
    uint32_t mayor = edad(ahora);
    for (uint8_t i = 1; i < cantidad; ++i) {
      uint32_t intervalo = muestra(i).instante - muestra(i - 1).instante;
      if (intervalo > mayor) mayor = intervalo;
    }
    return mayor;
  }
  Nivel nivel(uint32_t ahora) const {
    if (!cantidad) return Nivel::SIN_DATOS;
    if (edad(ahora) > SIN_CONEXION) return Nivel::DESCONECTADO;
    int rssi = muestra(cantidad - 1).rssi;
    if (rssi < DEBIL) return Nivel::CRITICO;
    if (rssi < ATENCION) return Nivel::DEBIL;
    if (edad(ahora) > PAUSA || pausasRecientes(ahora)) return Nivel::INTERMITENTE;
    if (rssi < BUENA) return Nivel::ATENCION;
    if (cantidad < MIN_MUESTRAS) return Nivel::EVALUANDO;
    // Una recepcion fuerte aislada no debe ocultar las lecturas debiles previas.
    for (uint8_t i = cantidad - MIN_MUESTRAS; i < cantidad; ++i) {
      if (muestra(i).rssi < BUENA) return Nivel::ATENCION;
    }
    return Nivel::BUENO;
  }
};

inline const char* clave(Nivel n) {
  switch (n) {
    case Nivel::BUENO: return "good";
    case Nivel::ATENCION: return "caution";
    case Nivel::DEBIL: return "weak";
    case Nivel::CRITICO: return "critical";
    case Nivel::INTERMITENTE: return "intermittent";
    case Nivel::DESCONECTADO: return "offline";
    case Nivel::EVALUANDO: return "checking";
    default: return "waiting";
  }
}
} // namespace CalidadEnlace
