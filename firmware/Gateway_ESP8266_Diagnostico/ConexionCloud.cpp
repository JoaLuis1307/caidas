#include "ConexionCloud.h"
#include <ArduinoIoTCloud.h>
#include <Arduino_ConnectionHandler.h>
#include <ESP8266WiFi.h>
#ifndef CAIDAS_SECRET_HEADER
#define CAIDAS_SECRET_HEADER "arduino_secrets.h"
#endif
#include CAIDAS_SECRET_HEADER

bool conectadoD1 = false, conectadoD2 = false;
bool gpsValidoD1 = false, gpsValidoD2 = false;
bool caidaD1 = false, caidaD2 = false;
float bpm_t1 = 0, oxino_t1 = 0;
float bpm_t2 = 0, oxigeno_t2 = 0;
CloudLocation ubicacion_t1, ubicacion_t2;
String texto_aviso = "Persona 1: esperando conexión con su dispositivo.\nPersona 2: esperando conexión con su dispositivo.";

bool cloudIniciado = false;
WiFiConnectionHandler conexionWiFi(SECRET_SSID, SECRET_OPTIONAL_PASS);

namespace {
const char* textoEstadoWiFi(uint8_t estado) {
  switch (estado) {
    case WL_IDLE_STATUS:     return "IDLE";
    case WL_NO_SSID_AVAIL:   return "SSID no encontrado";
    case WL_SCAN_COMPLETED:  return "escaneo completado";
    case WL_CONNECTED:       return "conectado";
    case WL_CONNECT_FAILED:  return "clave o seguridad rechazada";
    case WL_CONNECTION_LOST: return "conexion perdida";
    case WL_DISCONNECTED:    return "desconectado";
    default:                 return "desconocido";
  }
}

const char* textoSeguridadWiFi(uint8_t tipo) {
  switch (tipo) {
    case ENC_TYPE_NONE: return "abierta";
    case ENC_TYPE_WEP:  return "WEP";
    case ENC_TYPE_TKIP: return "WPA-TKIP";
    case ENC_TYPE_CCMP: return "WPA2-AES";
    case ENC_TYPE_AUTO: return "AUTO/WPA3";
    default:            return "no soportada";
  }
}

void imprimirRedesWiFi() {
  int cantidad=WiFi.scanNetworks(false,true);
  Serial.printf_P(PSTR("CLOUD: redes 2.4 GHz detectadas=%d\n"),cantidad);
  if (cantidad<=0) return;
  if (cantidad>12) cantidad=12;
  for (int i=0;i<cantidad;i++) {
    String ssid=WiFi.SSID(i);
    Serial.printf_P(PSTR("  %2d: %-32s | ch=%2u | RSSI=%4d | %s%s\n"),i+1,ssid.c_str(),
      WiFi.channel(i),WiFi.RSSI(i),textoSeguridadWiFi((uint8_t)WiFi.encryptionType(i)),
      ssid==SECRET_SSID ? "  <== CONFIGURADA" : "");
  }
}

bool conectarWiFiConEspera() {
  if (strlen(SECRET_SSID)==0) return false;
  WiFi.persistent(false);
  WiFi.mode(WIFI_STA);
  WiFi.setAutoReconnect(true);
  WiFi.setSleepMode(WIFI_NONE_SLEEP);
  if (WiFi.status()==WL_CONNECTED) {
    Serial.printf_P(PSTR("CLOUD: Wi-Fi ya conectado a \"%s\" IP=%s\n"),
      SECRET_SSID,WiFi.localIP().toString().c_str());
    return true;
  }
  WiFi.disconnect();
  delay(100);
  WiFi.begin(SECRET_SSID,SECRET_OPTIONAL_PASS);
  uint32_t inicio=millis();
  uint32_t ultimoAviso=inicio;
  uint8_t ultimoEstado=255;
  while (millis()-inicio < 20000) {
    uint8_t estado=WiFi.status();
    if (estado!=ultimoEstado) {
      ultimoEstado=estado;
      Serial.printf_P(PSTR("CLOUD: Wi-Fi status=%u (%s) t=%lus\n"),(unsigned)estado,
        textoEstadoWiFi(estado),(unsigned long)((millis()-inicio)/1000));
    }
    if (estado==WL_CONNECTED) {
      Serial.printf_P(PSTR("CLOUD: Wi-Fi CONECTADO a \"%s\" | IP=%s | RSSI=%d dBm\n"),
        SECRET_SSID,WiFi.localIP().toString().c_str(),WiFi.RSSI());
      return true;
    }
    if (millis()-ultimoAviso>=3000) {
      ultimoAviso=millis();
      Serial.printf_P(PSTR("CLOUD: esperando Wi-Fi \"%s\"... %lus | status=%u (%s)\n"),
        SECRET_SSID,(unsigned long)((millis()-inicio)/1000),(unsigned)estado,
        textoEstadoWiFi(estado));
    }
    delay(100);
  }
  Serial.printf_P(PSTR("CLOUD: Wi-Fi NO conecto a \"%s\" en 20 s | status=%u (%s)\n"),
    SECRET_SSID,(unsigned)WiFi.status(),textoEstadoWiFi(WiFi.status()));
  Serial.println(F("CLOUD: use 2.4 GHz, WPA2-AES, clave correcta y buena cobertura. Escaneo:"));
  imprimirRedesWiFi();
  return false;
}
}


