#include "EstadoNodo.h"
#include "MenuSerialNodo.h"
#include "BiometriaNodo.h"
#include "CalibracionMAX.h"
#include "GpsNodo.h"
#include "LoRaNodo.h"
#include "DetectorCaidas.h"
#include "CalibracionNodo.h"
#include <math.h>
#include <string.h>
#include <stdio.h>

void mostrarMenuNodo() {
  Serial.println(F("\n============= MENU NODO ESP32-C3 ============="));
  Serial.printf("IDENTIDAD: D%d | destino gateway=%d\n", NODO_ID, DESTINO_LORA);
  Serial.println(F("1/p Estado general   2 MAX30102: BPM / SpO2"));
  Serial.println(F("3 MPU6050            4 GPS: posicion / mapa"));
  Serial.println(F("5 LoRa / ultima TX   a Panel automatico ON/OFF"));
  Serial.println(F("e Reanudar LoRa      d Pausar nuevos envios"));
  Serial.println(F("r Reiniciar config AT (diagnostico)"));
  Serial.println(F("h Enviar HOLA        g Solicitar posicion GPS"));
  Serial.println(F("t Probar alarma      c Cancelar alarma"));
  Serial.println(F("u Solicitar auxilio y enviar ubicacion (igual que boton 2)"));
  Serial.println(F("6 Sensibilidad BAJA  7 MEDIA  8 ALTA (se guarda)"));
  Serial.println(F("9 MAX30102 SUAVE  0 NORMAL  f FUERTE (se guarda)"));
  Serial.println(F("s Consultar sensibilidad, umbrales de caida y limites MAX30102"));
  Serial.println(F("v Diagnostico        m/? Mostrar este menu"));
  Serial.println(F("Telemetria: base 3 s + espera aleatoria. Panel cada 3 s. Monitor: 115200."));
  Serial.println(F("=============================================="));
}

const char* nombreEstadoCaida() {
  switch (datosNodo.caidas.estado) {
    case NORMAL: return "NORMAL";
    case POSIBLE_CAIDA: return "POSIBLE CAIDA";
    case VERIFICANDO: return "VERIFICANDO";
    case ALERTA: return "ALERTA";
    case REARMANDO: return "REARMANDO";
  }
  return "DESCONOCIDO";
}

void mostrarMAXNodo() {
  Serial.print(F("MAX30102: "));
  if (!datosNodo.biometria.maxDisponible) { Serial.println(F("NO DETECTADO")); return; }
  const ConfigMAX30102& nivelMAX = configuracionMAX(perfilMAXActivo());
  bool muestras = datosNodo.biometria.ultimaMuestraMAX && millis()-datosNodo.biometria.ultimaMuestraMAX <= EDAD_MAX_MUESTRA;
  Serial.print(!muestras ? F("SIN MUESTRAS RECIENTES") :
    (datosNodo.biometria.ir < nivelMAX.umbralDedoIR ? F("SIN DEDO") : F("MUESTREANDO")));
  Serial.printf(" | nivel %s\n", nivelMAX.nombre);
  Serial.print(F("BPM: "));
  if (!biometriaReciente() || datosNodo.biometria.bpm <= 0) Serial.print(F("NA"));
  else {
    Serial.print(datosNodo.biometria.bpm);
    if (!bpmDentroDeRango(datosNodo.biometria.bpm)) Serial.print(F(" (FUERA DE RANGO)"));
  }
  Serial.print(F(" | SpO2: "));
  if (!biometriaReciente() || datosNodo.biometria.spo2 <= 0) Serial.print(F("NA"));
  else {
    Serial.print(datosNodo.biometria.spo2); Serial.print(F(" %"));
    if (!spo2DentroDeRango(datosNodo.biometria.spo2)) Serial.print(F(" (FUERA DE RANGO)"));
  }
  Serial.printf(" | IR=%lu RED=%lu | ventana=%d/%d\n", (unsigned long)datosNodo.biometria.ir, (unsigned long)datosNodo.biometria.red, datosNodo.biometria.indice, NUM_MUESTRAS);
  Serial.printf("Limites BPM %ld-%ld | SpO2 %ld-%ld %% | dedo IR >= %lu\n",
    (long)BPM_MIN_VALIDO, (long)BPM_MAX_VALIDO, (long)SPO2_MIN_VALIDO, (long)SPO2_MAX_VALIDO,
    (unsigned long)nivelMAX.umbralDedoIR);
  if (datosNodo.biometria.ultimaBiometria) Serial.printf("Ultimo calculo hace %lu ms\n", (unsigned long)(millis()-datosNodo.biometria.ultimaBiometria));
}

