#include "EstadoNodo.h"
#include "MovimientoNodo.h"
#include "DetectorCaidas.h"
#include <math.h>
#include <string.h>
#include <stdio.h>
#include <Wire.h>
#include <Adafruit_MPU6050.h>
#include <Adafruit_Sensor.h>
namespace { Adafruit_MPU6050 mpu; }
bool calibrarMPU6050() {

  Serial.println("==========================");
  Serial.println("CALIBRANDO MPU6050");
  Serial.println("NO MOVER EL DISPOSITIVO");
  Serial.println("==========================");

  const int muestras = 300;

  float sumaGX = 0;
  float sumaGY = 0;
  float sumaGZ = 0;

  float sumaAX = 0;
  float sumaAY = 0;
  float sumaAZ = 0;

  float sumaMagnitud = 0;

  float minimoG = 100;
  float maximoG = 0;
  float maximoGiro = 0;

  sensors_event_t a, g, t;

  for (int i = 0; i < muestras; i++) {

    mpu.getEvent(&a, &g, &t);

    sumaGX += g.gyro.x;
    sumaGY += g.gyro.y;
    sumaGZ += g.gyro.z;

    sumaAX += a.acceleration.x;
    sumaAY += a.acceleration.y;
    sumaAZ += a.acceleration.z;

    float magnitud = sqrt(
      a.acceleration.x * a.acceleration.x +
      a.acceleration.y * a.acceleration.y +
      a.acceleration.z * a.acceleration.z
    );

    float giro = sqrt(
      g.gyro.x * g.gyro.x +
      g.gyro.y * g.gyro.y +
      g.gyro.z * g.gyro.z
    ) * RAD_TO_DEG;

    float valorG = magnitud / GRAVEDAD;

    sumaMagnitud += magnitud;

    minimoG = min(minimoG, valorG);
    maximoG = max(maximoG, valorG);

    maximoGiro = max(maximoGiro, giro);

    delay(10);
  }

  float promedio = sumaMagnitud / muestras;

  // Verificar que el sensor estuvo inmovil

  if (promedio < GRAVEDAD * 0.8 ||
      promedio > GRAVEDAD * 1.2 ||
      maximoG - minimoG > 0.15 ||
      maximoGiro > 20.0) {

    Serial.println("ERROR DE CALIBRACION");
    Serial.println("Mantenga el sensor inmovil");
    Serial.println("Reinicie el dispositivo");

    return false;
  }

  datosNodo.movimiento.offsetGX = sumaGX / muestras;
  datosNodo.movimiento.offsetGY = sumaGY / muestras;
  datosNodo.movimiento.offsetGZ = sumaGZ / muestras;

  datosNodo.movimiento.escalaAccel = GRAVEDAD / promedio;

  datosNodo.caidas.refX = sumaAX / muestras;
  datosNodo.caidas.refY = sumaAY / muestras;
  datosNodo.caidas.refZ = sumaAZ / muestras;

  Serial.println("CALIBRACION COMPLETADA");

  Serial.print("Factor acelerometro: ");
  Serial.println(datosNodo.movimiento.escalaAccel, 6);

  Serial.print("Offset GX: ");
  Serial.println(datosNodo.movimiento.offsetGX, 6);

  Serial.print("Offset GY: ");
  Serial.println(datosNodo.movimiento.offsetGY, 6);

  Serial.print("Offset GZ: ");
  Serial.println(datosNodo.movimiento.offsetGZ, 6);

  Serial.println("==========================");

  return true;
}

