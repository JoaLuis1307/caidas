#include "ConfigGateway.h"
#include "EstadoGateway.h"
#include "LoRaGateway.h"
#include "MenuSerialGateway.h"
#include "ConexionCloud.h"
#include <ArduinoIoTCloud.h>
#include <string.h>
#include <ESP8266WiFi.h>
#ifndef CAIDAS_SECRET_HEADER
#define CAIDAS_SECRET_HEADER "arduino_secrets.h"
#endif
#include CAIDAS_SECRET_HEADER
namespace {
const char* textoEstadoWiFi(uint8_t estado) {
  switch (estado) {
    case WL_IDLE_STATUS:     return "IDLE";
    case WL_NO_SSID_AVAIL:   return "SSID NO ENCONTRADO";
    case WL_SCAN_COMPLETED:  return "SCAN COMPLETADO";
    case WL_CONNECTED:       return "CONECTADO";
    case WL_CONNECT_FAILED:  return "FALLO DE CONEXION (clave/seguridad)";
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
void mostrarMenu() {
  Serial.println(F("\n========== MENU GATEWAY ESP8266 =========="));
  Serial.println(F("1/p Resumen D1 y D2   2 Sensores del nodo seleccionado"));
  Serial.println(F("3 GPS / mapa         4 LoRa / ultima trama"));
  Serial.println(F("5 Wi-Fi y Cloud      6 Seleccionar D1 | 7 Seleccionar D2"));
  Serial.println(F("a Panel ON/OFF       v Diagnostico | m/? Menu"));
  Serial.println(F("r Reiniciar config AT | w Escanear Wi-Fi"));
  Serial.println(F("Gateway=100 | D1=1 | D2=2 | panel cada 3 s | monitor 115200"));
}

void mostrarSensores() {
  const PanelNodos::Estado& n=datosGateway.nodos[datosGateway.monitor.nodoVista];
  Serial.printf("D%u | %s\n",datosGateway.monitor.nodoVista+1,n.reciente(millis()) ? "DATOS RECIENTES" : "SIN DATOS RECIENTES");
  if (!n.recibido) { Serial.println(F("Esperando primera trama valida")); return; }
  Serial.print(F("BPM: ")); if (n.lectura.bpm>=0) Serial.print(n.lectura.bpm); else Serial.print(F("NA"));
  Serial.print(F(" | SpO2: ")); if (n.lectura.spo2>=0) Serial.print(n.lectura.spo2); else Serial.print(F("NA"));
  Serial.println(F(" % (ultima lectura recibida)"));
  Serial.printf("CAIDA: %s | GPS: %s\n",n.lectura.caida ? "ALERTA" : "NO",n.lectura.gpsValido ? "VALIDO EN LA TRAMA" : "SIN FIX");
  if (n.lectura.mpuValido)
    Serial.printf("MPU legacy: %.2f g | roll=%.2f | pitch=%.2f\n",n.lectura.aceleracion,n.lectura.roll,n.lectura.pitch);
  else Serial.println(F("Trama principal V2: movimiento se procesa en el nodo para detectar caidas."));
}

void mostrarGPS() {
  const PanelNodos::Estado& n=datosGateway.nodos[datosGateway.monitor.nodoVista];
  bool vigente=n.reciente(millis()) && n.lectura.gpsValido;
  Serial.printf("GPS D%u: %s\n",datosGateway.monitor.nodoVista+1,vigente ? "VALIDO" : "SIN FIX RECIENTE");
  if (!n.tieneUbicacion) { Serial.println(F("Todavia no se recibio una posicion real")); return; }
  if (!vigente) Serial.println(F("Se muestra la ULTIMA POSICION CONOCIDA, no una posicion actual."));
  Serial.print(F("Latitud: ")); Serial.println(n.ultimaLatitud,6);
  Serial.print(F("Longitud: ")); Serial.println(n.ultimaLongitud,6);
  Serial.print(F("MAPA: https://www.google.com/maps?q="));
  Serial.print(n.ultimaLatitud,6); Serial.print(','); Serial.println(n.ultimaLongitud,6);
}

void mostrarLoRa() {
  const PanelNodos::Estado& n=datosGateway.nodos[datosGateway.monitor.nodoVista];
  Serial.printf("LoRa: %s | gateway=100 | UART=%u | RX=D6/GPIO12 TX=D5/GPIO14\n",
    datosGateway.radio.loraDisponible ? "LISTO" : "CONFIGURANDO",(unsigned)baudLoRaGateway());
  Serial.printf("RX total=%lu | rechazados=%lu | HOLA=%lu | errores UART=%lu\n",
    (unsigned long)datosGateway.paquetesRecibidos,(unsigned long)datosGateway.paquetesInvalidos,(unsigned long)datosGateway.pruebasRecibidas,(unsigned long)datosGateway.radio.erroresUART);
  Serial.printf("D%u: RX=%lu | repetidos=%lu\n",datosGateway.monitor.nodoVista+1,(unsigned long)n.paquetes,(unsigned long)n.duplicados);
  if (n.recibido) {
    Serial.printf("Ultima trama hace %lu ms | seq=%lu\n",(unsigned long)(millis()-n.ultimoPaquete),(unsigned long)n.lectura.secuencia);
    Serial.print(F("TRAMA: ")); Serial.println(n.lectura.trama);
  }
}

void mostrarCloud() {
  if (!cloudIniciado) { Serial.println(F("CLOUD: PENDIENTE - complete arduino_secrets.h y verifique las variables del Thing")); return; }
  uint8_t estadoWiFi=WiFi.status();
  bool wifiOK=estadoWiFi==WL_CONNECTED;
  Serial.printf_P(PSTR("Wi-Fi: %s (status=%u: %s) | Arduino Cloud: %s\n"),wifiOK ? "CONECTADO" : "CONECTANDO",
    (unsigned)estadoWiFi,textoEstadoWiFi(estadoWiFi),
    cloudConectado() ? "CONECTADO" : "CONECTANDO / SIN CONEXION");
  if (wifiOK) { Serial.print(F("IP gateway: ")); Serial.println(WiFi.localIP()); }
  Serial.printf_P(PSTR("D1: %s | D2: %s | heap=%u bytes (bloqueMax=%u)\n"),
    datosGateway.nodos[0].reciente(millis()) ? "RECIENTE" : "SIN DATOS",
    datosGateway.nodos[1].reciente(millis()) ? "RECIENTE" : "SIN DATOS",
    ESP.getFreeHeap(), ESP.getMaxFreeBlockSize());
  Serial.println(F("Thing: bpm_t1, oxino_t1, bpm_t2, oxigeno_t2, ubicacion_t1/t2, texto_aviso"));
  Serial.printf_P(PSTR("Valores listos: bpm_t1=%.0f oxino_t1=%.0f bpm_t2=%.0f oxigeno_t2=%.0f\n"),
    bpm_t1,oxino_t1,bpm_t2,oxigeno_t2);
  Location p1=ubicacion_t1.getValue(), p2=ubicacion_t2.getValue();
  Serial.printf_P(PSTR("Ubicaciones: t1=(%.6f,%.6f) t2=(%.6f,%.6f)\n"),p1.lat,p1.lon,p2.lat,p2.lon);
}

void mostrarPanel() {
  if (!Serial) return;
  Serial.println(F("\n------------ GATEWAY / MONITOR ------------"));
  if (datosGateway.monitor.vistaPanel==2) mostrarSensores();
  else if (datosGateway.monitor.vistaPanel==3) mostrarGPS();
  else if (datosGateway.monitor.vistaPanel==4) mostrarLoRa();
  else if (datosGateway.monitor.vistaPanel==5) mostrarCloud();
  else {
    for (unsigned i=0;i<ProtocoloLoRa::NUM_NODOS;i++) {
      const PanelNodos::Estado& n=datosGateway.nodos[i];
      Serial.printf_P(PSTR("D%u: %s | BPM=%d | SpO2=%d | caida=%s | GPS=%s\n"),i+1,
        n.reciente(millis()) ? "CONECTADO" : "SIN DATOS",n.reciente(millis()) ? n.lectura.bpm : -1,
        n.reciente(millis()) ? n.lectura.spo2 : -1,n.lectura.caida ? "ALERTA" : "NO",
        n.reciente(millis()) && n.lectura.gpsValido ? "VALIDO" : "SIN FIX");
    }
    Serial.print(F("AVISOS: ")); Serial.println(texto_aviso);
  }
  Serial.printf_P(PSTR("Nodo seleccionado D%u | 6=D1 7=D2 | m=menu\n"),datosGateway.monitor.nodoVista+1);
}

void escanearWiFi() {
  uint8_t estado=WiFi.status();
  Serial.printf("SSID configurado: '%s' | status=%u (%s)\n",SECRET_SSID,(unsigned)estado,textoEstadoWiFi(estado));
  Serial.println(F("Escaneando redes 2.4 GHz..."));
  int cantidad=WiFi.scanNetworks(false,true);
  if (cantidad<=0) { Serial.println(F("No se encontraron redes")); return; }
  if (cantidad>20) cantidad=20;
  for (int i=0;i<cantidad;i++) {
    String ssid=WiFi.SSID(i);
    Serial.printf("%2d: %-32s%s | ch=%2u | RSSI=%4d | %s\n",i+1,ssid.c_str(),
      strcmp(ssid.c_str(),SECRET_SSID) ? "" : " <== CONFIGURADA",
      WiFi.channel(i),WiFi.RSSI(i),textoSeguridad((uint8_t)WiFi.encryptionType(i)));
  }
}

void atenderMonitor() {
  for (int i=0;i<16 && Serial.available();i++) {
    char c=Serial.read();
    if (c>='A' && c<='Z') c+='a'-'A';
    if (c>='1' && c<='5') { datosGateway.monitor.vistaPanel=c-'0'; mostrarPanel(); datosGateway.monitor.ultimoPanel=millis(); }
    else if (c=='6' || c=='7') { datosGateway.monitor.nodoVista=c-'6'; mostrarPanel(); datosGateway.monitor.ultimoPanel=millis(); }
    else if (c=='m' || c=='?') mostrarMenu();
    else if (c=='p') { datosGateway.monitor.vistaPanel=1; mostrarPanel(); }
    else if (c=='a') { datosGateway.monitor.panelAutomatico=!datosGateway.monitor.panelAutomatico; Serial.println(datosGateway.monitor.panelAutomatico ? F("PANEL ON") : F("PANEL OFF")); }
    else if (c=='v') { datosGateway.monitor.diagnosticoDetallado=!datosGateway.monitor.diagnosticoDetallado; Serial.println(datosGateway.monitor.diagnosticoDetallado ? F("DIAGNOSTICO ON") : F("DIAGNOSTICO OFF")); }
    else if (c=='r') { reiniciarConfiguracion(false); Serial.println(F("LORA: Reiniciando configuracion AT")); }
    else if (c=='w') escanearWiFi();
  }
  if (datosGateway.monitor.panelAutomatico && millis()-datosGateway.monitor.ultimoPanel>=INTERVALO_PANEL) { datosGateway.monitor.ultimoPanel=millis(); mostrarPanel(); }
}
