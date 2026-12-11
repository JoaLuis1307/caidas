#include "EstadoNodo.h"
#include "LoRaNodo.h"
#include "BiometriaNodo.h"
#include "GpsNodo.h"
#include <math.h>
#include <string.h>
#include <stdio.h>
#include <esp_random.h>
namespace { HardwareSerial LoRaSerial(1);
struct ParametroRadio { const char* consulta; const char* esperado; const char* escritura; };
const ParametroRadio parametrosRadio[] = {
  {nullptr, "+OK", "AT"},
  {nullptr, "+OK", "AT+MODE=0"},
  {"AT+ADDRESS?", "+ADDRESS=" TEXTO_LORA(NODO_ID), "AT+ADDRESS=" TEXTO_LORA(NODO_ID)},
  {"AT+NETWORKID?", "+NETWORK=6", "AT+NETWORKID=6"},
  {"AT+BAND?", "+BAND=433000000", "AT+BAND=433000000"},
  {"AT+PARAMETER?", "+PARAMETER=9,7,1,12", "AT+PARAMETER=9,7,1,12"},
  {"AT+CPIN?", "+CPIN=12345678", "AT+CPIN=12345678"},
  {nullptr, "+OK", "AT+CRFOP=0"}
};
const uint8_t TOTAL_PARAMETROS = sizeof(parametrosRadio)/sizeof(parametrosRadio[0]);
// El RYLR498 suele salir de fabrica a 9600. Se prueba el baud del proyecto y
// despues el valor por defecto; asi el enlace no depende de una configuracion previa.
const uint32_t BAUDIOS_LORA[] = {LORA_BAUD, 9600};
const uint8_t TOTAL_BAUDIOS = sizeof(BAUDIOS_LORA)/sizeof(BAUDIOS_LORA[0]);
uint8_t indiceBaudio = 0;
uint32_t baudioActivo = BAUDIOS_LORA[0];
}

uint32_t baudLoRaNodo() { return baudioActivo; }

uint32_t esperaAleatoriaLoRa(uint32_t maximo) {
  return esp_random() % (maximo + 1);
}

void limpiarSerialLoRa() {
  while (LoRaSerial.available()) (void)LoRaSerial.read();
}

void aplicarBaudioLoRa(uint8_t indice) {
  indiceBaudio = indice % TOTAL_BAUDIOS;
  baudioActivo = BAUDIOS_LORA[indiceBaudio];
  LoRaSerial.end();
  LoRaSerial.begin(baudioActivo, SERIAL_8N1, LORA_RX, LORA_TX);
  datosNodo.radio.indiceRadio = 0;
  datosNodo.radio.desbordeRadio = false;
  limpiarSerialLoRa();
}

void reiniciarConfiguracion(bool cambiarBaudio) {
  uint8_t pasoFallido = datosNodo.radio.pasoRadio;
  datosNodo.radio.loraDisponible = false;
  datosNodo.radio.esperaConfig = false;
  datosNodo.radio.pasoRadio = datosNodo.radio.faseRadio = 0;
  // Un AT sin respuesta (o con respuesta incoherente) indica baud incorrecto.
  if (cambiarBaudio && pasoFallido == 0 && TOTAL_BAUDIOS > 1) {
    aplicarBaudioLoRa(indiceBaudio + 1);
    Serial.printf("LORA: UART %lu, reintentando AT\n", (unsigned long)baudioActivo);
    datosNodo.radio.proximaConfig = millis() + 500;
  } else {
    datosNodo.radio.proximaConfig = millis() + 5000;
    Serial.println("LORA: recuperacion programada en 5 s");
  }
}