void leerMPU6050() {

  if (!datosNodo.movimiento.mpuDisponible) {
    return;
  }

  if (millis() - datosNodo.movimiento.ultimaLecturaMPU <
      INTERVALO_MPU) {

    return;
  }

  datosNodo.movimiento.ultimaLecturaMPU = millis();

  sensors_event_t a, g, t;

  mpu.getEvent(&a, &g, &t);

  // Acelerometro calibrado en m/s2

  datosNodo.movimiento.ax = a.acceleration.x * datosNodo.movimiento.escalaAccel;
  datosNodo.movimiento.ay = a.acceleration.y * datosNodo.movimiento.escalaAccel;
  datosNodo.movimiento.az = a.acceleration.z * datosNodo.movimiento.escalaAccel;

  // Giroscopio calibrado en grados/s

  datosNodo.movimiento.gx = (g.gyro.x - datosNodo.movimiento.offsetGX) * RAD_TO_DEG;
  datosNodo.movimiento.gy = (g.gyro.y - datosNodo.movimiento.offsetGY) * RAD_TO_DEG;
  datosNodo.movimiento.gz = (g.gyro.z - datosNodo.movimiento.offsetGZ) * RAD_TO_DEG;

  datosNodo.movimiento.temperatura = t.temperature;

  // Magnitud de aceleracion en unidades g

  datosNodo.movimiento.aceleracionG = sqrt(
    datosNodo.movimiento.ax * datosNodo.movimiento.ax +
    datosNodo.movimiento.ay * datosNodo.movimiento.ay +
    datosNodo.movimiento.az * datosNodo.movimiento.az
  ) / GRAVEDAD;

  // Magnitud de velocidad angular

  datosNodo.movimiento.velocidadAngular = sqrt(
    datosNodo.movimiento.gx * datosNodo.movimiento.gx +
    datosNodo.movimiento.gy * datosNodo.movimiento.gy +
    datosNodo.movimiento.gz * datosNodo.movimiento.gz
  );

  // Estimacion de inclinacion

  datosNodo.movimiento.roll = atan2(datosNodo.movimiento.ay, datosNodo.movimiento.az) * RAD_TO_DEG;

  datosNodo.movimiento.pitch = atan2(
    -datosNodo.movimiento.ax,
    sqrt(datosNodo.movimiento.ay * datosNodo.movimiento.ay + datosNodo.movimiento.az * datosNodo.movimiento.az)
  ) * RAD_TO_DEG;

  detectarCaida();

  // Reporte cada segundo

  if (datosNodo.monitor.diagnosticoDetallado && millis() - datosNodo.movimiento.ultimoReporteMPU >= 1000) {

    datosNodo.movimiento.ultimoReporteMPU = millis();

    Serial.println("==========================");
    Serial.println("MPU6050");

    Serial.print("AX: ");
    Serial.println(datosNodo.movimiento.ax, 2);

    Serial.print("AY: ");
    Serial.println(datosNodo.movimiento.ay, 2);

    Serial.print("AZ: ");
    Serial.println(datosNodo.movimiento.az, 2);

    Serial.print("ACELERACION TOTAL: ");
    Serial.print(datosNodo.movimiento.aceleracionG, 2);
    Serial.println(" g");

    Serial.print("GX: ");
    Serial.println(datosNodo.movimiento.gx, 2);

    Serial.print("GY: ");
    Serial.println(datosNodo.movimiento.gy, 2);

    Serial.print("GZ: ");
    Serial.println(datosNodo.movimiento.gz, 2);

    Serial.print("ROLL: ");
    Serial.println(datosNodo.movimiento.roll, 2);

    Serial.print("PITCH: ");
    Serial.println(datosNodo.movimiento.pitch, 2);

    Serial.print("TEMPERATURA MPU: ");
    Serial.println(datosNodo.movimiento.temperatura, 2);

    Serial.print("ESTADO: ");

    switch (datosNodo.caidas.estado) {

      case NORMAL:
        Serial.println("NORMAL");
        break;

      case POSIBLE_CAIDA:
        Serial.println("POSIBLE CAIDA");
        break;

      case VERIFICANDO:
        Serial.println("VERIFICANDO");
        break;

      case ALERTA:
        Serial.println("ALERTA DE CAIDA");
        break;

      case REARMANDO:
        Serial.println("REARMANDO");
        break;
    }

    Serial.println("==========================");
  }
}

void inicializarMovimiento() {
  datosNodo.movimiento.mpuDisponible = mpu.begin(0x68, &Wire);

  if (datosNodo.movimiento.mpuDisponible) {

    mpu.setAccelerometerRange(
      MPU6050_RANGE_16_G
    );

    mpu.setGyroRange(
      MPU6050_RANGE_500_DEG
    );

    mpu.setFilterBandwidth(
      MPU6050_BAND_44_HZ
    );

    Serial.println("MPU6050 DETECTADO");

    delay(500);

    datosNodo.movimiento.mpuDisponible = calibrarMPU6050();

  } else {

    Serial.println("ERROR: MPU6050 NO DETECTADO");
  }


}