void mostrarMPUNodo() {
  if (!datosNodo.movimiento.mpuDisponible) { Serial.println(F("MPU6050: NO DISPONIBLE / CALIBRACION NO VALIDA")); return; }
  if (!datosNodo.movimiento.ultimaLecturaMPU || millis()-datosNodo.movimiento.ultimaLecturaMPU>500) { Serial.println(F("MPU6050: SIN LECTURA RECIENTE")); return; }
  Serial.printf("MPU6050 | acc=%.2f g | roll=%.2f | pitch=%.2f grados\n", datosNodo.movimiento.aceleracionG, datosNodo.movimiento.roll, datosNodo.movimiento.pitch);
  Serial.printf("Accel X/Y/Z: %.2f / %.2f / %.2f m/s2\n", datosNodo.movimiento.ax, datosNodo.movimiento.ay, datosNodo.movimiento.az);
  Serial.printf("Giro X/Y/Z: %.2f / %.2f / %.2f grados/s | temp=%.1f C\n", datosNodo.movimiento.gx, datosNodo.movimiento.gy, datosNodo.movimiento.gz, datosNodo.movimiento.temperatura);
  Serial.printf("Detector: %s | alarma=%s | buzzer=%s\n", nombreEstadoCaida(),
    datosNodo.caidas.alertaActiva ? "ACTIVA" : "NO", datosNodo.caidas.alertaActiva ? "ACTIVO" : "APAGADO");
  mostrarCalibracionNodo();
}

void mostrarGPSNodo() {
  bool fix = ubicacionGPSValida();
  Serial.printf("GPS: %s | solicitud=%s | bytes NMEA=%lu\n", fix ? "FIX RECIENTE" : "SIN FIX RECIENTE",
    datosNodo.gps.ubicacionSolicitada ? "PENDIENTE" : "NO", (unsigned long)caracteresGPS());
  Serial.printf("Frases NMEA validas=%lu | con fix=%lu | checksum fallido=%lu\n",
    sentenciasValidasGPS(), sentenciasConFixGPS(), checksumFallidoGPS());
  Serial.print(F("Satelites: "));
  if (satelitesGPSValidos()) Serial.println(numeroSatelitesGPS());
  else Serial.println(F("NA"));
  if (fix) {
    Serial.print(F("Latitud: ")); Serial.println(latitudGPS(),6);
    Serial.print(F("Longitud: ")); Serial.println(longitudGPS(),6);
    Serial.print(F("MAPA: https://www.google.com/maps?q=")); Serial.print(latitudGPS(),6);
    Serial.print(','); Serial.println(longitudGPS(),6);
  }
}

void mostrarLoRaNodo() {
  Serial.printf("LoRa: %s | envios: %s | UART: %lu | periodo: %lu ms\n",
    datosNodo.radio.loraDisponible ? "LISTO" : "CONFIGURANDO", datosNodo.radio.transmisionHabilitada ? "HABILITADOS" : "PAUSADOS",
    (unsigned long)baudLoRaNodo(), (unsigned long)PERIODO_LORA);
  Serial.printf("TX: %s | cola=%u/%u | intentos=%lu | OK locales=%lu | fallidos=%lu | descartados=%lu\n",
    datosNodo.radio.esperandoRadio ? "EN CURSO" : "EN ESPERA", datosNodo.radio.cantidadLoRa, CAPACIDAD_COLA,
    (unsigned long)datosNodo.radio.intentosTX, (unsigned long)datosNodo.radio.enviosOK, (unsigned long)datosNodo.radio.enviosFallidos, (unsigned long)datosNodo.radio.paquetesDescartados);
  Serial.print(F("Resultado: ")); Serial.println(datosNodo.radio.ultimoResultadoTX);
  if (datosNodo.radio.enviosOK) Serial.printf("Ultimo +OK hace %lu ms\n", (unsigned long)(millis()-datosNodo.radio.ultimoEnvioOK));
  if (datosNodo.radio.ultimaTramaTX[0]) { Serial.print(F("ULTIMA TRAMA TX: ")); Serial.println(datosNodo.radio.ultimaTramaTX); }
  Serial.println(F("+OK confirma el modulo local; compruebe RX OK en el gateway."));
}