void responderConfiguracion(String respuesta) {
  if (!datosNodo.radio.esperaConfig) return;
  respuesta.trim();
  if (respuesta.startsWith("+ERR=")) {
    datosNodo.radio.esperaConfig = false;
    Serial.print("AT ERROR EN PASO: "); Serial.println(datosNodo.radio.pasoRadio);
    Serial.print("RADIO: "); Serial.println(respuesta);
    reiniciarConfiguracion();
    return;
  }
  respuesta.replace("+NETWORKID=", "+NETWORK=");
  const ParametroRadio &p = parametrosRadio[datosNodo.radio.pasoRadio];
  datosNodo.radio.esperaConfig = false;
  datosNodo.radio.proximaConfig = millis() + 100;
  if (datosNodo.radio.faseRadio == 1) {
    if (respuesta == "+OK") datosNodo.radio.faseRadio = 2;
    else reiniciarConfiguracion();
  } else if (respuesta.equalsIgnoreCase(p.esperado)) {
    datosNodo.radio.faseRadio = 0;
    if (++datosNodo.radio.pasoRadio == TOTAL_PARAMETROS) {
      datosNodo.radio.loraDisponible = true;
      // Separar inicialmente D1 y D2 medio periodo para reducir coincidencias.
      datosNodo.radio.ultimoEnvioPeriodico = millis() - PERIODO_LORA + (NODO_ID == 2 ? 1500 : 0);
      datosNodo.radio.intervaloPeriodico = PERIODO_LORA;
      Serial.printf("LORA LISTO - UART %lu - PARAMETROS VERIFICADOS\n", (unsigned long)baudioActivo);
      Serial.println(datosNodo.radio.transmisionHabilitada ? "RF HABILITADA" : "RF DESHABILITADA: envie e");
    }
  } else if (datosNodo.radio.faseRadio == 0 && p.consulta && respuesta.startsWith("+")) {
    datosNodo.radio.faseRadio = 1;
  } else {
    Serial.print("AT RESPUESTA INESPERADA EN PASO: "); Serial.println(datosNodo.radio.pasoRadio);
    reiniciarConfiguracion();
  }
}

void atenderConfiguracion() {
  if (datosNodo.radio.loraDisponible) return;
  uint32_t ahora = millis();
  if (datosNodo.radio.esperaConfig) {
    if (ahora - datosNodo.radio.inicioConfig >= 3000) {
      Serial.print("AT TIMEOUT EN PASO: "); Serial.println(datosNodo.radio.pasoRadio);
      reiniciarConfiguracion();
    }
    return;
  }
  if ((int32_t)(ahora - datosNodo.radio.proximaConfig) < 0) return;
  const ParametroRadio &p = parametrosRadio[datosNodo.radio.pasoRadio];
  const char* cmd = (datosNodo.radio.faseRadio == 1 || !p.consulta) ? p.escritura : p.consulta;
  // Descartar eco o respuesta tardia antes de enviar el siguiente comando.
  limpiarSerialLoRa();
  // No imprimir la clave de prueba en el monitor.
  if (datosNodo.monitor.diagnosticoDetallado) { Serial.print("AT >> "); Serial.println(strncmp(cmd,"AT+CPIN=",8)==0 ? "AT+CPIN=***" : cmd); }
  LoRaSerial.print(cmd); LoRaSerial.print("\r\n");
  datosNodo.radio.inicioConfig = millis();
  datosNodo.radio.esperaConfig = true;
}

void iniciarLoRa() {
  LoRaSerial.setRxBufferSize(512);
  LoRaSerial.setTxBufferSize(512);
  aplicarBaudioLoRa(0);
  datosNodo.radio.proximaConfig = millis() + 2500;
  Serial.printf("LORA UART1 %lu baudios; detectando velocidad del modulo\n", (unsigned long)baudioActivo);
}

void quitarPrimeroLoRa() {
  if (datosNodo.radio.cantidadLoRa) {
    datosNodo.radio.cabezaLoRa = (datosNodo.radio.cabezaLoRa + 1) % CAPACIDAD_COLA;
    datosNodo.radio.cantidadLoRa--;
  }
}

void quitarPosicionLoRa(uint8_t posicion) {
  // Nunca retirar el paquete cuyo comando AT aun espera respuesta.
  if (posicion >= datosNodo.radio.cantidadLoRa || (datosNodo.radio.esperandoRadio && posicion == 0)) return;
  for (uint8_t i=posicion; i+1<datosNodo.radio.cantidadLoRa; ++i)
    datosNodo.radio.colaLoRa[(datosNodo.radio.cabezaLoRa+i)%CAPACIDAD_COLA] = datosNodo.radio.colaLoRa[(datosNodo.radio.cabezaLoRa+i+1)%CAPACIDAD_COLA];
  datosNodo.radio.cantidadLoRa--;
}

