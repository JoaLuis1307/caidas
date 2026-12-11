#include "ConfigGateway.h"
#include "EstadoGateway.h"
#include "LoRaGateway.h"
#include "RecepcionGateway.h"
#include <string.h>
#include <SoftwareSerial.h>
namespace { SoftwareSerial LoRaSerial(LORA_RX,LORA_TX);
struct ParametroRadio { const char* consulta; const char* esperado; const char* escritura; };
const ParametroRadio parametrosRadio[] = {
  {nullptr, "+OK", "AT"},
  {nullptr, "+OK", "AT+MODE=0"},
  {"AT+ADDRESS?", "+ADDRESS=100", "AT+ADDRESS=100"},
  {"AT+NETWORKID?", "+NETWORK=6", "AT+NETWORKID=6"},
  {"AT+BAND?", "+BAND=433000000", "AT+BAND=433000000"},
  {"AT+PARAMETER?", "+PARAMETER=9,7,1,12", "AT+PARAMETER=9,7,1,12"},
  {"AT+CPIN?", "+CPIN=12345678", "AT+CPIN=12345678"},
  {nullptr, "+OK", "AT+CRFOP=0"}
};
const uint8_t TOTAL_PARAMETROS = sizeof(parametrosRadio)/sizeof(parametrosRadio[0]);
// Se prueba primero el baud del proyecto y luego el valor por defecto del modulo.
const uint32_t BAUDIOS_LORA[] = {LORA_BAUD, 115200};
const uint8_t TOTAL_BAUDIOS = sizeof(BAUDIOS_LORA)/sizeof(BAUDIOS_LORA[0]);
uint8_t indiceBaudio = 0;
uint32_t baudioActivo = BAUDIOS_LORA[0];
}
static_assert(ProtocoloLoRa::DIRECCION_GATEWAY==100,"Actualizar direccion AT del gateway" );

uint32_t baudLoRaGateway() { return baudioActivo; }

void limpiarSerialLoRa() {
  while (LoRaSerial.available()) (void)LoRaSerial.read();
}

void aplicarBaudioLoRa(uint8_t indice) {
  indiceBaudio = indice % TOTAL_BAUDIOS;
  baudioActivo = BAUDIOS_LORA[indiceBaudio];
  LoRaSerial.end();
  LoRaSerial.begin(baudioActivo,SWSERIAL_8N1,LORA_RX,LORA_TX,false,256,512);
  datosGateway.radio.indice = 0;
  datosGateway.radio.desborde = false;
  limpiarSerialLoRa();
}

void reiniciarConfiguracion(bool cambiarBaudio) {
  uint8_t pasoFallido = datosGateway.radio.pasoRadio;
  datosGateway.radio.loraDisponible = false;
  datosGateway.radio.esperaConfig = false;
  datosGateway.radio.pasoRadio = datosGateway.radio.faseRadio = 0;
  if (cambiarBaudio && pasoFallido == 0 && TOTAL_BAUDIOS > 1) {
    aplicarBaudioLoRa(indiceBaudio + 1);
    Serial.printf("LORA: UART %lu, reintentando AT\n", (unsigned long)baudioActivo);
    datosGateway.radio.proximaConfig = millis() + 500;
  } else {
    datosGateway.radio.proximaConfig = millis() + 5000;
    Serial.println("LORA: recuperacion programada en 5 s");
  }
}

void responderConfiguracion(String respuesta) {
  if (!datosGateway.radio.esperaConfig) return;
  respuesta.trim();
  if (respuesta.startsWith("+ERR=")) {
    datosGateway.radio.esperaConfig = false;
    Serial.print("AT ERROR EN PASO: "); Serial.println(datosGateway.radio.pasoRadio);
    Serial.print("RADIO: "); Serial.println(respuesta);
    reiniciarConfiguracion();
    return;
  }
  respuesta.replace("+NETWORKID=", "+NETWORK=");
  const ParametroRadio &p = parametrosRadio[datosGateway.radio.pasoRadio];
  datosGateway.radio.esperaConfig = false;
  datosGateway.radio.proximaConfig = millis() + 100;
  if (datosGateway.radio.faseRadio == 1) {
    if (respuesta == "+OK") datosGateway.radio.faseRadio = 2;
    else reiniciarConfiguracion();
  } else if (respuesta.equalsIgnoreCase(p.esperado)) {
    datosGateway.radio.faseRadio = 0;
    if (++datosGateway.radio.pasoRadio == TOTAL_PARAMETROS) {
      datosGateway.radio.loraDisponible = true;
      Serial.printf("LORA LISTO - UART %lu - PARAMETROS VERIFICADOS\n", (unsigned long)baudioActivo);
    }
  } else if (datosGateway.radio.faseRadio == 0 && p.consulta && respuesta.startsWith("+")) {
    datosGateway.radio.faseRadio = 1;
  } else {
    Serial.print("AT RESPUESTA INESPERADA EN PASO: "); Serial.println(datosGateway.radio.pasoRadio);
    reiniciarConfiguracion();
  }
}

