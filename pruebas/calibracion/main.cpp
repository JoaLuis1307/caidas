#include "Arduino.h"
#include "Preferences.h"
#include "EstadoNodo.h"
#include "CalibracionNodo.h"
#include "CalibracionMAX.h"
#include "DetectorCaidas.h"
#include "MenuSerialNodo.h"
#include "PulsadoresNodo.h"
#include <cassert>
#include <cstring>
#include <iostream>

// Servicios ajenos al detector y al monitor serial.
inline unsigned eventos = 0;
inline unsigned solicitudesGPS = 0;
inline bool fixDisponible = true;
inline std::string ultimoEvento;
void encolarEvento(const char* evento, bool) { ++eventos; ultimoEvento = evento; }
bool ubicacionGPSValida() { return fixDisponible; }
void solicitarUbicacionGPS() { ++solicitudesGPS; }
bool biometriaReciente() { return false; }
uint32_t baudLoRaNodo() { return 115200; }
void reanudarTransmision() {}
void pausarTransmision() {}
void reiniciarConfiguracion(bool) {}
// El sensor real no existe en este banco: el nivel MAX se simula aceptado.
bool aplicarPerfilMAX(uint8_t, bool) { return true; }
double latitudGPS() { return 0; }
double longitudGPS() { return 0; }
bool satelitesGPSValidos() { return false; }
unsigned long numeroSatelitesGPS() { return 0; }
unsigned long caracteresGPS() { return 0; }
unsigned long sentenciasValidasGPS() { return 0; }
unsigned long sentenciasConFixGPS() { return 0; }
unsigned long checksumFallidoGPS() { return 0; }

