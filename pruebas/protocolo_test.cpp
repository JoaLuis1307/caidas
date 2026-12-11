#include "../firmware/Gateway_ESP8266_Diagnostico/ProtocoloLoRa.h"
#include "../firmware/Gateway_ESP8266_Diagnostico/EstadoNodos.h"
#include <cassert>
#include <iostream>
#include <string>

using namespace ProtocoloLoRa;
std::string envolver(const std::string& payload, const std::string& origen="2") {
  return "+RCV=" + origen + "," + std::to_string(payload.size()) + "," + payload + ",-70,9.5";
}

int main() {
  Lectura lectura;
  const char* error;
  const std::string valida="DATA;4294967295;75;98;1.00;0.00;-20.00;0;0;1;4.600000;-74.000000;8";
  assert(analizar(envolver(valida).c_str(),lectura,error)==Resultado::Datos);
  assert(lectura.secuencia==UINT32_MAX && lectura.bpm==75 && lectura.spo2==98);
  assert(lectura.mpuValido && lectura.gpsValido && lectura.snr==9.5f);
  std::cout << "OK: telemetria completa, GPS, SNR decimal y secuencia uint32 maxima\n";

  const std::string sinSensores="CAIDA;0;NA;NA;NA;NA;NA;1;1;0;NA;NA;NA";
  assert(analizar(envolver(sinSensores).c_str(),lectura,error)==Resultado::Datos);
  assert(lectura.caida && lectura.buzzer && lectura.bpm==-1 && !lectura.mpuValido && !lectura.gpsValido);
  std::cout << "OK: alerta sin sensores ni fix sigue siendo valida\n";

  const std::string invalidas[]={
    "DATA;4294967296;75;98;1;0;0;0;0;0;NA;NA;8",
    "DATA;-1;75;98;1;0;0;0;0;0;NA;NA;8",
    "DATA;abc;75;98;1;0;0;0;0;0;NA;NA;8",
    "DATA;1;texto;98;1;0;0;0;0;0;NA;NA;8",
    "DATA;1;75;999;1;0;0;0;0;0;NA;NA;8",
    "DATA;1;75;98;nan;0;0;0;0;0;NA;NA;8",
    "DATA;1;75;98;1;NA;0;0;0;0;NA;NA;8",
    "DATA;1;75;98;1;0;0;2;0;0;NA;NA;8",
    "DATA;1;75;98;1;0;0;0;0;1;NA;NA;8",
    "DATA;1;75;98;1;0;0;0;0;1;91;0;8",
    "DATA;1;75;98;1;0;0;0;0;0;4;-74;8",
    "DATA;1;75;98;1;0;0;0;0;0;NA;NA;",
    "INVALIDO",
    "OTRO;1;75;98;1;0;0;0;0;0;NA;NA;8",
    "DATA;1;75;98;1;0;0;0;0;0;NA;NA;8;EXTRA"
  };
  for (const auto& invalida:invalidas) {
    std::string anterior=lectura.trama;
    assert(analizar(envolver(invalida).c_str(),lectura,error)==Resultado::Error);
    assert(error && anterior==lectura.trama);
  }
  std::cout << "OK: 15 paquetes malformados rechazados sin modificar datos previos\n";
  assert(analizar(envolver(valida,"99").c_str(),lectura,error)==Resultado::Error);
  assert(analizar(("+RCV=2,1,"+valida+",-70,9").c_str(),lectura,error)==Resultado::Error);
  assert(analizar((envolver(valida)+",EXTRA").c_str(),lectura,error)==Resultado::Error);
  assert(analizar(("+RCV=2,241,"+std::string(241,'x')+",-70,9").c_str(),lectura,error)==Resultado::Error);
  assert(analizar("+RCV=",lectura,error)==Resultado::Error);
  std::cout << "OK: origen ajeno, longitud alterada, exceso de bytes y cabecera incompleta rechazados\n";

  std::string anterior=lectura.trama;
  assert(analizar(envolver("HOLA DESDE EL NODO 2").c_str(),lectura,error)==Resultado::Prueba);
  assert(lectura.origen==2);
  assert(analizar(envolver("HOLA DESDE EL NODO 99").c_str(),lectura,error)==Resultado::Error);
  assert(analizar(envolver("HOLA DESDE EL NODO 1","1").c_str(),lectura,error)==Resultado::Prueba);
  assert(lectura.origen==1);
  assert(analizar(envolver("HOLA DESDE EL NODO 2","1").c_str(),lectura,error)==Resultado::Error);
  std::cout << "OK: HOLA valido no sustituye medidas ni admite identidad diferente\n";
  assert(!reciente(false,100,100));
  assert(reciente(true,12100,100));
  assert(!reciente(true,12101,100));
  assert(reciente(true,15,UINT32_MAX-10));
  assert(!reciente(true,13000,UINT32_MAX-10));
  std::cout << "OK: vigencia a 12 s y desbordamiento de millis\n";
  for (const char* origen : {"1","2"}) {
    assert(analizar(envolver("V2;DATA;123;75;98;0;1;4.600000;-74.000000",origen).c_str(),lectura,error)==Resultado::Datos);
    assert(lectura.origen==(unsigned)(origen[0]-'0') && lectura.bpm==75 && lectura.gpsValido && !lectura.mpuValido);
    assert(analizar(envolver("V2;CAIDA;124;NA;NA;1;0;NA;NA",origen).c_str(),lectura,error)==Resultado::Datos);
    assert(lectura.caida && lectura.buzzer && !lectura.gpsValido);
  }
  const char* compactasMalas[]={
    "V2;DATA;123;75;999;0;0;NA;NA", "V2;DATA;123;75;98;2;0;NA;NA",
    "V2;DATA;123;75;98;0;1;NA;NA", "V2;DATA;123;75;98;0;0;4;-74",
    "V2;DATA;123;75;98;0;0;NA", "V2;DATA;123;75;98;0;0;NA;NA;EXTRA",
    "V3;DATA;123;75;98;0;0;NA;NA", "V2;DATA;4294967296;75;98;0;0;NA;NA"
  };
  for (const char* mala:compactasMalas) assert(analizar(envolver(mala).c_str(),lectura,error)==Resultado::Error);
  assert(analizar(envolver("V2;DATA;123;75;98;0;0;NA;NA","100").c_str(),lectura,error)==Resultado::Error);
  std::cout << "OK: tramas V2 de D1/D2, identidad HOLA y rechazo de compactas invalidas\n";

  for (unsigned id : {1u, 2u}) {
    PanelNodos::Estado persona;
    char aviso[PanelNodos::CAPACIDAD_AVISO];
    auto mensaje = [&](uint32_t ahora) {
      PanelNodos::resumen(persona, id, ahora, aviso, sizeof(aviso));
      std::string texto(aviso);
      assert(texto.rfind("Persona " + std::to_string(id) + ": ", 0) == 0);
      assert(texto.find("DATA") == std::string::npos && texto.find("LoRa") == std::string::npos);
      return texto;
    };
    assert(mensaje(1000).find("sin alertas") != std::string::npos);
    ProtocoloLoRa::Lectura dato;
    auto recibir = [&](const char* payload, uint32_t ahora) {
      assert(analizar(envolver(payload, std::to_string(id)).c_str(), dato, error) == Resultado::Datos);
      persona.actualizar(dato, ahora);
    };
    recibir("V2;DATA;1;75;98;0;0;NA;NA", 1000);
    std::string conectado = mensaje(1000);
    assert(conectado.find("sin alertas") != std::string::npos);
    // La disponibilidad de sensores no debe llenar el Messenger de avisos.
    recibir("V2;DATA;2;NA;NA;0;1;4.6;-74", 2000);
    assert(mensaje(2000) == conectado);
    assert(mensaje(14001) == conectado);
    recibir("V2;CAIDA;3;NA;NA;1;0;NA;NA", 15000);
    assert(mensaje(15000).find("posible caída. Necesita auxilio.") != std::string::npos);
    std::string alertaPersistente = mensaje(28001);
    assert(alertaPersistente.find("Necesita auxilio") != std::string::npos);
    assert(alertaPersistente.find("conexión") == std::string::npos);
    assert(alertaPersistente.size() < sizeof(aviso) - 1);
    recibir("V2;CANCELADA;4;NA;NA;0;0;NA;NA", 29000);
    assert(mensaje(29000).find("alarma fue cancelada") != std::string::npos);
    recibir("V2;DATA;5;75;98;0;0;NA;NA", 30000);
    assert(mensaje(30000).find("alarma fue cancelada") != std::string::npos);
    // Una caida nueva tiene prioridad sobre la cancelacion anterior.
    recibir("V2;CAIDA;6;NA;NA;1;0;NA;NA", 31000);
    assert(mensaje(31000).find("Necesita auxilio") != std::string::npos);
    assert(mensaje(31000).find("cancelada") == std::string::npos);
    recibir("V2;DATA;7;75;98;0;0;NA;NA", 89000);
    assert(mensaje(89000) == conectado);
    char corto[8];
    PanelNodos::resumen(persona, id, 89000, corto, sizeof(corto));
    assert(corto[sizeof(corto)-1] == '\0');
  }
  std::cout << "OK: avisos legibles, estado sin ruido de conexion y cancelacion persistente\n";

  for (unsigned id : {1u, 2u}) {
    PanelNodos::Estado persona;
    char aviso[PanelNodos::CAPACIDAD_AVISO];
    auto recibirSOS = [&](const char* payload, uint32_t ahora) {
      Lectura dato;
      assert(analizar(envolver(payload, std::to_string(id)).c_str(), dato, error) == Resultado::Datos);
      persona.actualizar(dato, ahora);
      PanelNodos::resumen(persona, id, ahora, aviso, sizeof(aviso));
      return std::string(aviso);
    };
    std::string pendiente = recibirSOS("V2;SOS;1;NA;NA;1;0;NA;NA", 1000);
    assert(persona.auxilioManual && pendiente.find("solicita rescate") != std::string::npos);
    assert(pendiente.find("posible caída") == std::string::npos);
    assert(pendiente.find("Ubicación aún no disponible") != std::string::npos);
    std::string posicion = recibirSOS("V2;SOS;2;NA;NA;1;1;-90;-180", 2000);
    assert(posicion.find("Coordenadas: -90.000000, -180.000000.") != std::string::npos);
    std::string ultima = recibirSOS("V2;SOS;3;NA;NA;1;0;NA;NA", 3000);
    assert(ultima.find("Últimas coordenadas conocidas") != std::string::npos);
    PanelNodos::resumen(persona, id, 15001, aviso, sizeof(aviso));
    assert(strstr(aviso,"solicita rescate") && !strstr(aviso,"dejó de responder"));
    assert(strstr(aviso,"-90.000000, -180.000000.") && strlen(aviso) < sizeof(aviso)-1);
    recibirSOS("V2;CANCELADA;4;NA;NA;0;0;NA;NA", 16000);
    assert(!persona.auxilioManual && strstr(aviso,"alarma fue cancelada"));
    recibirSOS("V2;CAIDA;5;NA;NA;1;0;NA;NA", 17000);
    assert(!persona.auxilioManual && strstr(aviso,"posible caída"));
    PanelNodos::resumen(persona, id, 29001, aviso, sizeof(aviso));
    assert(!strstr(aviso,"dejó de responder.") && strlen(aviso) < sizeof(aviso)-1);
  }
  assert(analizar(envolver("V2;SOS;1;NA;NA;0;0;NA;NA").c_str(),lectura,error)==Resultado::Error);
  assert(analizar(envolver("V2;SOS;1;NA;NA;1;1;91;0").c_str(),lectura,error)==Resultado::Error);
  std::cout << "OK: rescate manual, coordenadas actuales/anteriores y cancelacion sin aviso de desconexion\n";
}