void atenderConfiguracion() {
  if (datosGateway.radio.loraDisponible) return;
  uint32_t ahora = millis();
  if (datosGateway.radio.esperaConfig) {
    if (ahora - datosGateway.radio.inicioConfig >= 3000) {
      Serial.print("AT TIMEOUT EN PASO: "); Serial.println(datosGateway.radio.pasoRadio);
      reiniciarConfiguracion();
    }
    return;
  }
  if ((int32_t)(ahora - datosGateway.radio.proximaConfig) < 0) return;
  const ParametroRadio &p = parametrosRadio[datosGateway.radio.pasoRadio];
  const char* cmd = (datosGateway.radio.faseRadio == 1 || !p.consulta) ? p.escritura : p.consulta;
  limpiarSerialLoRa();
  // No imprimir la clave de prueba en el monitor.
  if (datosGateway.monitor.diagnosticoDetallado) { Serial.print("AT >> "); Serial.println(strncmp(cmd,"AT+CPIN=",8)==0 ? "AT+CPIN=***" : cmd); }
  LoRaSerial.print(cmd); LoRaSerial.print("\r\n");
  datosGateway.radio.inicioConfig = millis();
  datosGateway.radio.esperaConfig = true;
}

void atenderRecepcion() {
  for (int i=0;i<512 && LoRaSerial.available();i++) {
    char ch=(char)LoRaSerial.read();
    if (ch=='\n') {
      datosGateway.radio.linea[datosGateway.radio.indice]=0;
      if (!datosGateway.radio.desborde && datosGateway.radio.indice) {
        if (!strncmp(datosGateway.radio.linea,"+RCV=",5)) {
          if (datosGateway.monitor.diagnosticoDetallado) { Serial.print(F("RAW: ")); Serial.println(datosGateway.radio.linea); }
          procesarPaquete(datosGateway.radio.linea);
        } else {
          String r(datosGateway.radio.linea); r.trim();
          if (r=="+READY") {
            if (datosGateway.radio.loraDisponible) reiniciarConfiguracion(false);
            else if (datosGateway.radio.esperaConfig) {
              datosGateway.radio.esperaConfig = false;
              datosGateway.radio.proximaConfig = millis() + 200;
              if (datosGateway.monitor.diagnosticoDetallado) Serial.println(F("RADIO: +READY, reintentando paso"));
            }
          }
          else if (r.startsWith("+")) {
            if (datosGateway.monitor.diagnosticoDetallado && !r.startsWith("+CPIN=")) Serial.println(r);
            if (!datosGateway.radio.loraDisponible) responderConfiguracion(r);
          }
        }
      }
      if (datosGateway.radio.desborde) { datosGateway.radio.erroresUART++; Serial.println(F("ERROR: LINEA UART DEMASIADO LARGA")); }
      datosGateway.radio.indice=0; datosGateway.radio.desborde=false;
    } else if (ch!='\r') {
      if (datosGateway.radio.indice<sizeof(datosGateway.radio.linea)-1) datosGateway.radio.linea[datosGateway.radio.indice++]=ch;
      else datosGateway.radio.desborde=true;
    }
  }
  if (LoRaSerial.overflow()) { datosGateway.radio.erroresUART++; datosGateway.radio.desborde=true; Serial.println(F("ERROR: DESBORDE SOFTWARE SERIAL")); }
}

void iniciarRadioGateway(){
  aplicarBaudioLoRa(0);
  datosGateway.radio.proximaConfig=millis()+2500;
  Serial.printf("LORA UART %lu baudios; detectando velocidad del modulo\n", (unsigned long)baudioActivo);
}