void mostrarPanelNodo() {
  if (!Serial) return;
  Serial.println(F("\n--------------- NODO / MONITOR ---------------"));
  if (datosNodo.monitor.vistaPanel==2) mostrarMAXNodo();
  else if (datosNodo.monitor.vistaPanel==3) mostrarMPUNodo();
  else if (datosNodo.monitor.vistaPanel==4) mostrarGPSNodo();
  else if (datosNodo.monitor.vistaPanel==5) mostrarLoRaNodo();
  else {
    Serial.printf("LoRa: %s | envios: %s | base=3 s + espera aleatoria | cola=%u | TX OK local=%lu\n",
      datosNodo.radio.loraDisponible ? "LISTO" : "CONFIGURANDO", datosNodo.radio.transmisionHabilitada ? "ON" : "PAUSADOS",
      datosNodo.radio.cantidadLoRa, (unsigned long)datosNodo.radio.enviosOK);
    Serial.printf("Detector: %s | buzzer=%s\n", nombreEstadoCaida(), datosNodo.caidas.alertaActiva ? "ACTIVO" : "APAGADO");
    mostrarMAXNodo();
    if (datosNodo.movimiento.mpuDisponible) Serial.printf("MPU6050: %.2f g | roll=%.2f | pitch=%.2f\n", datosNodo.movimiento.aceleracionG, datosNodo.movimiento.roll, datosNodo.movimiento.pitch);
    else Serial.println(F("MPU6050: NO DISPONIBLE"));
    Serial.printf("GPS: %s | ultima TX: %s\n", ubicacionGPSValida() ? "FIX RECIENTE" : "SIN FIX", datosNodo.radio.ultimoResultadoTX);
  }
  Serial.println(F("m=menu | 1..5=vistas | a=automatico"));
}

void atenderMonitorNodo() {
  for (int i=0; i<16 && Serial.available(); ++i) {
    char c = Serial.read();
    if (c >= 'A' && c <= 'Z') c += 'a'-'A';
    if (c >= '1' && c <= '5') { datosNodo.monitor.vistaPanel=c-'0'; mostrarPanelNodo(); datosNodo.monitor.ultimoPanel=millis(); }
    else if (c >= '6' && c <= '8') {
      if (datosNodo.caidas.estado != NORMAL || datosNodo.caidas.alertaActiva) {
        Serial.println(F("Sensibilidad sin cambios: espere a que el detector este NORMAL"));
      } else if (aplicarPerfilSensibilidad(c-'6')) {
        mostrarCalibracionNodo();
      } else {
        Serial.println(F("ERROR: no se pudo guardar la sensibilidad; perfil sin cambios"));
      }
    }
    else if (c=='9' || c=='0' || c=='f') {
      uint8_t perfil = (c=='9') ? (uint8_t)PerfilMAX30102::SUAVE :
        (c=='0' ? (uint8_t)PerfilMAX30102::NORMAL : (uint8_t)PerfilMAX30102::FUERTE);
      if (!datosNodo.biometria.maxDisponible) Serial.println(F("MAX30102 NO DETECTADO: nivel sin cambios"));
      else if (!aplicarPerfilMAX(perfil)) Serial.println(F("ERROR: no se pudo guardar el nivel MAX30102; nivel sin cambios"));
    }
    else if (c=='s') { mostrarCalibracionNodo(); mostrarCalibracionMAX(); }
    else if (c=='m' || c=='?') mostrarMenuNodo();
    else if (c=='p') { datosNodo.monitor.vistaPanel=1; mostrarPanelNodo(); }
    else if (c=='a') { datosNodo.monitor.panelAutomatico=!datosNodo.monitor.panelAutomatico; Serial.println(datosNodo.monitor.panelAutomatico ? F("PANEL AUTOMATICO ON") : F("PANEL AUTOMATICO OFF")); }
    else if (c=='v') { datosNodo.monitor.diagnosticoDetallado=!datosNodo.monitor.diagnosticoDetallado; Serial.println(datosNodo.monitor.diagnosticoDetallado ? F("DIAGNOSTICO ON") : F("DIAGNOSTICO OFF")); }
    else if (c=='e') reanudarTransmision();
    else if (c=='d') pausarTransmision();
    else if (c=='r') { reiniciarConfiguracion(false); Serial.println(F("LORA: Reiniciando configuracion AT")); }
    else if (c=='h') {
      if (datosNodo.radio.transmisionHabilitada && datosNodo.radio.loraDisponible) encolarEvento("PRUEBA",false);
      else Serial.println(F("HOLA NO ENVIADO: espere LoRa LISTO y reanude con e"));
    }
    else if (c=='g') solicitarUbicacionGPS();
    else if (c=='u') activarAlerta(true);
    else if (c=='t') { Serial.println(F("PRUEBA MANUAL DE ALARMA")); activarAlerta(); }
    else if (c=='c') {
      if (datosNodo.caidas.estado==ALERTA || datosNodo.caidas.estado==POSIBLE_CAIDA || datosNodo.caidas.estado==VERIFICANDO) cancelarAlerta();
      else Serial.println(F("No hay alerta activa"));
    }
  }
  if (datosNodo.monitor.panelAutomatico && millis()-datosNodo.monitor.ultimoPanel >= INTERVALO_PANEL) { datosNodo.monitor.ultimoPanel=millis(); mostrarPanelNodo(); }
}
