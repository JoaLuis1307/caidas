#include "EstadoNodo.h"
#include "DetectorCaidas.h"
#include "CalibracionNodo.h"
#include "LoRaNodo.h"
#include "GpsNodo.h"
#include <math.h>
#include <string.h>
#include <stdio.h>

void activarAlerta(bool auxilioManual) {

  datosNodo.caidas.auxilioManual = auxilioManual;
  // Una solicitud explicita de rescate reactiva los envios pausados para diagnostico.
  if (auxilioManual) datosNodo.radio.transmisionHabilitada = true;
  datosNodo.caidas.alertaActiva = true;
  datosNodo.caidas.estado = ALERTA;

  datosNodo.caidas.estadoBuzzer = true;

  digitalWrite(BUZZER_PIN, HIGH);

  datosNodo.caidas.ultimoBuzzer = millis();

  Serial.println();
  Serial.println("!!!!!!!!!!!!!!!!!!!!!!!!!!");
  Serial.println(auxilioManual ? "SOLICITO RESCATE: NECESITO AUXILIO" : "POSIBLE CAIDA DETECTADA");
  Serial.println("BUZZER ACTIVADO");
  Serial.println("Presione boton 1 para cancelar");
  Serial.println("!!!!!!!!!!!!!!!!!!!!!!!!!!");

  encolarEvento(auxilioManual ? "SOS" : "CAIDA");

  // Refuerzo para rescate: si no hay fix en este instante, seguir buscando
  // y enviar la ubicacion en cuanto el GPS la consiga.
  if (!ubicacionGPSValida()) solicitarUbicacionGPS();
}

void cancelarAlerta() {

  datosNodo.caidas.alertaActiva = false;
  datosNodo.caidas.auxilioManual = false;
  datosNodo.caidas.estadoBuzzer = false;

  digitalWrite(BUZZER_PIN, LOW);

  datosNodo.caidas.estado = REARMANDO;
  datosNodo.caidas.tiempoEstado = millis();

  datosNodo.caidas.inicioReposo = 0;
  datosNodo.caidas.huboCaidaLibre = false;

  Serial.println("==========================");
  Serial.println("ALERTA CANCELADA");
  Serial.println("BUZZER APAGADO");
  Serial.println("REARMANDO SISTEMA");
  Serial.println("==========================");
  encolarEvento("CANCELADA");
}

void controlarBuzzer() {

  if (!datosNodo.caidas.alertaActiva) {
    return;
  }

  if (millis() - datosNodo.caidas.ultimoBuzzer >= INTERVALO_BUZZER) {

    datosNodo.caidas.ultimoBuzzer = millis();

    datosNodo.caidas.estadoBuzzer = !datosNodo.caidas.estadoBuzzer;

    digitalWrite(BUZZER_PIN, datosNodo.caidas.estadoBuzzer);
  }
}

float calcularOrientacion() {

  float producto = datosNodo.movimiento.ax * datosNodo.caidas.refX +
                   datosNodo.movimiento.ay * datosNodo.caidas.refY +
                   datosNodo.movimiento.az * datosNodo.caidas.refZ;

  float normaActual = sqrt(
    datosNodo.movimiento.ax * datosNodo.movimiento.ax + datosNodo.movimiento.ay * datosNodo.movimiento.ay + datosNodo.movimiento.az * datosNodo.movimiento.az
  );

  float normaReferencia = sqrt(
    datosNodo.caidas.refX * datosNodo.caidas.refX +
    datosNodo.caidas.refY * datosNodo.caidas.refY +
    datosNodo.caidas.refZ * datosNodo.caidas.refZ
  );

  float denominador = normaActual *
                      normaReferencia;

  if (denominador < 0.001) {
    return 0;
  }

  float coseno = producto / denominador;

  coseno = constrain(coseno, -1.0f, 1.0f);

  return acos(coseno) * RAD_TO_DEG;
}

void registrarImpacto() {

  datosNodo.caidas.estado = VERIFICANDO;
  datosNodo.caidas.tiempoEstado = millis();
  datosNodo.caidas.inicioReposo = 0;

  Serial.print("IMPACTO DETECTADO: ");
  Serial.print(datosNodo.movimiento.aceleracionG, 2);
  Serial.println(" g");
}