void encolarEvento(const char* evento, bool incluirGPS) {
  if (!datosNodo.radio.transmisionHabilitada) return;
  // Mantener el origen manual en cada reenvio y en las capturas GPS posteriores.
  // Asi el gateway reconoce el SOS aunque se pierda el primer paquete.
  if (datosNodo.caidas.alertaActiva && datosNodo.caidas.auxilioManual && strcmp(evento,"PRUEBA")) evento = "SOS";
  // No acumular telemetria vieja durante una interrupcion; si guardar eventos.
  if (!datosNodo.radio.loraDisponible && !strcmp(evento,"DATA")) return;
  bool prioritario = !strcmp(evento,"CAIDA") || !strcmp(evento,"CANCELADA") || !strcmp(evento,"SOS");
  if (prioritario) {
    // Evitar que una captura GPS/DATA anterior revierta el estado de alarma remoto.
    for (int i=(int)datosNodo.radio.cantidadLoRa-1; i >= (datosNodo.radio.esperandoRadio ? 1 : 0); --i) {
      if (!datosNodo.radio.colaLoRa[(datosNodo.radio.cabezaLoRa+i)%CAPACIDAD_COLA].prioritario) {
        quitarPosicionLoRa((uint8_t)i);
        datosNodo.radio.paquetesDescartados++;
      }
    }
  }
  if (datosNodo.radio.cantidadLoRa == CAPACIDAD_COLA) {
    if (!prioritario) {
      datosNodo.radio.paquetesDescartados++;
      Serial.print("COLA LLENA, DESCARTADO: "); Serial.println(evento);
      return;
    }
    uint8_t libre = datosNodo.radio.esperandoRadio ? 1 : 0;
    for (uint8_t i=libre; i<datosNodo.radio.cantidadLoRa; ++i) {
      if (!datosNodo.radio.colaLoRa[(datosNodo.radio.cabezaLoRa+i)%CAPACIDAD_COLA].prioritario) { libre=i; break; }
    }
    quitarPosicionLoRa(libre);
    datosNodo.radio.paquetesDescartados++;
    Serial.println("COLA: retirado evento pendiente para conservar alarma/cancelacion");
  }
  char b[16]="NA", sp[16]="NA";
  char lat[24]="NA", lon[24]="NA", datos[200];
  if (biometriaReciente() && datosNodo.biometria.bpmValido && datosNodo.biometria.bpm > 0 && datosNodo.biometria.bpm <= 300) snprintf(b,sizeof(b),"%ld",(long)datosNodo.biometria.bpm);
  if (biometriaReciente() && datosNodo.biometria.spo2Valido && datosNodo.biometria.spo2 > 0 && datosNodo.biometria.spo2 <= 100) snprintf(sp,sizeof(sp),"%ld",(long)datosNodo.biometria.spo2);
  bool fix = incluirGPS && ubicacionGPSValida();
  if (fix) {
    snprintf(lat,sizeof(lat),"%.6f",latitudGPS());
    snprintf(lon,sizeof(lon),"%.6f",longitudGPS());
  }
  int n=snprintf(datos,sizeof(datos),"V2;%s;%lu;%s;%s;%d;%d;%s;%s",
    evento,(unsigned long)++datosNodo.radio.secuencia,b,sp,datosNodo.caidas.alertaActiva?1:0,fix?1:0,lat,lon);
  if (!strcmp(evento,"PRUEBA")) n=snprintf(datos,sizeof(datos),"HOLA DESDE EL NODO %d",NODO_ID);
  if (n<=0 || n >= (int)sizeof(datos) || n>240) { Serial.println("ERROR: PAYLOAD INVALIDO"); return; }
  uint8_t posicion = datosNodo.radio.cantidadLoRa;
  if (prioritario) {
    // FIFO entre alarmas; antes de GPS/telemetria, despues de lo ya transmitido.
    posicion = datosNodo.radio.esperandoRadio ? 1 : 0;
    while (posicion<datosNodo.radio.cantidadLoRa && datosNodo.radio.colaLoRa[(datosNodo.radio.cabezaLoRa+posicion)%CAPACIDAD_COLA].prioritario) posicion++;
    for (uint8_t i=datosNodo.radio.cantidadLoRa; i>posicion; --i)
      datosNodo.radio.colaLoRa[(datosNodo.radio.cabezaLoRa+i)%CAPACIDAD_COLA] = datosNodo.radio.colaLoRa[(datosNodo.radio.cabezaLoRa+i-1)%CAPACIDAD_COLA];
  }
  uint8_t pos=(datosNodo.radio.cabezaLoRa+posicion)%CAPACIDAD_COLA;
  memcpy(datosNodo.radio.colaLoRa[pos].datos,datos,n+1);
  datosNodo.radio.colaLoRa[pos].intentos=0;
  datosNodo.radio.colaLoRa[pos].prioritario=prioritario;
  datosNodo.radio.colaLoRa[pos].accesoProgramado=false;
  datosNodo.radio.cantidadLoRa++;
}

