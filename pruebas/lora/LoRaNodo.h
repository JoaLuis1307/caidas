#pragma once
void quitarPrimeroLoRa();
void quitarPosicionLoRa(uint8_t posicion);
void limpiarSerialLoRa();
void reiniciarConfiguracion(bool cambiarBaudio = true);
void responderConfiguracion(String respuesta);
void atenderConfiguracion();
void iniciarLoRa();
void encolarEvento(const char* evento, bool incluirGPS = true);
void resultadoRadio(bool ok);
void atenderLoRa();
void pausarTransmision();
void reanudarTransmision();
uint32_t baudLoRaNodo();
