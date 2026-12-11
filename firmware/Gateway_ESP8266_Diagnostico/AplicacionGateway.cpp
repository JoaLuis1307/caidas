#include "AplicacionGateway.h"
#include "EstadoGateway.h"
#include "LoRaGateway.h"
#include "RecepcionGateway.h"
#include "MenuSerialGateway.h"
#include "ConexionCloud.h"
#include "WebServidorGateway.h"
void inicializarGateway() {
  Serial.begin(115200);
  iniciarRadioGateway();
  Serial.println(F("GATEWAY ESP8266 | ADDRESS=100 | D1=1 D2=2 | LoRa 433 MHz"));
  iniciarCloud();
  iniciarWebServidor();
  mostrarMenu();
}

void actualizarGateway() {
  atenderRecepcion();
  if (!datosGateway.radio.loraDisponible) atenderConfiguracion();
  prepararVariablesCloud(datosGateway.nodos,millis());
  atenderCloud();
  atenderRecepcion();
  vigilarNodos();
  atenderMonitor();
  atenderWebServidor();
  yield();
}
