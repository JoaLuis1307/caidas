#include "EstadoGateway.h"
#include "RecepcionGateway.h"
#include "ConexionCloud.h"
#include <string.h>

void procesarPaquete(const char* trama) {
  ProtocoloLoRa::Lectura nueva;
  const char* error;
  ProtocoloLoRa::Resultado resultado = ProtocoloLoRa::analizar(trama, nueva, error);
  if (resultado == ProtocoloLoRa::Resultado::Error) {
    datosGateway.paquetesInvalidos++;
    Serial.print("RX RECHAZADO: "); Serial.println(error);
    return;
  }
  if (resultado == ProtocoloLoRa::Resultado::Prueba) {
    datosGateway.pruebasRecibidas++;
    Serial.printf("PRUEBA LORA OK: HOLA recibido de D%u\n",nueva.origen);
    return; // HOLA no renueva la vigencia de sensores.
  }
  datosGateway.nodos[nueva.origen-1].actualizar(nueva,millis());
  datosGateway.paquetesRecibidos++;
  prepararVariablesCloud(datosGateway.nodos,millis());
  atenderCloud();
  Serial.printf("RX OK D%u | evento=%s | seq=%lu | BPM=%d SpO2=%d | caida=%d | GPS=%d | RSSI=%d SNR=%.1f\n",
    nueva.origen,nueva.evento,(unsigned long)nueva.secuencia,nueva.bpm,nueva.spo2,
    nueva.caida ? 1 : 0, nueva.gpsValido ? 1 : 0, nueva.rssi,nueva.snr);
}

void vigilarNodos(){
  for (unsigned i=0;i<ProtocoloLoRa::NUM_NODOS;i++) {
    PanelNodos::Estado& n=datosGateway.nodos[i];
    if (datosGateway.radio.loraDisponible && !n.avisoSilencio && !n.reciente(millis()) &&
        millis()-n.ultimoPaquete>ProtocoloLoRa::TIEMPO_SIN_DATOS) {
      n.avisoSilencio=true;
      Serial.printf("AVISO D%u: SIN TELEMETRIA VALIDA EN 12 s\n",i+1);
    }
  }

}
