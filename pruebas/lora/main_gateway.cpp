#include <cassert>
#include <iostream>
#include "Arduino.h"
#include "EstadoGateway.h"
#include "LoRaGateway.h"

DatosGateway datosGateway;
uint32_t reloj = 0;
SerialMock Serial;
void procesarPaquete(const char*) {}

bool configurar(uint32_t baudModulo, uint32_t& ticks) {
  datosGateway = DatosGateway();
  reloj = 0; Serial.texto.str(""); modemBaud = baudModulo;
  iniciarRadioGateway();
  for (ticks=0; ticks<2000 && !datosGateway.radio.loraDisponible; ++ticks) {
    reloj += 10;
    atenderRecepcion();
    atenderConfiguracion();
  }
  return datosGateway.radio.loraDisponible;
}

int main() {
  uint32_t ticks;
  assert(configurar(9600, ticks));
  assert(baudLoRaGateway() == 9600);
  assert(Serial.texto.str().find("LORA LISTO - UART 9600") != std::string::npos);
  std::cout << "OK: gateway con modulo a 9600 (" << ticks << " ticks)\n";

  assert(configurar(115200, ticks));
  assert(baudLoRaGateway() == 115200);
  assert(Serial.texto.str().find("LORA LISTO - UART 115200") != std::string::npos);
  std::cout << "OK: gateway con modulo a 115200 (" << ticks << " ticks)\n";
  return 0;
}