void resultadoRadio(bool ok) {
  if (!datosNodo.radio.esperandoRadio) return;
  datosNodo.radio.esperandoRadio = false;
  if (!datosNodo.radio.cantidadLoRa) return;
  if (ok) {
    datosNodo.radio.enviosOK++;
    datosNodo.radio.ultimoEnvioOK=millis();
    strcpy(datosNodo.radio.ultimoResultadoTX,"+OK DEL MODULO LOCAL");
    Serial.printf("TX OK LOCAL | total=%lu | sin confirmacion remota\n", (unsigned long)datosNodo.radio.enviosOK);
    quitarPrimeroLoRa();
  } else if (!datosNodo.radio.transmisionHabilitada || datosNodo.radio.colaLoRa[datosNodo.radio.cabezaLoRa].intentos >= 3) {
    datosNodo.radio.enviosFallidos++;
    strcpy(datosNodo.radio.ultimoResultadoTX,"FALLIDO / DESCARTADO");
    Serial.print("LORA ENVIO FALLIDO: "); Serial.println(datosNodo.radio.colaLoRa[datosNodo.radio.cabezaLoRa].datos);
    quitarPrimeroLoRa();
  } else strcpy(datosNodo.radio.ultimoResultadoTX,"ERROR: REINTENTO PENDIENTE");
  // +OK confirma solo el modulo local; un error local usa backoff variable.
  // Cada reintento vuelve a sortear el acceso para no repetir el mismo choque.
  if (!ok && datosNodo.radio.cantidadLoRa)
    datosNodo.radio.colaLoRa[datosNodo.radio.cabezaLoRa].accesoProgramado=false;
  datosNodo.radio.proximoEnvioLoRa = millis() + (ok ? 500 : 1000 + esperaAleatoriaLoRa(1000));
}