void detectarCaida() {

  uint32_t ahora = millis();

  bool enReposo = (
    datosNodo.movimiento.aceleracionG >= umbralesCaida.reposoMin &&
    datosNodo.movimiento.aceleracionG <= umbralesCaida.reposoMax &&
    datosNodo.movimiento.velocidadAngular < umbralesCaida.giroReposo
  );

  switch (datosNodo.caidas.estado) {

    // --------------------------------------
    // ESTADO 1: MONITOREO NORMAL
    // --------------------------------------

    case NORMAL:

      if (datosNodo.movimiento.aceleracionG < umbralesCaida.caidaLibre) {

        datosNodo.caidas.estado = POSIBLE_CAIDA;
        datosNodo.caidas.tiempoEstado = ahora;

        datosNodo.caidas.huboCaidaLibre = true;

        Serial.println("POSIBLE CAIDA LIBRE");

      } else if (
        datosNodo.movimiento.aceleracionG >= umbralesCaida.impactoFuerte
      ) {

        datosNodo.caidas.huboCaidaLibre = false;

        registrarImpacto();

      } else if (enReposo) {

        // Actualizar orientacion de referencia

        datosNodo.caidas.refX = 0.95 * datosNodo.caidas.refX + 0.05 * datosNodo.movimiento.ax;
        datosNodo.caidas.refY = 0.95 * datosNodo.caidas.refY + 0.05 * datosNodo.movimiento.ay;
        datosNodo.caidas.refZ = 0.95 * datosNodo.caidas.refZ + 0.05 * datosNodo.movimiento.az;
      }

      break;

    // --------------------------------------
    // ESTADO 2: ESPERAR IMPACTO
    // --------------------------------------

    case POSIBLE_CAIDA:

      if (ahora - datosNodo.caidas.tiempoEstado > umbralesCaida.ventanaImpacto) {

        datosNodo.caidas.estado = NORMAL;
        datosNodo.caidas.huboCaidaLibre = false;

        Serial.println("CAIDA LIBRE DESCARTADA");

      } else if (
        datosNodo.movimiento.aceleracionG >= umbralesCaida.impacto
      ) {

        registrarImpacto();
      }

      break;

    // --------------------------------------
    // ESTADO 3: VERIFICAR CAIDA
    // --------------------------------------

    case VERIFICANDO:

      if (enReposo) {

        datosNodo.caidas.cambioOrientacion = calcularOrientacion();

        if (datosNodo.caidas.inicioReposo == 0) {
          datosNodo.caidas.inicioReposo = ahora;
        }

        if (ahora - datosNodo.caidas.inicioReposo >=
            umbralesCaida.tiempoInmovilidad) {

          // Caida libre + impacto + reposo
          // o impacto fuerte + inclinacion + reposo

          if (datosNodo.caidas.huboCaidaLibre ||
              datosNodo.caidas.cambioOrientacion >=
              umbralesCaida.inclinacion) {

            Serial.print("CAMBIO DE ORIENTACION: ");
            Serial.println(datosNodo.caidas.cambioOrientacion, 2);

            activarAlerta();
          }
        }

      } else {

        datosNodo.caidas.inicioReposo = 0;
      }

      if (datosNodo.caidas.estado == VERIFICANDO &&
          ahora - datosNodo.caidas.tiempoEstado >
          umbralesCaida.ventanaConfirmacion) {

        datosNodo.caidas.estado = NORMAL;
        datosNodo.caidas.inicioReposo = 0;
        datosNodo.caidas.huboCaidaLibre = false;

        Serial.println("POSIBLE CAIDA DESCARTADA");
      }

      break;

    // --------------------------------------
    // ESTADO 4: ALERTA ACTIVA
    // --------------------------------------

    case ALERTA:

      // Permanece activa hasta presionar
      // el pulsador de cancelacion.

      break;

    // --------------------------------------
    // ESTADO 5: REARME
    // --------------------------------------

    case REARMANDO:

      if (ahora - datosNodo.caidas.tiempoEstado >= TIEMPO_REARME &&
          enReposo) {

        datosNodo.caidas.refX = datosNodo.movimiento.ax;
        datosNodo.caidas.refY = datosNodo.movimiento.ay;
        datosNodo.caidas.refZ = datosNodo.movimiento.az;

        datosNodo.caidas.estado = NORMAL;

        Serial.println("SISTEMA REARMADO");
      }

      break;
  }
}