bool credencialesCloudCompletas() {
  return strlen(SECRET_SSID) && strlen(SECRET_DEVICE_KEY) &&
         strlen(DEVICE_LOGIN_NAME);
}

void iniciarCloud() {
  if (!credencialesCloudCompletas()) {
    WiFi.mode(WIFI_OFF);
    Serial.println(F("CLOUD: complete arduino_secrets.h; LoRa sigue disponible"));
    return;
  }
  ArduinoCloud.setBoardId(DEVICE_LOGIN_NAME);
  ArduinoCloud.setSecretDeviceKey(SECRET_DEVICE_KEY);
  // Registrar las 7 variables del Thing y las 2 banderas de caida.
  ArduinoCloud.addProperty(bpm_t1, Permission::Read).publishOnChange(0);
  ArduinoCloud.addProperty(oxino_t1, Permission::Read).publishOnChange(0);
  ArduinoCloud.addProperty(bpm_t2, Permission::Read).publishOnChange(0);
  ArduinoCloud.addProperty(oxigeno_t2, Permission::Read).publishOnChange(0);
  ArduinoCloud.addProperty(ubicacion_t1, Permission::Read).publishOnChange(0.000001f);
  ArduinoCloud.addProperty(ubicacion_t2, Permission::Read).publishOnChange(0.000001f);
  ArduinoCloud.addProperty(texto_aviso, Permission::Read).publishOnChange(0);
  ArduinoCloud.addProperty(caidaD1, Permission::Read).publishOnChange(0);
  ArduinoCloud.addProperty(caidaD2, Permission::Read).publishOnChange(0);
  ArduinoCloud.addProperty(conectadoD1, Permission::Read).publishOnChange(0);
  ArduinoCloud.addProperty(conectadoD2, Permission::Read).publishOnChange(0);
  setDebugMessageLevel(DBG_INFO);
  bool wifiListo = conectarWiFiConEspera();
  ArduinoCloud.begin(conexionWiFi);
  ArduinoCloud.printDebugInfo();
  cloudIniciado = true;
  if (wifiListo) {
    Serial.printf_P(PSTR("CLOUD: iniciando sesion TLS (heap=%u, bloqueMax=%u)...\n"),
      ESP.getFreeHeap(), ESP.getMaxFreeBlockSize());
    uint32_t t0 = millis();
    while (!ArduinoCloud.connected() && millis() - t0 < 10000) {
      ArduinoCloud.update();
      delay(50);
    }
    Serial.println(ArduinoCloud.connected()
      ? F("CLOUD: SESION MQTT CONECTADA")
      : F("CLOUD: conexion en segundo plano activa"));
  }
}

void prepararVariablesCloud(const PanelNodos::Estado* nodos, uint32_t ahora) {
  conectadoD1 = nodos[0].reciente(ahora);
  conectadoD2 = nodos[1].reciente(ahora);
  gpsValidoD1 = conectadoD1 && nodos[0].lectura.gpsValido;
  gpsValidoD2 = conectadoD2 && nodos[1].lectura.gpsValido;
  caidaD1 = nodos[0].lectura.caida;
  caidaD2 = nodos[1].lectura.caida;
  char d1[PanelNodos::CAPACIDAD_AVISO], d2[PanelNodos::CAPACIDAD_AVISO];
  char texto[2 * PanelNodos::CAPACIDAD_AVISO];
  PanelNodos::resumen(nodos[0],1,ahora,d1,sizeof(d1));
  PanelNodos::resumen(nodos[1],2,ahora,d2,sizeof(d2));
  snprintf(texto,sizeof(texto),"%s\n%s",d1,d2);
  // Conservar el ultimo valor valido recibido: no publicar 0 cuando el nodo
  // esta desconectado o no tiene una lectura nueva. El estado real se ve en
  // conectadoD1/conectadoD2 y en texto_aviso.
  if (conectadoD1 && nodos[0].lectura.bpm >= 0) bpm_t1 = (float)nodos[0].lectura.bpm;
  if (conectadoD1 && nodos[0].lectura.spo2 >= 0) oxino_t1 = (float)nodos[0].lectura.spo2;
  if (conectadoD2 && nodos[1].lectura.bpm >= 0) bpm_t2 = (float)nodos[1].lectura.bpm;
  if (conectadoD2 && nodos[1].lectura.spo2 >= 0) oxigeno_t2 = (float)nodos[1].lectura.spo2;
  if (nodos[0].tieneUbicacion) ubicacion_t1 = Location((float)nodos[0].ultimaLatitud,(float)nodos[0].ultimaLongitud);
  if (nodos[1].tieneUbicacion) ubicacion_t2 = Location((float)nodos[1].ultimaLatitud,(float)nodos[1].ultimaLongitud);
  if (texto_aviso != texto) texto_aviso = texto;
}

void atenderCloud(){if(cloudIniciado) ArduinoCloud.update();}
bool cloudConectado(){return cloudIniciado && ArduinoCloud.connected();}
