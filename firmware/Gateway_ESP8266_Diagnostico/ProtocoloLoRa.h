#pragma once

// Analizador sin dependencias Arduino: una trama invalida nunca modifica la lectura.
#include <stdint.h>
#include <stdlib.h>
#include <string.h>
#include <math.h>
#include <errno.h>
#include <stdio.h>

namespace ProtocoloLoRa {
constexpr unsigned NUM_NODOS = 2;
constexpr unsigned DIRECCION_GATEWAY = 100;
constexpr uint32_t TIEMPO_SIN_DATOS = 12000; // Cuatro periodos de telemetria.

struct Lectura {
  unsigned origen = 0;
  char evento[16] = "";
  uint32_t secuencia = 0;
  int bpm = -1, spo2 = -1, satelites = -1;
  float aceleracion = -1, roll = 0, pitch = 0;
  bool mpuValido = false, caida = false, buzzer = false, gpsValido = false;
  double latitud = 0, longitud = 0;
  int rssi = 0;
  float snr = 0;
  char trama[241] = "";
};

enum class Resultado { Datos, Prueba, Error };

inline bool sinSigno(const char* s, uint32_t& valor) {
  if (!s || !*s) return false;
  uint32_t n = 0;
  for (; *s; ++s) {
    if (*s < '0' || *s > '9') return false;
    unsigned d = *s - '0';
    if (n > (UINT32_MAX - d) / 10) return false;
    n = n * 10 + d;
  }
  valor = n;
  return true;
}

inline bool numero(const char* s, double minimo, double maximo, double& valor) {
  if (!s || !*s || *s == ' ' || *s == '\t') return false;
  char* fin;
  errno = 0;
  double n = strtod(s, &fin);
  if (fin == s || *fin || errno == ERANGE || !isfinite(n) || n < minimo || n > maximo) return false;
  valor = n;
  return true;
}

inline bool opcionalEntero(const char* s, unsigned minimo, unsigned maximo, int& valor) {
  if (!strcmp(s, "NA")) { valor = -1; return true; }
  uint32_t n;
  if (!sinSigno(s, n) || n < minimo || n > maximo) return false;
  valor = (int)n;
  return true;
}

inline bool bandera(const char* s, bool& valor) {
  if (strcmp(s, "0") && strcmp(s, "1")) return false;
  valor = s[0] == '1';
  return true;
}

inline Resultado analizar(const char* entrada, Lectura& salida, const char*& error) {
  error = "TRAMA INVALIDA";
  if (!entrada || strncmp(entrada, "+RCV=", 5)) return Resultado::Error;
  char* fin;
  const char* cursor = entrada + 5;
  if (*cursor < '0' || *cursor > '9') return Resultado::Error;
  errno = 0;
  unsigned long origen = strtoul(cursor, &fin, 10);
  if (errno == ERANGE || *fin != ',' || origen < 1 || origen > NUM_NODOS) {
    error = "ORIGEN DEBE SER D1=1 O D2=2"; return Resultado::Error;
  }
  cursor = fin + 1;
  if (*cursor < '0' || *cursor > '9') return Resultado::Error;
  errno = 0;
  unsigned long longitud = strtoul(cursor, &fin, 10);
  if (errno == ERANGE || *fin != ',' || longitud < 1 || longitud > 240) {
    error = "LONGITUD INVALIDA"; return Resultado::Error;
  }
  cursor = fin + 1;
  if (strlen(cursor) < longitud + 4 || cursor[longitud] != ',') {
    error = "LONGITUD NO COINCIDE"; return Resultado::Error;
  }
  Lectura nueva;
  nueva.origen = (unsigned)origen;
  memcpy(nueva.trama, cursor, longitud);
  nueva.trama[longitud] = 0;
  cursor += longitud + 1;
  const char* separador = strchr(cursor, ',');
  if (!separador || separador - cursor >= 16) return Resultado::Error;
  char rssi[16];
  memcpy(rssi, cursor, separador - cursor); rssi[separador - cursor] = 0;
  double n;
  if (!numero(rssi, -200, 0, n) || floor(n) != n) return Resultado::Error;
  nueva.rssi = (int)n;
  if (!numero(separador + 1, -40, 40, n)) return Resultado::Error;
  nueva.snr = (float)n;
  char hola[32]; snprintf(hola,sizeof(hola),"HOLA DESDE EL NODO %u",nueva.origen);
  if (!strcmp(nueva.trama, hola)) {
    salida = nueva;
    error = nullptr; return Resultado::Prueba;
  }
  char copia[241]; strcpy(copia, nueva.trama);
  char* campos[13]; campos[0] = copia;
  unsigned cantidad = 1;
  for (char* p = copia; *p; ++p) {
    if (*p == ';') {
      if (cantidad == 13) { error = "SOBRAN CAMPOS"; return Resultado::Error; }
      *p = 0; campos[cantidad++] = p + 1;
    }
  }
  bool compacta = !strcmp(campos[0],"V2");
  if (cantidad != (compacta ? 9u : 13u)) {
    error = "SE ESPERAN 9 CAMPOS V2 O 13 LEGACY"; return Resultado::Error;
  }
  const char* evento = campos[compacta ? 1 : 0];
  if (strcmp(evento,"DATA") && strcmp(evento,"CAIDA") && strcmp(evento,"CANCELADA") && strcmp(evento,"SOS") &&
      strcmp(evento,"GPS") && strcmp(evento,"GPS_PEND") && strcmp(evento,"GPS_SIN_FIX")) {
    error = "EVENTO DESCONOCIDO"; return Resultado::Error;
  }
  strcpy(nueva.evento, evento);
  if (!sinSigno(campos[compacta ? 2 : 1], nueva.secuencia) ||
      !opcionalEntero(campos[compacta ? 3 : 2], 1, 300, nueva.bpm) ||
      !opcionalEntero(campos[compacta ? 4 : 3], 1, 100, nueva.spo2) ||
      (!compacta && !opcionalEntero(campos[12], 0, 255, nueva.satelites))) {
    error = "SECUENCIA O BIOMETRIA INVALIDA"; return Resultado::Error;
  }
  bool accNA = !strcmp(campos[4],"NA"), rollNA = !strcmp(campos[5],"NA"), pitchNA = !strcmp(campos[6],"NA");
  if (!compacta && !(accNA && rollNA && pitchNA)) {
    if (!numero(campos[4],0,32,n)) return Resultado::Error;
    nueva.aceleracion = (float)n;
    if (!numero(campos[5],-180,180,n)) return Resultado::Error;
    nueva.roll = (float)n;
    if (!numero(campos[6],-90,90,n)) return Resultado::Error;
    nueva.pitch = (float)n;
    nueva.mpuValido = true;
  }
  if (!bandera(campos[compacta ? 5 : 7], nueva.caida) ||
      (!compacta && !bandera(campos[8], nueva.buzzer)) ||
      !bandera(campos[compacta ? 6 : 9], nueva.gpsValido)) { error = "BANDERA INVALIDA"; return Resultado::Error; }
  if (compacta) nueva.buzzer = nueva.caida;
  if (!strcmp(evento,"SOS") && !nueva.caida) { error = "SOS REQUIERE ALARMA ACTIVA"; return Resultado::Error; }
  const char* lat = campos[compacta ? 7 : 10];
  const char* lon = campos[compacta ? 8 : 11];
  if (nueva.gpsValido) {
    if (!numero(lat,-90,90,nueva.latitud) || !numero(lon,-180,180,nueva.longitud)) {
      error = "COORDENADAS INVALIDAS"; return Resultado::Error;
    }
  } else if (strcmp(lat,"NA") || strcmp(lon,"NA")) {
    error = "GPS SIN FIX DEBE USAR NA"; return Resultado::Error;
  }
  salida = nueva;
  error = nullptr;
  return Resultado::Datos;
}

inline bool reciente(bool recibido, uint32_t ahora, uint32_t ultimo) {
  return recibido && (uint32_t)(ahora - ultimo) <= TIEMPO_SIN_DATOS;
}
} // namespace ProtocoloLoRa