void reposo() {
  datosNodo = DatosNodo{};
  datosNodo.monitor.panelAutomatico = false;
  datosNodo.movimiento.az = GRAVEDAD;
  datosNodo.caidas.refZ = GRAVEDAD;
  reloj = 10000;
}
void comando(const char* texto) {
  Serial.entrada = texto;
  while (Serial.available()) atenderMonitorNodo();
}
int main() {
  reposo();
  assert(iniciarCalibracionNodo() && perfilSensibilidadActual() == 1);
  comando("8\r\n");
  assert(perfilSensibilidadActual() == 2 && hayPerfil && perfilGuardado == 2);
  assert(aplicarPerfilSensibilidad(0, false));
  assert(iniciarCalibracionNodo() && perfilSensibilidadActual() == 2);
  comando("6"); assert(perfilSensibilidadActual() == 0 && perfilGuardado == 0);
  comando("7\n"); assert(perfilSensibilidadActual() == 1 && perfilGuardado == 1);
  comando("S");
  assert(Serial.salida.str().find("Sensibilidad de caidas: MEDIO") != std::string::npos);
  for (EstadoCaida estado : {POSIBLE_CAIDA, VERIFICANDO, ALERTA, REARMANDO}) {
    datosNodo.caidas.estado = estado;
    comando("8");
    assert(datosNodo.caidas.estado == estado && perfilSensibilidadActual() == 1 && perfilGuardado == 1);
  }
  reposo(); datosNodo.caidas.alertaActiva = true;
  comando("8"); assert(perfilSensibilidadActual() == 1);
  reposo();
  escrituraDisponible = false;
  comando("8"); assert(perfilSensibilidadActual() == 1 && perfilGuardado == 1);
  escrituraDisponible = true; memoriaDisponible = false;
  comando("8"); assert(perfilSensibilidadActual() == 1 && perfilGuardado == 1);
  assert(!iniciarCalibracionNodo() && perfilSensibilidadActual() == 1);
  memoriaDisponible = true; perfilGuardado = 255;
  assert(iniciarCalibracionNodo() && perfilSensibilidadActual() == 1);
  assert(!aplicarPerfilSensibilidad(255) && perfilSensibilidadActual() == 1);
  std::cout << "OK: serial, persistencia, memoria fallida y bloqueo durante eventos\n";

  // La misma aceleracion solo inicia caida libre con sensibilidad ALTA.
  reposo(); comando("7");
  datosNodo.movimiento.aceleracionG = 0.65f;
  detectarCaida(); assert(datosNodo.caidas.estado == NORMAL);
  comando("8"); detectarCaida(); assert(datosNodo.caidas.estado == POSIBLE_CAIDA);
  reloj += 900; datosNodo.movimiento.aceleracionG = 2.3f;
  detectarCaida(); assert(datosNodo.caidas.estado == VERIFICANDO);
  datosNodo.movimiento.aceleracionG = 0.8f;
  datosNodo.movimiento.velocidadAngular = 30;
  reloj += 10; detectarCaida();
  reloj += 449; detectarCaida(); assert(!datosNodo.caidas.alertaActiva);
  reloj += 1; detectarCaida(); assert(datosNodo.caidas.alertaActiva);
  std::cout << "OK: perfil ALTO modifica caida libre, impacto, ventana, reposo e inmovilidad\n";

  // Impacto sin caida libre, seguido de 30 grados de inclinacion y reposo.
  for (const char* perfil : {"7", "8"}) {
    reposo(); comando(perfil);
    datosNodo.movimiento.aceleracionG = 3.3f;
    detectarCaida(); assert(datosNodo.caidas.estado == VERIFICANDO);
    datosNodo.movimiento.aceleracionG = 1;
    datosNodo.movimiento.ay = GRAVEDAD * 0.5f;
    datosNodo.movimiento.az = GRAVEDAD * 0.8660254f;
    reloj += 10; detectarCaida();
    reloj += 600; detectarCaida();
    assert(datosNodo.caidas.alertaActiva == (*perfil == '8'));
  }
  reposo(); comando("6"); datosNodo.movimiento.aceleracionG = 3.3f;
  detectarCaida(); assert(datosNodo.caidas.estado == NORMAL);
  for (const char* perfil : {"7", "8"}) {
    reposo(); comando(perfil);
    datosNodo.movimiento.aceleracionG = 4;
    detectarCaida(); reloj += 3001;
    detectarCaida();
    assert(datosNodo.caidas.estado == (*perfil == '8' ? VERIFICANDO : NORMAL));
  }
  std::cout << "OK: impacto fuerte, inclinacion y ventana de confirmacion segun perfil\n";

  reposo(); fixDisponible = false;
  datosNodo.radio.transmisionHabilitada = false;
  inicializarPulsadores(); leerPulsadores();
  pinesPrueba[BOTON_GPS] = LOW;
  leerPulsadores(); reloj += 39; leerPulsadores();
  assert(!datosNodo.caidas.alertaActiva);
  reloj += 1; leerPulsadores();
  assert(datosNodo.caidas.alertaActiva && datosNodo.caidas.auxilioManual);
  assert(datosNodo.radio.transmisionHabilitada && ultimoEvento == "SOS" && solicitudesGPS == 1);
  assert(datosNodo.caidas.estadoBuzzer);
  unsigned antes = eventos;
  reloj += 100; leerPulsadores(); assert(eventos == antes); // Mantener pulsado no repite.
  pinesPrueba[BOTON_CANCEL] = LOW;
  leerPulsadores(); reloj += 40; leerPulsadores();
  assert(!datosNodo.caidas.alertaActiva && !datosNodo.caidas.auxilioManual);
  assert(!datosNodo.caidas.estadoBuzzer && ultimoEvento == "CANCELADA");
  reposo(); fixDisponible = true;
  comando("u"); assert(ultimoEvento == "SOS" && datosNodo.caidas.auxilioManual);
  comando("c"); assert(!datosNodo.caidas.auxilioManual);
  comando("t"); assert(ultimoEvento == "CAIDA" && !datosNodo.caidas.auxilioManual);
  std::cout << "OK: pulsador de auxilio, antirrebote, GPS pendiente, buzzer, cancelacion y comando u\n";

  // Niveles y limites del MAX30102 (en este banco el sensor no existe).
  reposo();
  assert(perfilMAXValido(0) && perfilMAXValido(2) && !perfilMAXValido(3));
  assert(strcmp(configuracionMAX(0).nombre, "SUAVE") == 0 && strcmp(configuracionMAX(2).nombre, "FUERTE") == 0);
  assert(!bpmDentroDeRango(0) && !bpmDentroDeRango(BPM_MIN_VALIDO - 1) && bpmDentroDeRango(BPM_MIN_VALIDO));
  assert(bpmDentroDeRango(BPM_MAX_VALIDO) && !bpmDentroDeRango(BPM_MAX_VALIDO + 1));
  assert(!spo2DentroDeRango(SPO2_MIN_VALIDO - 1) && spo2DentroDeRango(SPO2_MIN_VALIDO));
  assert(spo2DentroDeRango(SPO2_MAX_VALIDO) && !spo2DentroDeRango(SPO2_MAX_VALIDO + 1));
  fijarPerfilMAXActivo(2); assert(perfilMAXActivo() == 2);
  fijarPerfilMAXActivo(9); assert(perfilMAXActivo() == 2);
  assert(guardarPerfilMAX(0) && perfilMAXGuardado() == 0);
  assert(!guardarPerfilMAX(3));
  Serial.salida.str(""); Serial.salida.clear();
  comando("9");
  assert(Serial.salida.str().find("MAX30102 NO DETECTADO") != std::string::npos);
  Serial.salida.str(""); Serial.salida.clear();
  comando("s");
  assert(Serial.salida.str().find("MAX30102: NO DETECTADO") != std::string::npos);
  std::cout << "OK: niveles MAX30102, rangos BPM/SpO2 y aviso sin sensor\n";
}
