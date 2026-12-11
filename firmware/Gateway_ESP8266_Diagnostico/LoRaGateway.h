#pragma once
#include <Arduino.h>
void reiniciarConfiguracion(bool cambiarBaudio = true);
void responderConfiguracion(String respuesta);
void atenderConfiguracion();
void atenderRecepcion();
void iniciarRadioGateway();
uint32_t baudLoRaGateway();
