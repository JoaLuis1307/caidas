#pragma once
#include "ProtocoloLoRa.h"
#include "CalidadEnlace.h"

namespace PanelNodos {
struct Estado {
  ProtocoloLoRa::Lectura lectura;
  bool recibido = false, avisoSilencio = false;
  uint32_t ultimoPaquete = 0, paquetes = 0, duplicados = 0;
  uint32_t intervaloRecepcion = 0;
  uint32_t ultimaCancelacion = 0; // Hora local del ultimo evento CANCELADA.
  bool tieneUbicacion = false;
  bool auxilioManual = false;
  double ultimaLatitud = 0, ultimaLongitud = 0;
  int ultimoPulso = -1, ultimaSaturacion = -1;
  CalidadEnlace::Historial enlace;

  bool reciente(uint32_t ahora) const {
    return ProtocoloLoRa::reciente(recibido, ahora, ultimoPaquete);
  }
  void actualizar(const ProtocoloLoRa::Lectura& nueva, uint32_t ahora) {
    if (recibido) intervaloRecepcion = ahora - ultimoPaquete;
    enlace.registrar(ahora, nueva.rssi, nueva.snr);
    if (recibido && !strcmp(nueva.trama, lectura.trama)) duplicados++;
    lectura = nueva;
    // Un paquete sin biometria no borra las ultimas mediciones validas.
    if (nueva.bpm >= 0) ultimoPulso = nueva.bpm;
    if (nueva.spo2 >= 0) ultimaSaturacion = nueva.spo2;
    recibido = true; avisoSilencio = false; ultimoPaquete = ahora; paquetes++;
    if (!strcmp(nueva.evento, "CANCELADA")) ultimaCancelacion = ahora;
    if (!strcmp(nueva.evento, "SOS")) auxilioManual = true;
    else if (!nueva.caida || !strcmp(nueva.evento, "CAIDA")) auxilioManual = false;
    if (nueva.gpsValido) {
      tieneUbicacion = true;
      ultimaLatitud = nueva.latitud; ultimaLongitud = nueva.longitud;
    }
  }
};

// La cancelacion se mantiene visible 60 s aunque lleguen tramas DATA despues.
constexpr uint32_t VENTANA_CANCELACION = 60000;
constexpr size_t CAPACIDAD_AVISO = 256;

inline void resumen(const Estado& nodo, unsigned id, uint32_t ahora, char* salida, size_t capacidad) {
  bool cancelada = nodo.ultimaCancelacion &&
                   (uint32_t)(ahora - nodo.ultimaCancelacion) < VENTANA_CANCELACION;
  const bool conectado = nodo.reciente(ahora);
  const char* mensaje;
  // La lectura reciente determina ubicacion y vigencia, no el texto de estado.
  if (nodo.lectura.caida) {
    mensaje = nodo.auxilioManual
      ? "solicita rescate. Necesita auxilio."
      : "se ha detectado una posible caída. Necesita auxilio.";
    char posicion[112];
    if (conectado && nodo.lectura.gpsValido) {
      snprintf(posicion, sizeof(posicion), "Coordenadas: %.6f, %.6f.", nodo.lectura.latitud, nodo.lectura.longitud);
    } else if (nodo.tieneUbicacion) {
      snprintf(posicion, sizeof(posicion), "Últimas coordenadas conocidas: %.6f, %.6f.", nodo.ultimaLatitud, nodo.ultimaLongitud);
    } else {
      snprintf(posicion, sizeof(posicion), "Ubicación aún no disponible.");
    }
    snprintf(salida, capacidad, "Persona %u: %s %s", id, mensaje, posicion);
    return;
  } else if (cancelada) {
    mensaje = "la alarma fue cancelada.";
  } else {
    mensaje = "sin alertas.";
  }
  snprintf(salida,capacidad,"Persona %u: %s",id,mensaje);
}
} // namespace PanelNodos
