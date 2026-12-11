#include "EstadoNodo.h"
#include "PulsadoresNodo.h"
#include "DetectorCaidas.h"
#include "GpsNodo.h"
#include <math.h>
#include <string.h>
#include <stdio.h>
namespace {
struct Pulsador { uint8_t pin; bool anterior; bool estable; uint32_t cambio; };
Pulsador botonCancelar={BOTON_CANCEL,HIGH,HIGH,0};
Pulsador botonGPS={BOTON_GPS,HIGH,HIGH,0};
bool pulsacionDetectada(Pulsador &boton) {

  bool lectura = digitalRead(boton.pin);

  if (lectura != boton.anterior) {

    boton.anterior = lectura;
    boton.cambio = millis();
  }

  if (millis() - boton.cambio >= 40) {

    if (lectura != boton.estable) {

      boton.estable = lectura;

      if (lectura == LOW) {
        return true;
      }
    }
  }

  return false;
}
}

void leerPulsadores() {

  // Boton 1: cancelar alerta

  if (pulsacionDetectada(botonCancelar)) {

    if (datosNodo.caidas.estado == ALERTA ||
        datosNodo.caidas.estado == POSIBLE_CAIDA ||
        datosNodo.caidas.estado == VERIFICANDO) {

      cancelarAlerta();

    } else {

      Serial.println("No hay alerta activa");
    }
  }

  // Boton 2: solicitar auxilio inmediatamente, con ubicacion si esta disponible.

  if (pulsacionDetectada(botonGPS)) {

    activarAlerta(true);
  }
}

void inicializarPulsadores(){pinMode(BOTON_CANCEL,INPUT_PULLUP);pinMode(BOTON_GPS,INPUT_PULLUP);}
