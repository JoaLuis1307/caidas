#include "AplicacionNodo.h"
#include "EstadoNodo.h"
#include "BiometriaNodo.h"
#include "MovimientoNodo.h"
#include "DetectorCaidas.h"
#include "CalibracionNodo.h"
#include "GpsNodo.h"
#include "PulsadoresNodo.h"
#include "LoRaNodo.h"
#include "MenuSerialNodo.h"
#include <Wire.h>
#if !defined(ARDUINO_USB_CDC_ON_BOOT) || !ARDUINO_USB_CDC_ON_BOOT
#error "Habilite Tools > USB CDC On Boot > Enabled"
#endif
void inicializarNodo() {

  Serial.begin(115200);

  pinMode(BUZZER_PIN, OUTPUT);

  digitalWrite(BUZZER_PIN, LOW);

  inicializarPulsadores();

  pinMode(INT_MAX30102, INPUT_PULLUP);
  pinMode(INT_MPU6050, INPUT);

  delay(2000);

  Wire.begin(SDA_PIN, SCL_PIN);
  Wire.setClock(400000);

  Serial.println("==========================");
  Serial.println("SISTEMA DE MONITOREO");
  Serial.println("ESP32-C3 SUPER MINI");
  Serial.println("MAX30102 + MPU6050 + GPS NEO-7M");
  Serial.println("DETECCION DE CAIDAS");
  Serial.println("==========================");

  if (!iniciarCalibracionNodo()) {
    Serial.println("No se pudo leer la sensibilidad guardada; usando perfil MEDIO");
  }

  // Inicializar MPU6050

  inicializarMovimiento();

  // Inicializar MAX30102 despues de calibrar

  inicializarBiometria();

  Wire.setClock(400000);

  if (!datosNodo.movimiento.mpuDisponible) {

    Serial.println("ADVERTENCIA:");
    Serial.println("DETECCION DE CAIDAS DESHABILITADA");

  } else {

    Serial.println("DETECTOR DE CAIDAS ACTIVADO");
  }

  inicializarGPS();
  iniciarLoRa();
  mostrarMenuNodo();
  Serial.println("SISTEMA INICIADO");
  Serial.println("Enviar t por Serial para probar alarma");
}

void actualizarNodo() {

  leerGPS();

  leerPulsadores();

  controlarBuzzer();

  leerMPU6050();

  leerMAX30102();

  atenderLoRa();

  atenderMonitorNodo();

  delay(1);
}
