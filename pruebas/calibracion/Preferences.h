#pragma once
#include <cstddef>
#include <cstdint>

// Memoria simulada que sobrevive a iniciarCalibracionNodo().
inline bool memoriaDisponible = true, escrituraDisponible = true, hayPerfil = false;
inline uint8_t perfilGuardado = 0;
class Preferences {
public:
  bool begin(const char*, bool) { return memoriaDisponible; }
  uint8_t getUChar(const char*, uint8_t defecto) { return hayPerfil ? perfilGuardado : defecto; }
  size_t putUChar(const char*, uint8_t valor) {
    if (!escrituraDisponible) return 0;
    hayPerfil = true; perfilGuardado = valor; return sizeof(valor);
  }
  void end() {}
};
