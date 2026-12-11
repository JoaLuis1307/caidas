#pragma once
void quitarPrimeroLoRa();
void reiniciarConfiguracion(bool cambiarBaudio = true);
void responderConfiguracion(String respuesta);
void atenderConfiguracion();
void iniciarLoRa();
void encolarEvento(const char* evento, bool incluirGPS = true);
void resultadoRadio(bool ok);
void atenderLoRa();
uint32_t baudLoRaNodo();
