#pragma once
#include <stdint.h>
inline bool azarFijoLoRa = false;
inline uint32_t valorAzarLoRa = 1;
inline uint32_t esp_random() {
  if (!azarFijoLoRa) valorAzarLoRa = valorAzarLoRa * 1664525u + 1013904223u;
  return valorAzarLoRa;
}
