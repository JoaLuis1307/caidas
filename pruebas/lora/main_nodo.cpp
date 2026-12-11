#include <cassert>
#include <iostream>
#include "Arduino.h"
#include "EstadoNodo.h"
#include "LoRaNodo.h"
#include "ProtocoloLoRa.h"
#include "esp_random.h"

DatosNodo datosNodo;
uint32_t reloj = 0;
SerialMock Serial;
bool biometriaReciente() { return false; }
bool fixDisponible = false;
bool ubicacionGPSValida() { return fixDisponible; }
double latitudGPS() { return 4.6; }
double longitudGPS() { return -74; }

bool configurar(uint32_t baudModulo, uint32_t& intentos) {
  datosNodo = DatosNodo();
  reloj = 0;
  Serial.texto.str("");
  modemBaud = baudModulo;
  iniciarLoRa();
  for (intentos = 0; intentos < 2000 && !datosNodo.radio.loraDisponible; ++intentos) {
    reloj += 10;
    atenderLoRa();
  }
  return datosNodo.radio.loraDisponible;
}

int main() {
  uint32_t intentos = 0;
  assert(configurar(9600, intentos));
  assert(baudLoRaNodo() == 9600);
  assert(Serial.texto.str().find("LORA LISTO - UART 9600") != std::string::npos);
  std::cout << "OK: modulo a 9600 detectado desde firmware a 115200 (" << intentos << " ticks)\n";

  assert(configurar(115200, intentos));
  assert(baudLoRaNodo() == 115200);
  assert(Serial.texto.str().find("LOTA") == std::string::npos);
  assert(Serial.texto.str().find("LORA LISTO - UART 115200") != std::string::npos);
  std::cout << "OK: modulo a 115200 sin cambios (" << intentos << " ticks)\n";

  datosNodo = DatosNodo();
  datosNodo.radio.loraDisponible = true;
  for (unsigned i=0;i<CAPACIDAD_COLA;i++) encolarEvento("DATA",false);
  datosNodo.caidas.alertaActiva = true;
  datosNodo.caidas.auxilioManual = true;
  encolarEvento("SOS");
  assert(datosNodo.radio.cantidadLoRa == 1 && datosNodo.radio.colaLoRa[0].prioritario);
  auto decodificar = [&]() {
    const std::string payload = datosNodo.radio.colaLoRa[datosNodo.radio.cabezaLoRa].datos;
    const std::string trama = "+RCV=1,"+std::to_string(payload.size())+","+payload+",-70,9";
    ProtocoloLoRa::Lectura lectura;
    const char* error;
    assert(ProtocoloLoRa::analizar(trama.c_str(),lectura,error)==ProtocoloLoRa::Resultado::Datos);
    return lectura;
  };
  auto solicitud = decodificar();
  assert(!strcmp(solicitud.evento,"SOS") && solicitud.caida && !solicitud.gpsValido);
  quitarPrimeroLoRa();
  // La telemetria periodica conserva SOS aunque no se recibiera el primer aviso.
  encolarEvento("DATA");
  assert(!strcmp(decodificar().evento,"SOS"));
  quitarPrimeroLoRa(); fixDisponible = true;
  encolarEvento("GPS");
  auto posicion = decodificar();
  assert(!strcmp(posicion.evento,"SOS") && posicion.gpsValido);
  assert(fabs(posicion.latitud-4.6)<.000001 && posicion.longitud==-74);
  quitarPrimeroLoRa();
  datosNodo.caidas.alertaActiva = false;
  datosNodo.caidas.auxilioManual = false;
  encolarEvento("CANCELADA");
  assert(!strcmp(decodificar().evento,"CANCELADA") && !decodificar().caida);
  std::cout << "OK: SOS prioritario, aviso sin GPS, reenvio, coordenadas y cancelacion compatibles con gateway\n";

  // Se prueba el acceso real al UART: una alarma desplaza DATA y tambien espera
  // su propio sorteo. Un +OK tardio no se atribuye al siguiente paquete.
  datosNodo = DatosNodo();reloj=1000;
  datosNodo.radio.loraDisponible=true;
  datosNodo.radio.ultimoEnvioPeriodico=reloj;
  azarFijoLoRa=true;valorAzarLoRa=300;
  encolarEvento("DATA",false);atenderLoRa();
  assert(datosNodo.radio.intentosTX==0);
  reloj+=299;atenderLoRa();assert(datosNodo.radio.intentosTX==0);
  encolarEvento("CAIDA",false);atenderLoRa();
  reloj+=299;atenderLoRa();assert(datosNodo.radio.intentosTX==0);
  ++reloj;atenderLoRa();assert(datosNodo.radio.intentosTX==1);
  assert(strstr(datosNodo.radio.ultimaTramaTX,"CAIDA"));
  atenderLoRa();assert(datosNodo.radio.enviosOK==1);

  // El reintento vuelve a sortear la espera y respeta el backoff sin bloquear.
  encolarEvento("DATA",false);
  reloj=datosNodo.radio.proximoEnvioLoRa;atenderLoRa();
  reloj+=300;atenderLoRa();assert(datosNodo.radio.esperandoRadio);
  // Consumir la respuesta local simulada para probar despues un error explicito.
  limpiarSerialLoRa();
  resultadoRadio(false);
  assert(datosNodo.radio.proximoEnvioLoRa-reloj==1300);
  assert(!datosNodo.radio.colaLoRa[datosNodo.radio.cabezaLoRa].accesoProgramado);
  reloj=datosNodo.radio.proximoEnvioLoRa;atenderLoRa();
  const auto intentosAntes=datosNodo.radio.intentosTX;
  reloj+=299;atenderLoRa();assert(datosNodo.radio.intentosTX==intentosAntes);
  ++reloj;atenderLoRa();assert(datosNodo.radio.intentosTX==intentosAntes+1);
  atenderLoRa();

  // Periodos variables, reanudacion con desfase por ID y vuelta de millis.
  datosNodo=DatosNodo();datosNodo.radio.loraDisponible=true;
  reloj=10000;datosNodo.radio.ultimoEnvioPeriodico=reloj;
  reloj+=PERIODO_LORA-1;atenderLoRa();assert(!datosNodo.radio.cantidadLoRa);
  ++reloj;atenderLoRa();assert(datosNodo.radio.intervaloPeriodico==3300);
  assert(datosNodo.radio.cantidadLoRa==1);
  pausarTransmision();reloj=0xffffff00u;reanudarTransmision();
  assert(reloj-datosNodo.radio.ultimoEnvioPeriodico==PERIODO_LORA-(NODO_ID==2?1500:0));
  reloj+=NODO_ID==2?1500:0;atenderLoRa();
  auto inicio=datosNodo.radio.intentosTX;
  reloj+=299;atenderLoRa();assert(datosNodo.radio.intentosTX==inicio);
  ++reloj;atenderLoRa();assert(datosNodo.radio.intentosTX==inicio+1);
  std::cout << "OK: D" << NODO_ID << " espera de acceso, alarma prioritaria, backoff, desfase y millis\n";
  return 0;
}
