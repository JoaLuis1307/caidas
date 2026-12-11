#include "EstadoNodo.h"
#include "BiometriaNodo.h"
#include <math.h>
#include <string.h>
#include <stdio.h>
#include <Wire.h>
#include <MAX30105.h>
#include "spo2_algorithm.h"
namespace { MAX30105 sensor; }
bool biometriaReciente() {
  return datosNodo.biometria.maxDisponible && datosNodo.biometria.ultimaMuestraMAX != 0 && datosNodo.biometria.ultimaBiometria != 0 &&
    millis()-datosNodo.biometria.ultimaMuestraMAX <= EDAD_MAX_MUESTRA &&
    millis()-datosNodo.biometria.ultimaBiometria <= EDAD_MAX_BIOMETRIA;
}

void calcularBiometria() {

  datosNodo.biometria.bpmValido = 0;
  datosNodo.biometria.spo2Valido = 0;

  maxim_heart_rate_and_oxygen_saturation(
    datosNodo.biometria.irBuffer,
    NUM_MUESTRAS,
    datosNodo.biometria.redBuffer,
    &datosNodo.biometria.spo2,
    &datosNodo.biometria.spo2Valido,
    &datosNodo.biometria.bpm,
    &datosNodo.biometria.bpmValido
  );

  datosNodo.biometria.ultimaBiometria = millis();
  if (!datosNodo.monitor.diagnosticoDetallado) return;

  Serial.println("==========================");
  Serial.println("MAX30102");

  Serial.print("FRECUENCIA CARDIACA: ");

  if (datosNodo.biometria.bpmValido && datosNodo.biometria.bpm > 0) {

    Serial.print(datosNodo.biometria.bpm);
    Serial.println(" BPM");

  } else {

    Serial.println("NO VALIDO");
  }

  Serial.print("SPO2: ");

  if (datosNodo.biometria.spo2Valido && datosNodo.biometria.spo2 > 0 && datosNodo.biometria.spo2 <= 100) {

    Serial.print(datosNodo.biometria.spo2);
    Serial.println(" %");

  } else {

    Serial.println("NO VALIDO");
  }

  Serial.print("RED: ");
  Serial.println(datosNodo.biometria.red);

  Serial.print("IR: ");
  Serial.println(datosNodo.biometria.ir);

  Serial.println("==========================");
}

void leerMAX30102() {

  if (!datosNodo.biometria.maxDisponible) {
    return;
  }

  if (datosNodo.biometria.ultimaMuestraMAX && millis()-datosNodo.biometria.ultimaMuestraMAX > EDAD_MAX_MUESTRA) {
    datosNodo.biometria.indice = 0;
    datosNodo.biometria.bpmValido = 0;
    datosNodo.biometria.spo2Valido = 0;
  }
  if (datosNodo.biometria.ultimaBiometria && millis()-datosNodo.biometria.ultimaBiometria > EDAD_MAX_BIOMETRIA) {
    datosNodo.biometria.bpmValido = 0;
    datosNodo.biometria.spo2Valido = 0;
  }

  sensor.check();

  while (sensor.available()) {

    datosNodo.biometria.ultimaMuestraMAX = millis();

    datosNodo.biometria.red = sensor.getFIFORed();
    datosNodo.biometria.ir = sensor.getFIFOIR();

    sensor.nextSample();

    if (datosNodo.biometria.ir < UMBRAL_DEDO) {

      datosNodo.biometria.indice = 0;
      datosNodo.biometria.bpmValido = 0;
      datosNodo.biometria.spo2Valido = 0;

      if (datosNodo.monitor.diagnosticoDetallado && millis() - datosNodo.biometria.ultimoReporteMAX >= 1000) {

        datosNodo.biometria.ultimoReporteMAX = millis();

        Serial.println("MAX30102: SIN DEDO");
      }

      continue;
    }

    datosNodo.biometria.redBuffer[datosNodo.biometria.indice] = datosNodo.biometria.red;
    datosNodo.biometria.irBuffer[datosNodo.biometria.indice] = datosNodo.biometria.ir;

    datosNodo.biometria.indice++;

    if (datosNodo.biometria.indice >= NUM_MUESTRAS) {

      calcularBiometria();

      datosNodo.biometria.indice = 0;
    }
  }
}

void inicializarBiometria() {
  datosNodo.biometria.maxDisponible = sensor.begin(
    Wire,
    I2C_SPEED_FAST
  );

  if (datosNodo.biometria.maxDisponible) {

    sensor.setup(
      60,
      4,
      2,
      100,
      411,
      4096
    );

    sensor.clearFIFO();

    Serial.println("MAX30102 DETECTADO");

  } else {

    Serial.println("ERROR: MAX30102 NO DETECTADO");
  }


}
