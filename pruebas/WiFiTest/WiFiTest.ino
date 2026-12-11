// Prueba minima: solo Wi-Fi, sin LoRa ni Arduino Cloud.
// Usa las mismas credenciales del gateway; no las imprime.
#include <ESP8266WiFi.h>
#include "arduino_secrets.h"

namespace {
const char* textoEstado(uint8_t estado) {
  switch (estado) {
    case WL_IDLE_STATUS:     return "IDLE";
    case WL_NO_SSID_AVAIL:   return "SSID NO ENCONTRADO";
    case WL_SCAN_COMPLETED:  return "SCAN COMPLETADO";
    case WL_CONNECTED:       return "CONECTADO";
    case WL_CONNECT_FAILED:  return "FALLO (clave/seguridad)";
    case WL_CONNECTION_LOST: return "CONEXION PERDIDA";
    case WL_DISCONNECTED:    return "DESCONECTADO";
    default:                 return "DESCONOCIDO";
  }
}
const char* textoSeguridad(uint8_t tipo) {
  switch (tipo) {
    case ENC_TYPE_NONE: return "ABIERTA";
    case ENC_TYPE_WEP:  return "WEP";
    case ENC_TYPE_TKIP: return "WPA-TKIP";
    case ENC_TYPE_CCMP: return "WPA2-AES";
    case ENC_TYPE_AUTO: return "AUTO";
    default:            return "OTRA / NO SOPORTADA";
  }
}
}

void setup() {
  Serial.begin(115200);
  delay(200);
  Serial.println(F("\nPRUEBA WIFI MINIMA - 115200 baud"));
  Serial.printf("Longitudes SSID=%u PASS=%u\n",(unsigned)strlen(SECRET_SSID),(unsigned)strlen(SECRET_OPTIONAL_PASS));
  WiFi.persistent(false);
  WiFi.setAutoReconnect(true);
  WiFi.mode(WIFI_STA);
  WiFi.begin(SECRET_SSID,SECRET_OPTIONAL_PASS);
  Serial.println(F("WiFi.begin() ejecutado"));
}

void loop() {
  static unsigned long ultimoEstado=0, ultimoScan=0;
  uint8_t estado=WiFi.status();

  if (millis()-ultimoEstado>=1000) {
    ultimoEstado=millis();
    Serial.printf("t=%lu s | status=%u: %s | IP=%s\n",(unsigned long)(millis()/1000),
      (unsigned)estado,textoEstado(estado),
      estado==WL_CONNECTED ? WiFi.localIP().toString().c_str() : "-");
  }

  if (estado!=WL_CONNECTED && millis()-ultimoScan>=12000) {
    ultimoScan=millis();
    Serial.println(F("Escaneando redes 2.4 GHz..."));
    int n=WiFi.scanNetworks(false,true);
    Serial.printf("Redes encontradas: %d\n",n);
    if (n>20) n=20;
    for (int i=0;i<n;i++) {
      String ssid=WiFi.SSID(i);
      Serial.printf("%2d: %-32s%s | ch=%2u | RSSI=%4d | %s\n",i+1,ssid.c_str(),
        strcmp(ssid.c_str(),SECRET_SSID) ? "" : " <== CONFIGURADA",
        WiFi.channel(i),WiFi.RSSI(i),textoSeguridad((uint8_t)WiFi.encryptionType(i)));
    }
  }
  delay(100);
}
