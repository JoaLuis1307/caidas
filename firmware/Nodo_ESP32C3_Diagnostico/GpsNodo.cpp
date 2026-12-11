#include "EstadoNodo.h"
#include "GpsNodo.h"
#include "LoRaNodo.h"
#include <math.h>
#include <string.h>
#include <stdio.h>
#include <TinyGPSPlus.h>
namespace { TinyGPSPlus gps; HardwareSerial& GPSSerial=Serial0; }
bool ubicacionGPSValida() {
  return gps.location.isValid() && gps.location.age() <= EDAD_MAX_GPS;
}

void mostrarUbicacionGPS() {
  Serial.println("==========================");
  Serial.println("UBICACION GPS VALIDA");
  Serial.print("LATITUD: ");
  Serial.println(gps.location.lat(), 6);
  Serial.print("LONGITUD: ");
  Serial.println(gps.location.lng(), 6);

  Serial.print("ALTITUD (m): ");
  if (gps.altitude.isValid() && gps.altitude.age() <= EDAD_MAX_GPS) {
    Serial.println(gps.altitude.meters(), 2);
  } else {
    Serial.println("NO DISPONIBLE");
  }

  Serial.print("SATELITES: ");
  if (gps.satellites.isValid() && gps.satellites.age() <= EDAD_MAX_GPS) {
    Serial.println(gps.satellites.value());
  } else {
    Serial.println("NO DISPONIBLE");
  }

  Serial.print("HDOP: ");
  if (gps.hdop.isValid() && gps.hdop.age() <= EDAD_MAX_GPS) {
    Serial.println(gps.hdop.hdop(), 2);
  } else {
    Serial.println("NO DISPONIBLE");
  }

  Serial.print("EDAD DE COORDENADAS (ms): ");
  Serial.println(gps.location.age());

  Serial.print("GOOGLE MAPS: https://www.google.com/maps?q=");
  Serial.print(gps.location.lat(), 6);
  Serial.print(',');
  Serial.println(gps.location.lng(), 6);
  Serial.println("==========================");

  encolarEvento("GPS");
}

void solicitarUbicacionGPS() {
  Serial.println("UBICACION GPS SOLICITADA");
  if (ubicacionGPSValida()) {
    mostrarUbicacionGPS();
    datosNodo.gps.ubicacionSolicitada = false;
  } else {
    datosNodo.gps.ubicacionSolicitada = true;
    datosNodo.gps.inicioSolicitudGPS = millis();
    datosNodo.gps.ultimoReporteGPS = datosNodo.gps.inicioSolicitudGPS;
    Serial.println("ESPERANDO POSICION GPS VALIDA...");
    encolarEvento("GPS_PEND", false);
  }
}

void leerGPS() {
  // Limitar trabajo por iteracion para no monopolizar el loop.
  for (int i = 0; i < 256 && GPSSerial.available(); i++) {
    gps.encode(static_cast<char>(GPSSerial.read()));
  }

  if (!datosNodo.gps.ubicacionSolicitada) return;

  if (ubicacionGPSValida()) {
    mostrarUbicacionGPS();
    datosNodo.gps.ubicacionSolicitada = false;
    return;
  }

  uint32_t ahora = millis();
  if (ahora - datosNodo.gps.inicioSolicitudGPS >= ESPERA_MAX_GPS) {
    datosNodo.gps.ubicacionSolicitada = false;
    Serial.println("GPS: SIN POSICION VALIDA EN 120 SEGUNDOS");
    encolarEvento("GPS_SIN_FIX", false);
    Serial.println("Ubicacion aun no disponible. Si hay auxilio activo se enviara cuando el GPS la consiga. g reintenta la consulta.");
    return;
  }

  if (ahora - datosNodo.gps.ultimoReporteGPS >= INTERVALO_REPORTE_GPS) {
    datosNodo.gps.ultimoReporteGPS = ahora;
    Serial.print("GPS: esperando posicion | bytes recibidos: ");
    Serial.print(gps.charsProcessed());
    Serial.print(" | satelites: ");
    if (gps.satellites.isValid() && gps.satellites.age() <= EDAD_MAX_GPS) {
      Serial.println(gps.satellites.value());
    } else {
      Serial.println("NO DISPONIBLE");
    }
  }
}

void inicializarGPS() {
  // PPS no se necesita para decodificar las coordenadas NMEA.
  pinMode(GPS_PPS_PIN, INPUT);
  GPSSerial.setRxBufferSize(1024);
  GPSSerial.begin(GPS_BAUD, SERIAL_8N1, GPS_RX_PIN, GPS_TX_PIN);
  Serial.println("GPS UART0 INICIADA: 9600 BAUD | RX20 TX21");
  Serial.println("Pulsador 2: solicitar auxilio y enviar ubicacion. Comando g: consultar solo ubicacion.");

}
double latitudGPS(){return gps.location.lat();}
double longitudGPS(){return gps.location.lng();}
bool satelitesGPSValidos(){return gps.satellites.isValid() && gps.satellites.age()<=EDAD_MAX_GPS;}
unsigned long numeroSatelitesGPS(){return gps.satellites.value();}
unsigned long caracteresGPS(){return gps.charsProcessed();}
unsigned long sentenciasValidasGPS(){return gps.passedChecksum();}
unsigned long sentenciasConFixGPS(){return gps.sentencesWithFix();}
unsigned long checksumFallidoGPS(){return gps.failedChecksum();}