void atenderLoRa() {
  for (int i=0; i<256 && LoRaSerial.available(); i++) {
    char c = (char)LoRaSerial.read();
    if (c == '\n') {
      datosNodo.radio.lineaRadio[datosNodo.radio.indiceRadio] = 0;
      if (!datosNodo.radio.desbordeRadio && datosNodo.radio.indiceRadio) {
        String respuesta(datosNodo.radio.lineaRadio); respuesta.trim();
        if (respuesta == "+READY") {
          // Aviso de arranque del modulo: no descarta toda la configuracion.
          if (datosNodo.radio.loraDisponible) {
            resultadoRadio(false);
            reiniciarConfiguracion(false);
          } else if (datosNodo.radio.esperaConfig) {
            datosNodo.radio.esperaConfig = false;
            datosNodo.radio.proximaConfig = millis() + 200;
            if (datosNodo.monitor.diagnosticoDetallado) Serial.println("RADIO: +READY, reintentando paso");
          }
        } else if (respuesta.startsWith("+RCV=")) {
          // No se requiere recepcion de datos en este nodo transmisor.
        } else if (respuesta.startsWith("+")) {
          if (datosNodo.monitor.diagnosticoDetallado && !respuesta.startsWith("+CPIN=")) { Serial.print("RADIO: "); Serial.println(respuesta); }
          if (!datosNodo.radio.loraDisponible) responderConfiguracion(respuesta);
          else if (respuesta == "+OK") resultadoRadio(true);
          else if (respuesta.startsWith("+ERR=")) resultadoRadio(false);
        }
      }
      datosNodo.radio.indiceRadio = 0; datosNodo.radio.desbordeRadio = false;
    } else if (c != '\r') {
      if (datosNodo.radio.indiceRadio < sizeof(datosNodo.radio.lineaRadio)-1) datosNodo.radio.lineaRadio[datosNodo.radio.indiceRadio++] = c;
      else datosNodo.radio.desbordeRadio = true;
    }
  }
  if (!datosNodo.radio.loraDisponible) { atenderConfiguracion(); return; }
  uint32_t ahora = millis();
  if (datosNodo.radio.esperandoRadio && ahora - datosNodo.radio.inicioEnvioLoRa >= 4000) {
    Serial.println("LORA: TIMEOUT RESPUESTA AT"); resultadoRadio(false);
    reiniciarConfiguracion(); return;
  }
  if (!datosNodo.radio.transmisionHabilitada) return;
  if (ahora - datosNodo.radio.ultimoEnvioPeriodico >= datosNodo.radio.intervaloPeriodico) {
    datosNodo.radio.ultimoEnvioPeriodico = ahora;
    datosNodo.radio.intervaloPeriodico = PERIODO_LORA + esperaAleatoriaLoRa(VARIACION_PERIODO_LORA);
    // No llenar la cola con telemetria si hay eventos esperando.
    if (datosNodo.radio.cantidadLoRa == 0) encolarEvento("DATA");
  }
  if (datosNodo.radio.esperandoRadio || !datosNodo.radio.cantidadLoRa || (int32_t)(ahora-datosNodo.radio.proximoEnvioLoRa)<0) return;
  PaqueteLoRa &p = datosNodo.radio.colaLoRa[datosNodo.radio.cabezaLoRa];
  // Desfase inicial + variacion continua: dos relojes independientes no quedan
  // transmitiendo siempre a la vez. Tambien se aplica a alarmas simultaneas.
  if (!p.accesoProgramado) {
    p.accesoDesde = ahora + esperaAleatoriaLoRa(ESPERA_ACCESO_LORA);
    p.accesoProgramado = true;
  }
  if ((int32_t)(ahora-p.accesoDesde)<0) return;
  char cmd[240];
  int n = snprintf(cmd,sizeof(cmd),"AT+SEND=%d,%u,%s\r\n",DESTINO_LORA,(unsigned)strlen(p.datos),p.datos);
  if (n <= 0 || n >= (int)sizeof(cmd)) { quitarPrimeroLoRa(); return; }
  // Como en el codigo original: entregar el comando completo al UART.
  // No esperar la respuesta RF aqui. TX buffer de 512 bytes.
  p.intentos++;
  datosNodo.radio.esperandoRadio = true; datosNodo.radio.inicioEnvioLoRa = ahora;
  datosNodo.radio.intentosTX++;
  strcpy(datosNodo.radio.ultimaTramaTX,p.datos);
  strcpy(datosNodo.radio.ultimoResultadoTX,"ESPERANDO RESPUESTA AT");
  Serial.printf("TX LoRa | intento=%u | bytes=%u | cola=%u\n", p.intentos, (unsigned)strlen(p.datos), datosNodo.radio.cantidadLoRa);
  if (datosNodo.monitor.diagnosticoDetallado) { Serial.print("AT TX >> "); Serial.print(cmd); }
  size_t escritos = LoRaSerial.write((const uint8_t*)cmd, n);
  if (escritos != (size_t)n) {
    Serial.println("ERROR: ESCRITURA UART INCOMPLETA");
    resultadoRadio(false); reiniciarConfiguracion();
  }
}

void pausarTransmision() {
  datosNodo.radio.transmisionHabilitada = false;
  // Conservar el paquete en vuelo hasta su +OK/error. Nunca atribuir su respuesta a otro.
  if (datosNodo.radio.esperandoRadio && datosNodo.radio.cantidadLoRa) datosNodo.radio.cantidadLoRa = 1;
  else { datosNodo.radio.cantidadLoRa = 0; datosNodo.radio.cabezaLoRa = 0; }
  Serial.println(F("NUEVOS ENVIOS PAUSADOS; se termina el comando ya iniciado"));
}

void reanudarTransmision() {
  if (!datosNodo.radio.transmisionHabilitada) {
    datosNodo.radio.transmisionHabilitada = true;
    datosNodo.radio.intervaloPeriodico = PERIODO_LORA;
    datosNodo.radio.ultimoEnvioPeriodico = millis()-PERIODO_LORA+(NODO_ID==2?1500:0);
    datosNodo.radio.proximoEnvioLoRa = millis();
    if (datosNodo.caidas.alertaActiva) encolarEvento("CAIDA");
  }
  Serial.println(datosNodo.radio.loraDisponible ? F("ENVIOS LoRa HABILITADOS: BASE 3 s + ESPERA ALEATORIA") : F("ENVIOS HABILITADOS: ESPERANDO CONFIGURACION LoRa"));
}
