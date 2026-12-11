# Guía del nodo ESP32-C3 y gateway ESP8266

Guía de instalación, conexiones, menús, protocolo LoRa y configuración de Arduino Cloud para el código de este proyecto.

**Funcionamiento actual:** cada nodo mide los sensores y programa una trama LoRa cada **3 segundos**. El gateway valida la trama, muestra los datos y prepara **13 variables nuevas y 7 antiguas** para publicarlas por Wi-Fi en Arduino Cloud.

## Contenido

- [1. Arquitectura y archivos](#1-arquitectura-y-archivos)
- [2. Componentes y conexiones](#2-componentes-y-conexiones)
- [3. Instalar y cargar el nodo](#3-instalar-y-cargar-el-nodo)
- [4. Instalar y cargar el gateway](#4-instalar-y-cargar-el-gateway)
- [5. Configuración LoRa](#5-configuración-lora)
- [6. Menús del monitor serial](#6-menús-del-monitor-serial)
- [7. Trama enviada y variables recibidas](#7-trama-enviada-y-variables-recibidas)
- [8. Crear el Thing en Arduino Cloud](#8-crear-el-thing-en-arduino-cloud)
- [9. Variables de Arduino Cloud](#9-variables-de-arduino-cloud)
- [10. Crear el dashboard](#10-crear-el-dashboard)
- [11. Detección de caídas y vigencia de datos](#11-detección-de-caídas-y-vigencia-de-datos)
- [12. Prueba completa del sistema](#12-prueba-completa-del-sistema)
- [13. Solución de problemas](#13-solución-de-problemas)
- [14. Parámetros que puedes modificar](#14-parámetros-que-puedes-modificar)
- [15. Verificaciones realizadas](#15-verificaciones-realizadas)

## 1. Arquitectura y archivos

```mermaid
flowchart LR
  MAX[MAX30102: BPM y SpO2] --> N[Nodo ESP32-C3]
  MPU[MPU6050: movimiento] --> N
  GPS[GPS NEO-7M: ubicación] --> N
  N --> B[Buzzer y pulsadores]
  N --> R1[RYLR498 del nodo]
  R1 -->|LoRa: tramas cada 3 s| R2[RYLR498 del gateway]
  R2 --> G[Gateway ESP8266 D1 mini]
  G -->|Wi-Fi| C[Arduino Cloud: Thing y dashboard]
```

El enlace entre radios es LoRa punto a punto. El acceso a Arduino Cloud lo realiza el **ESP8266 mediante Wi-Fi**; el nodo no necesita credenciales de Cloud.

| Archivo | Función |
|---|---|
| [Nodo_ESP32C3_Diagnostico.ino](../firmware/Nodo_ESP32C3_Diagnostico/Nodo_ESP32C3_Diagnostico.ino) | Lectura de sensores, detección de caídas, GPS y transmisión LoRa. |
| [ConfigNodo.h](../firmware/Nodo_ESP32C3_Diagnostico/ConfigNodo.h) | ID único por nodo: 1 para D1 o 2 para D2. |
| [MenuSerialNodo.h](../firmware/Nodo_ESP32C3_Diagnostico/MenuSerialNodo.h) | Menú y paneles del nodo. |
| [Gateway_ESP8266_Diagnostico.ino](../firmware/Gateway_ESP8266_Diagnostico/Gateway_ESP8266_Diagnostico.ino) | Recepción LoRa, menú y servicio de Cloud. |
| [EstadoNodos.h](../firmware/Gateway_ESP8266_Diagnostico/EstadoNodos.h) | Lecturas y vigencia independientes de D1 y D2. |
| [ProtocoloLoRa.h](../firmware/Gateway_ESP8266_Diagnostico/ProtocoloLoRa.h) | Validación de cabecera, longitud, campos y medidas. |
| [ConexionCloud.h](../firmware/Gateway_ESP8266_Diagnostico/ConexionCloud.h) | Declaración, registro y actualización de las 13 variables nuevas y las 7 antiguas. |
| [arduino_secrets.h](../firmware/Gateway_ESP8266_Diagnostico/arduino_secrets.h) | Credenciales que debes completar localmente. |
| [pruebas/verificar_gateway.ps1](../pruebas/verificar_gateway.ps1) | Pruebas de lógica del gateway en PC. |

Para cargar el mismo programa en otra placa, cambia únicamente `NODO_ID` en `ConfigNodo.h`, compila y carga. El valor entregado por defecto es **1 (D1)**.

Conserva cada `.ino` en su carpeta junto con sus `.h`. Abre el `.ino` correspondiente desde Arduino IDE para trabajar con cada placa.

## 2. Componentes y conexiones

### 2.1. Nodo ESP32-C3 Super Mini

| Componente / señal | Pin del ESP32-C3 | Conexión |
|---|---|---|
| MAX30102 SDA | GPIO4 | SDA del sensor. |
| MAX30102 SCL | GPIO5 | SCL del sensor. |
| MPU6050 SDA | GPIO4 | Comparte el bus I²C con el MAX30102. |
| MPU6050 SCL | GPIO5 | Comparte el bus I²C con el MAX30102. |
| MAX30102 INT | GPIO3 | Pin definido; el programa lee el sensor por consulta, sin una ISR asociada. |
| MPU6050 INT | GPIO2 | Pin definido; el programa lee el sensor por consulta, sin una ISR asociada. |
| Control del buzzer | GPIO1 | Salida HIGH/LOW para un buzzer activo o módulo compatible. |
| Pulsador cancelar | GPIO0 | Pulsador entre el pin y GND; usa `INPUT_PULLUP`. |
| Pulsador de auxilio | GPIO8 | Solicita rescate y envía la ubicación. Pulsador entre el pin y GND; usa `INPUT_PULLUP`. |
| GPS TX | GPIO20, RX del ESP32 | Recepción de mensajes NMEA a 9600 baudios. |
| GPS RX | GPIO21, TX del ESP32 | Transmisión hacia el GPS. |
| GPS PPS | GPIO10 | Opcional; no se utiliza para calcular las coordenadas. |
| RYLR498 TX | GPIO6, RX del ESP32 | Recepción UART LoRa a 115200 baudios. |
| RYLR498 RX | GPIO7, TX del ESP32 | Transmisión UART LoRa a 115200 baudios. |

El MPU6050 se inicializa en la dirección I²C `0x68`. El bus I²C se configura a 400 kHz.

### 2.2. Gateway ESP8266 D1 mini

| Señal del RYLR498 | Pin del ESP8266 | Función |
|---|---|---|
| TX | D6 / GPIO12 | RX de `SoftwareSerial`. |
| RX | D5 / GPIO14 | TX de `SoftwareSerial`. |
| GND | GND | Referencia común. |
| VDD | Alimentación de 3.3 V adecuada para el radio | Alimentación del RYLR498. |

En cada montaje, conecta las tierras de la placa y sus módulos. Cruza siempre **TX del módulo → RX de la placa** y **RX del módulo → TX de la placa**.

El RYLR498 tiene alimentación nominal de 3.3 V y un máximo especificado de 3.6 V; no conectes su VDD directamente a 5 V. Para los sensores y GPS, utiliza la alimentación admitida por la placa de expansión concreta que tengas. [Ficha oficial del RYLR498](https://reyax.com/product/LoRa/RYLR498).

## 3. Instalar y cargar el nodo

1. Instala el paquete **esp32 de Espressif Systems** desde el gestor de placas de Arduino IDE.
2. Selecciona **ESP32C3 Dev Module** y el puerto USB del nodo.
3. Activa **Tools → USB CDC On Boot → Enabled**.
4. Instala estas bibliotecas desde el administrador de bibliotecas:

   | Biblioteca | Versión usada en la verificación |
   |---|---|
   | SparkFun MAX3010x Pulse and Proximity Sensor Library | 1.1.2 |
   | Adafruit MPU6050 | 2.2.9 |
   | Adafruit Unified Sensor | 1.1.15 |
   | Adafruit BusIO | 1.17.4 |
   | TinyGPSPlus | 1.0.3 |

5. Abre [Nodo_ESP32C3_Diagnostico.ino](../firmware/Nodo_ESP32C3_Diagnostico/Nodo_ESP32C3_Diagnostico.ino) y compílalo.
6. Carga el programa manteniendo el dispositivo quieto durante el arranque: la calibración del MPU6050 toma aproximadamente 3 segundos, además de las esperas de inicialización.
7. Abre el monitor serial a **115200 baudios** y envía `m`.

La compilación anterior se realizó con el core ESP32 **4.0.0-alpha1** instalado en este equipo. Esa es la versión verificada aquí; no se ha comprobado la compilación con otras versiones en esta revisión.

El monitor utiliza USB nativo porque `Serial0`, en GPIO20/21, queda reservado para el GPS. Si USB CDC está deshabilitado, el código detiene la compilación con un mensaje explicativo.

Durante el arranque se informa si cada sensor fue detectado. Si falla la calibración del MPU6050, la detección de caídas queda deshabilitada hasta reiniciar y calibrar correctamente.

## 4. Instalar y cargar el gateway

1. Instala el paquete de placas **esp8266** desde el gestor de placas.
2. Selecciona la placa **D1 mini**, identificada como `esp8266:esp8266:d1_mini`, y su puerto USB.
3. Instala **ArduinoIoTCloud** y **Arduino_ConnectionHandler**, incluyendo las dependencias que solicite el administrador de bibliotecas.
4. Abre [Gateway_ESP8266_Diagnostico.ino](../firmware/Gateway_ESP8266_Diagnostico/Gateway_ESP8266_Diagnostico.ino).
5. Para probar primero LoRa, deja vacíos los datos de `arduino_secrets.h`.
6. Compila, carga y abre el monitor serial a **115200 baudios**.
7. Envía `m` para ver el menú y `4` para revisar el enlace y la última trama.

| Componente | Versión usada en la verificación |
|---|---|
| Core ESP8266 | 3.1.2 |
| EspSoftwareSerial, incluido en el core | 8.0.1 |
| ArduinoIoTCloud | 2.10.0 |
| Arduino_ConnectionHandler | 1.3.0 |

El gateway continúa recibiendo LoRa aunque todavía no hayas completado las credenciales de Cloud.

### 4.1. Panel web del gateway

Cuando el gateway está conectado a una red Wi-Fi, el monitor serial muestra `WEB: abra http://<IP>/`. Esa página es un panel de estado en tiempo real, adaptado a teléfono, tableta y escritorio:

- Resume Wi-Fi, Arduino Cloud, radio LoRa y las personas 1 y 2.
- Se actualiza cada 3 segundos, o 2,5 segundos con una alarma; se pausa cuando la pestaña queda oculta.
- Incluye botones para actualizar y pausar la actualización.
- Si un nodo reporta caída, muestra un aviso destacado y cambia el título de la página.
- Expone el mismo estado en JSON para integraciones: `http://<IP>/api/estado`.
- La información técnica del gateway queda plegada inicialmente; los fallos
  transitorios al consultar el panel se reintentan sin mostrar banners de
  desconexión. El panel conserva los últimos valores válidos mientras reintenta.

Pulso y oxígeno muestran la última medición válida recibida de cada persona.
Los mensajes sin biometría (`NA`) y la pérdida de conexión no borran esos valores;
solo se reemplazan cuando llega una nueva medición válida del mismo dato. Las
etiquetas indican «Último pulso» y «Último oxígeno». La tarjeta de cada persona
muestra además el estado de alerta y la ubicación; no presenta un estado
«conectado/desconectado» basado en el intervalo entre paquetes LoRa. Antes de
recibir una medición válida aparece `—`. Estos valores se guardan en RAM y se
borran al reiniciar el gateway.

No requiere internet ni configuración adicional: la página se sirve directamente desde el ESP8266.

### 4.2. Prueba de alcance y señal

La sección **Alcance y señal LoRa** muestra una tarjeta independiente, sin gráficas
ni escala de colores, para Persona 1 y Persona 2. Incluye el último RSSI, el último
SNR recibido y la ganancia (margen) sobre −129 dBm. La fuente es cada mensaje
válido recibido en el gateway, no la intensidad del Wi-Fi del navegador. La potencia recibida se
expresa en **dBm**; los **dB** del margen son la diferencia respecto a la sensibilidad
publicada de referencia, no la pérdida de propagación medida.

La [ficha oficial REYAX RYLR498](https://reyax.com/upload/products_download/download_file/RYLR498_EN.pdf)
publica −129 dBm de sensibilidad. La [guía oficial de comandos](https://reyax.com/upload/products_download/download_file/LoRa_AT_Command_RYLR998_RYLR498_EN.pdf)
describe los valores RSSI y SNR en `+RCV` y los parámetros de radio. Ninguno de
esos documentos garantiza una distancia operativa para este montaje.

| Indicador | RSSI recibido | Margen respecto a −129 dBm |
|---|---|---|
| Buena | Mayor o igual a −105 dBm | Al menos 24 dB |
| Atención | Desde −115 hasta menos de −105 dBm | Desde 14 hasta menos de 24 dB |
| Débil | Desde −122 hasta menos de −115 dBm | Desde 7 hasta menos de 14 dB |
| Crítica | Menor que −122 dBm | Menos de 7 dB |

Estos rangos son **criterios orientativos del proyecto**, no umbrales certificados
por REYAX. Normalmente se consideran las últimas cinco recepciones para mostrar
«Buena». Si el intervalo P2P hace que la calidad calculada aparezca como
«Intermitente» o «Sin conexión», el panel muestra la calidad estimada a partir del
último RSSI, sin declarar desconectada a la persona. Los indicadores describen la
última recepción; no confirman por sí solos que el enlace siga activo.

El gateway guarda hasta 60 recepciones reales por persona. El historial se conserva
al recargar la página y se borra al reiniciar el gateway. Se usa internamente para
evaluar la continuidad y no se envía al navegador; la tarjeta solo muestra los últimos valores recibidos. El SNR
se presenta tal como lo entrega el módulo; la guía de REYAX no especifica una
conversión que permita usarlo aquí como umbral de aceptación en dB.

Si se pausa la vista o falla temporalmente la consulta al servidor, se conservan
los últimos valores mostrados y el navegador reintenta automáticamente. No se
genera una alerta visual de desconexión por esos fallos; la hora de actualización
permite reconocer cuándo se actualizó por última vez el panel.

La API `/api/estado` envía el JSON por bloques de 256 bytes para evitar reservar
la respuesta completa en la memoria del ESP8266 mientras Arduino Cloud está activo.
Un error de consulta, una respuesta JSON inválida y un error al mostrar los datos
tienen mensajes distintos en la página.

Para medir el alcance, mantén fijo el gateway y registra distancias reales en el
recorrido. En cada punto, observa varias recepciones de ambos dispositivos y
comprueba el envío de auxilio y coordenadas. Detén el avance si aparecen atención,
señal débil, crítica o interrupciones. La distancia de prueba debe dejar margen
frente a cambios de orientación y obstáculos. No se calculan metros a partir del RSSI:
el gateway no tiene una posición GPS propia de referencia.

La configuración actual usa **433 MHz, SF9, 125 kHz, CR 4/5, preámbulo 12 y
potencia de transmisión 0 dBm** en nodos y gateway. La interfaz muestra esa potencia;
esta actualización no la modifica. Registra esos ajustes junto con las distancias
de prueba para poder comparar resultados.

## 5. Configuración LoRa

El mismo firmware sirve para los dos nodos. Cambia solamente `NODO_ID` en [ConfigNodo.h](../firmware/Nodo_ESP32C3_Diagnostico/ConfigNodo.h):

```cpp
#define NODO_ID 1 // D1. Para el segundo nodo cambia este valor a 2.
```

El ID determina automáticamente la dirección AT del nodo y su identidad en las tramas HOLA. El gateway separa las medidas de D1 y D2 por la dirección de origen que entrega el radio.

| Parámetro | Nodo D1 | Nodo D2 | Gateway |
|---|---|---|---|
| `ADDRESS` | 1 | 2 | 100 |
| Destino de la telemetría | 100 | 100 | Recibe de 1 y 2 |
| Frecuencia | 433000000 Hz | 433000000 Hz | 433000000 Hz |
| `NETWORKID` | 6 | 6 | 6 |
| `PARAMETER` | `9,7,1,12` | `9,7,1,12` | `9,7,1,12` |
| Clave `CPIN` | Clave de prueba del proyecto | La misma | La misma |
| `MODE` / `CRFOP` | 0 / 0 dBm | 0 / 0 dBm | 0 / 0 dBm |
| UART placa ↔ radio | 115200 o 9600 (detección automática) | 115200 o 9600 (detección automática) | 9600 o 115200 (detección automática) |

Carga la versión actual en el gateway y en cada nodo: la dirección de destino cambió de 2 a **100**. Al arrancar, el firmware ajusta la dirección AT; no tienes que editar ese comando a mano. No asignes el mismo ID a dos nodos.

D2 introduce un desfase inicial de 1500 ms en la telemetría periódica. Esto reduce coincidencias al arrancar juntos; no elimina todas las colisiones de radio. El periodo normal sigue siendo 3000 ms por nodo.

### Ajustar el UART del radio (opcional)

El firmware prueba primero la velocidad indicada en `LORA_BAUD` (9600 en el gateway, 115200 en el nodo) y, si el primer `AT` no responde, prueba automáticamente la otra velocidad. El monitor indica `LORA: probando UART ... baudios` y, al terminar, `LORA LISTO - UART ... - PARAMETROS VERIFICADOS`. Así funciona tanto con un módulo recién sacado de la caja (9600) como con uno reconfigurado a 115200.

Si prefieres fijar la velocidad, conéctalo a un adaptador USB–UART de niveles compatibles de 3.3 V, abre a su velocidad actual, comprueba `AT` → `+OK` y envía:

```text
AT+IPR=9600
```

Termina los comandos con CR+LF. Cambia después el terminal a 9600 y comprueba nuevamente `AT` → `+OK` antes de conectarlo al gateway. Cada UART debe coincidir con su propio módulo; los radios pueden tener velocidades UART diferentes.

### Confirmar la transmisión

| Mensaje | Qué confirma |
|---|---|
| `LORA: probando UART ... baudios` | El primer `AT` no respondió; se prueba la otra velocidad UART. |
| `LORA LISTO - UART ... - PARAMETROS VERIFICADOS` | Configuración AT del radio local terminada a la velocidad indicada. |
| `TX LoRa` | Comando entregado al UART del nodo. |
| `TX OK LOCAL` | El radio local respondió `+OK`. |
| `RX OK D1` / `RX OK D2` | El gateway recibió y validó datos del nodo indicado. |
| `PRUEBA LORA OK` | Llegó el mensaje HOLA del nodo. |

`+OK` local no confirma recepción remota. El protocolo no implementa ACK de aplicación. Los parámetros del módulo se describen en la [página y guía oficial del RYLR498](https://reyax.com/product/LoRa/RYLR498).

## 6. Menús del monitor serial

Usa **115200 baudios en ambos monitores**. Los comandos aceptan mayúsculas y minúsculas; CR y LF se ignoran.

### 6.1. Nodo

| Comando | Acción |
|---|---|
| `m` o `?` | Mostrar el menú. |
| `1` o `p` | Estado general: sensores, alarma y transmisión. |
| `2` | MAX30102: BPM, SpO₂, IR, rojo y avance de la ventana de muestras. |
| `3` | MPU6050: aceleración, inclinación, giro, temperatura y detector. |
| `4` | GPS: fix, satélites, coordenadas y enlace al mapa. |
| `5` | LoRa: cola, intentos, resultados y última trama transmitida. |
| `6` / `7` / `8` | Sensibilidad de caídas BAJA / MEDIA / ALTA (se guarda en Preferences). |
| `9` / `0` / `f` | Nivel del MAX30102 SUAVE / NORMAL / FUERTE (se guarda en Preferences). |
| `s` | Consultar perfil de caídas, umbrales y límites del MAX30102. |
| `a` | Activar o desactivar la actualización automática del panel cada 3 segundos. |
| `v` | Activar o desactivar diagnóstico detallado de sensores y radio. |
| `r` | Reiniciar la configuración AT del radio local (diagnóstico). |
| `e` | Reanudar transmisiones LoRa. |
| `d` | Pausar nuevos envíos; el comando ya iniciado termina. |
| `h` | Enviar `HOLA DESDE EL NODO 2` cuando el radio esté listo. |
| `g` | Solicitar posición GPS; espera hasta 120 segundos si todavía no hay fix. |
| `u` | Solicitar auxilio y enviar ubicación, igual que el pulsador 2. Activa la alarma y reactiva los envíos si estaban pausados. |
| `t` | Activar una prueba de alarma y encolar un evento `CAIDA`. |
| `c` | Cancelar una alerta o verificación y encolar `CANCELADA`. |

El pulsador 1 (GPIO0) cancela la alarma. El pulsador 2 (GPIO8) solicita auxilio
sin esperar a que el GPS consiga señal: activa el buzzer y envía un evento `SOS`.
Si ya hay una posición válida, incluye las coordenadas. Si no, las envía cuando
se consiga una posición válida, conservando el aviso de auxilio.

El nodo inicia con transmisión habilitada y panel automático activo. `t` genera una alarma que también puede llegar al gateway y Cloud: úsalo como prueba controlada y termina con `c`.

#### Niveles de calibración del MAX30102

La frecuencia se mantiene en 100 Hz porque el algoritmo de SpO₂ trabaja con ventanas de 100 muestras (1 segundo). Solo cambian la corriente de los LED, el promedio de muestras, el rango del ADC y el umbral de detección de dedo.

| Tecla | Nivel | Brillo LED | Promedio | Rango ADC | Dedo (IR) |
|---|---|---|---|---|---|
| `9` | SUAVE | 120 | 8 muestras | 8192 nA | ≥ 8000 |
| `0` | NORMAL | 60 | 4 muestras | 4096 nA | ≥ 10000 |
| `f` | FUERTE | 200 | 2 muestras | 16384 nA | ≥ 15000 |

Usa **SUAVE** con dedos finos o baja perfusión; **FUERTE** si el dedo es grueso o hay mucha luz ambiente. El nivel se guarda en Preferences y se aplica al encender.

Después del algoritmo se aplican límites de plausibilidad: **BPM 40–180** y **SpO₂ 85–100 %**. Una lectura fuera de ese rango se marca como no válida, se muestra en el monitor con `(FUERA DE RANGO)` y se transmite por LoRa como `NA`.

### 6.2. Gateway

| Comando | Acción |
|---|---|
| `m` o `?` | Mostrar el menú. |
| `1` o `p` | Estado general de LoRa, nodo, medidas y Cloud. |
| `2` | BPM, SpO₂ y alarma del nodo seleccionado. |
| `3` | GPS y enlace al mapa. |
| `4` | LoRa: paquetes válidos, rechazados, repetidos, HOLA y errores UART. |
| `5` | Wi-Fi (con código de `status`), sesión Arduino Cloud, valores listos para publicar, IP y memoria libre. |
| `w` | Escanear redes 2.4 GHz; marca la SSID configurada con su canal, RSSI y cifrado. |
| `6` / `7` | Seleccionar D1 / D2 para las vistas detalladas 2, 3 y 4. |
| `a` | Activar o desactivar el panel automático cada 3 segundos. |
| `v` | Activar o desactivar el diagnóstico UART, incluida la trama sin procesar. |
| `r` | Reiniciar la configuración AT del radio local (diagnóstico). |

Cambiar de vista o pausar el panel automático no detiene la lectura de sensores, la recepción LoRa ni la conexión Cloud.

## 7. Trama enviada y variables recibidas

### Formato principal V2: nueve campos

El nodo envía únicamente los valores necesarios para el panel:

```text
V2;EVENTO;SEQ;BPM;SPO2;CAIDA;GPS;LAT;LON
```

Ejemplo de lectura válida:

```text
V2;DATA;15;75;98;0;1;4.600000;-74.000000
```

Ejemplo de alarma sin medidas biométricas ni GPS disponibles:

```text
V2;CAIDA;16;NA;NA;1;0;NA;NA
```

Los ejemplos ilustran el formato; no son datos reales enviados por las placas.

| Campo | Significado |
|---|---|
| `V2` | Versión del formato compacto. |
| `EVENTO` | `DATA`, `CAIDA`, `SOS`, `CANCELADA`, `GPS`, `GPS_PEND` o `GPS_SIN_FIX`. |
| `SEQ` | Secuencia uint32 del nodo; se reinicia al reiniciar la placa. |
| `BPM` | Frecuencia cardíaca de 1 a 300 o `NA`. |
| `SPO2` | SpO₂ de 1 a 100 % o `NA`. |
| `CAIDA` | `1` para alarma activa; `0` sin alarma. |
| `GPS` | `1` si incluye posición válida y reciente. |
| `LAT` / `LON` | Coordenadas con seis decimales o `NA;NA` cuando GPS=0. |

El ID no necesita repetirse dentro del payload: el RYLR498 del gateway lo entrega como origen en la envoltura UART:

```text
+RCV=origen,longitud,payload,RSSI,SNR
```

`origen=1` identifica D1 y `origen=2` identifica D2. RSSI y SNR siguen disponibles en el menú del gateway.

La prueba `h` envía `HOLA DESDE EL NODO 1` o `HOLA DESDE EL NODO 2`. El gateway verifica que el texto coincida con el origen. HOLA no renueva la vigencia de las medidas.

### Eventos y prioridad

`DATA` se programa cada 3 segundos. `CAIDA`, `SOS` y `CANCELADA` tienen prioridad.
`t` produce una prueba con evento `CAIDA`; `u` y el pulsador 2 producen `SOS`.
Mientras haya auxilio manual activo, las capturas GPS y los envíos periódicos
también usan `SOS`, para conservar el origen de la solicitud aunque se pierda el
primer paquete. `SOS` lleva la bandera de alarma en `1`; las banderas `caidaD1`
y `caidaD2` indican alarma activa también en este caso. Los avisos distinguen
entre solicitud manual y posible caída automática.
Los eventos GPS describen la respuesta a una consulta de posición; el máximo de
espera inicial es 120 segundos. La alarma no se cancela por falta de GPS y las
coordenadas se incluyen en envíos posteriores si finalmente hay señal válida.

El MPU6050 continúa detectando caídas y el nodo conserva sus vistas locales de movimiento. Aceleración, roll, pitch, temperatura, señales IR/roja y satélites no se incluyen en la nueva trama principal.

El analizador también acepta el formato anterior de 13 campos como compatibilidad de payload. Para comunicarse con el gateway actual, todos los nodos deben usar destino de radio 100 y origen 1 o 2.

## 8. Crear el Thing en Arduino Cloud

### 8.1. Registrar el gateway y asociarlo

1. Entra en Arduino Cloud con tu cuenta.
2. Abre **Devices** y agrega el ESP8266 como dispositivo compatible.
3. Selecciona el modelo D1 mini disponible en el asistente y asigna un nombre, por ejemplo `Gateway_Caidas`.
4. Guarda el **Device ID** y la **Secret Key** que muestra el asistente.
5. Crea un Thing, por ejemplo `MonitoreoCaidas`, y asócialo al dispositivo del gateway.
6. Copia el **Thing ID** del Thing.

El ESP8266 utiliza Device ID, Secret Key y una red Wi-Fi de 2.4 GHz para esta conexión. La [guía oficial de Arduino para ESP32/ESP8266](https://docs.arduino.cc/arduino-cloud/devices/add-esp32-esp8266/) describe el registro del dispositivo.

### 8.2. Crear las variables

Crea las **13 variables de la sección siguiente**, respetando exactamente sus nombres y tipos. Todas utilizan permiso **Read Only**: el gateway publica los valores y el dashboard los consulta.

El Thing debe admitir las 13 variables. Si tu cuenta no permite esa cantidad, se debe adaptar el registro de propiedades a un conjunto más pequeño antes de utilizarlo; el firmware actual registra las 13.

Configura actualización periódica de **3 segundos** para los números y **On Change** para booleanos, ubicaciones y cadenas. El firmware también establece esas políticas en `ConexionCloud.h`.

### 8.3. Completar las credenciales locales

Edita únicamente los valores entre comillas en [arduino_secrets.h](../firmware/Gateway_ESP8266_Diagnostico/arduino_secrets.h):

```cpp
#pragma once

#define SECRET_SSID "NOMBRE_DE_TU_RED"
#define SECRET_OPTIONAL_PASS "CONTRASENA_DE_TU_RED"
#define SECRET_DEVICE_KEY "SECRET_KEY_DEL_DISPOSITIVO"
#define DEVICE_LOGIN_NAME "DEVICE_ID_DEL_ESP8266"
#define CLOUD_THING_ID "THING_ID_ASOCIADO"
```

Estos son marcadores de ejemplo, no credenciales utilizables.

| Constante | Dato que debes introducir |
|---|---|
| `SECRET_SSID` | Nombre de la red Wi-Fi. |
| `SECRET_OPTIONAL_PASS` | Contraseña de esa red; puede quedar vacía si la red es abierta. |
| `SECRET_DEVICE_KEY` | Secret Key del dispositivo ESP8266 registrada en Arduino Cloud. |
| `DEVICE_LOGIN_NAME` | Device ID del gateway; no es el nombre visible del dispositivo. |
| `CLOUD_THING_ID` | Thing ID; corresponde al Thing asociado al gateway. |

Mantén las credenciales reales en tu archivo local y fuera de documentación o capturas compartidas. No es necesario introducirlas en el nodo.

### 8.4. Cargar y comprobar

1. Guarda `arduino_secrets.h` y compila/carga nuevamente el **gateway**.
2. Abre su monitor serial a 115200 baudios.
3. Envía `5` y revisa los estados Wi-Fi y Arduino Cloud. Si Wi-Fi no está `CONECTADO`, anota el `status=` y su texto.
4. Envía `w` y comprueba que la SSID configurada aparece en 2.4 GHz con cifrado `WPA2-AES`. Si no aparece o el cifrado es distinto, corrige el router o `arduino_secrets.h`.
5. Comprueba que llegan mensajes `RX OK` desde el nodo.
6. Abre las variables del Thing y verifica los valores del dashboard.

La implementación local utiliza `ConexionCloud.h` para registrar sus propiedades. Si Arduino Cloud genera un `thingProperties.h`, evita añadir un segundo registro de las mismas variables al sketch existente. Conserva los nombres definidos por este proyecto. El uso de `ArduinoCloud.update()` y las propiedades se describe en la [referencia oficial de la biblioteca](https://github.com/arduino-libraries/ArduinoIoTCloud/blob/master/docs/api.md).

## 9. Variables de Arduino Cloud

El gateway registra **13 variables nuevas**. Todas usan permiso **Read Only**. Crea los nombres exactamente como aparecen aquí. Las 7 variables antiguas se describen al final de esta sección.

| Variable exacta | Tipo C++ | Tipo en Arduino Cloud | Significado | Actualización |
|---|---|---|---|---|
| `bpmD1` | `int` | Integer Number | BPM de D1; `-1` si no está disponible. | Cada 3 s |
| `spo2D1` | `int` | Integer Number | SpO₂ de D1 en %; `-1` si no está disponible. | Cada 3 s |
| `bpmD2` | `int` | Integer Number | BPM de D2; `-1` si no está disponible. | Cada 3 s |
| `spo2D2` | `int` | Integer Number | SpO₂ de D2 en %; `-1` si no está disponible. | Cada 3 s |
| `ubicacionD1` | `CloudLocation` | Location | Última ubicación real recibida de D1. | Al cambiar |
| `ubicacionD2` | `CloudLocation` | Location | Última ubicación real recibida de D2. | Al cambiar |
| `conectadoD1` | `bool` | Boolean | Telemetría válida de D1 hace 12 s o menos. | Al cambiar |
| `conectadoD2` | `bool` | Boolean | Telemetría válida de D2 hace 12 s o menos. | Al cambiar |
| `gpsValidoD1` | `bool` | Boolean | D1 reciente y GPS válido en su última trama. | Al cambiar |
| `gpsValidoD2` | `bool` | Boolean | D2 reciente y GPS válido en su última trama. | Al cambiar |
| `caidaD1` | `bool` | Boolean | Último estado de alarma recibido de D1. | Al cambiar |
| `caidaD2` | `bool` | Boolean | Último estado de alarma recibido de D2. | Al cambiar |
| `avisos` | `String` | Character String | Resumen de alarmas y ubicación de ambos nodos. | Al cambiar |

### Valores ausentes y ubicación

Un `-1` en BPM o SpO₂ significa no disponible, nunca una lectura de cero. Interpreta los valores con `conectadoD1`/`conectadoD2` y el texto de avisos: un indicador limitado a 0–100 puede no representar correctamente el valor de ausencia.

Cuando se pierde el enlace durante más de 12 segundos, se invalida la biometría del nodo afectado. Su última alarma se conserva hasta recibir otra trama válida; la desconexión no la cancela.

Al perder GPS se conserva el último punto real en `ubicacionD1`/`ubicacionD2`, pero su bandera `gpsValidoD1`/`gpsValidoD2` pasa a false. Antes del primer fix, `CloudLocation` contiene su valor inicial `(0,0)`, que **no representa una posición medida**. Comprueba las banderas de GPS para interpretar el mapa.

D1 y D2 mantienen sus medidas y tiempos por separado. Si solo conectas D1, D2 queda sin datos; no se duplican las lecturas de D1 para rellenarlo.

### Migración desde las variables anteriores

Las antiguas propiedades `frecuenciaCardiaca`, `saturacionOxigeno`, `latitud`, `longitud`, `nodoConectado` y las demás del perfil de 17 variables ya no se registran en Cloud con este firmware. Crea o adapta las **13 propiedades de esta tabla** y vuelve a vincular los widgets. El título visible del widget no sustituye el nombre ni el tipo de su propiedad.

Para conservar dashboards anteriores, el firmware también registra las **7 propiedades del perfil anterior**: `bpm_t1`, `oxino_t1`, `bpm_t2`, `oxigeno_t2`, `ubicacion_t1`, `ubicacion_t2` y `texto_aviso`. Mantienen sus nombres, tipos y política de publicación originales (números y texto al cambiar, con `0` como valor no disponible). Las seis banderas de la tabla son las mismas variables que antes estaban declaradas pero no se publicaban. Usa el menú `5` del gateway para comprobarlo. Si tu Thing no define alguna propiedad, sencillamente no aparecerá: puedes trabajar solo con el perfil que uses.

La publicación numérica y la recepción LoRa tienen temporizadores independientes. El gateway mantiene el último estado recibido; no almacena un historial completo durante desconexiones ni garantiza que cada evento breve quede registrado en el Messenger.

## 10. Crear el dashboard

Para el **PANEL DE CONTROL** de la captura, utiliza estas asociaciones:

| Widget visible | Variable a vincular | Tipo de widget |
|---|---|---|
| BPM D1 | `bpmD1` | Gauge |
| SpO2 D1 | `spo2D1` | Percentage |
| UBICACION D1 | `ubicacionD1` | Map o Advanced Map |
| BPM D1 HISTORIAL | `bpmD1` | Chart |
| BPM D2 | `bpmD2` | Gauge |
| SpO2 D2 | `spo2D2` | Percentage |
| UBICACION D2 | `ubicacionD2` | Map o Advanced Map |
| BPM D2 HISTORIAL | `bpmD2` | Chart |
| AVISOS | `avisos` | Messenger |

En el dashboard pulsa **Edit**, abre la configuración del widget y selecciona la propiedad del Thing del gateway. El historial y el indicador de BPM utilizan la misma variable. Los mapas requieren propiedades **Location**, y el Messenger utiliza una cadena. [Vinculación oficial de widgets](https://docs.arduino.cc/arduino-cloud/dashboards/add-link-widgets/), [catálogo de widgets](https://docs.arduino.cc/arduino-cloud/reference/widget-catalog/).

Puedes conservar el rango visual del Gauge de tu captura o ampliarlo si necesitas mostrar todos los BPM admitidos por el protocolo. Esto es una escala de presentación, no una clasificación clínica.

Añade indicadores para `conectadoD1`, `conectadoD2`, `gpsValidoD1`, `gpsValidoD2`, `caidaD1` y `caidaD2` para distinguir medidas actuales, posiciones antiguas y alarmas. Estas propiedades ya están registradas por el firmware.

El Messenger vinculado a `texto_aviso` muestra **Persona 1** para D1 y
**Persona 2** para D2. Los identificadores internos de las variables de Cloud
se conservan para mantener las asociaciones existentes del dashboard.
Los avisos describen el estado con frases, por ejemplo:

```text
Persona 1: sin alertas.
Persona 2: se ha detectado una posible caída. Necesita auxilio.
```

Los valores de los ejemplos son ilustrativos. No se generan valores biométricos ni coordenadas ficticias para llenar el panel. Las pruebas `t` y `c` del nodo sí producen eventos de prueba de alarma/cancelación.

Cuando se cancela una alarma, se muestra «la alarma fue cancelada» durante 60
segundos, aunque sigan llegando medidas. Una nueva alarma tiene prioridad.
El texto de avisos no genera mensajes de desconexión: muestra el estado de alarma
y la ubicación disponible. Las variables `conectadoD1` y `conectadoD2` mantienen
la vigencia técnica de la telemetría para integraciones que la necesiten; el panel
principal no presenta esa vigencia como una alarma de desconexión. Los cambios de
pulso, oxígeno o ubicación no generan por sí solos nuevos mensajes del Messenger.

Al pedir ayuda con el pulsador 2, el Messenger muestra, por ejemplo:

```text
Persona 1: solicita rescate. Necesita auxilio. Coordenadas: 4.600000, -74.000000.
```

Las coordenadas del ejemplo son ilustrativas. Sin posición válida, el aviso dice
«Ubicación aún no disponible». Si solo hay una posición anterior, la identifica
como «Últimas coordenadas conocidas»; no se presenta como una posición actual.
El mismo tratamiento de ubicación se aplica a las posibles caídas automáticas.
Actualiza primero el gateway y después ambos nodos para que se reconozca `SOS`.

El Messenger es de lectura con esta configuración: no controla el nodo ni cancela alarmas. La cancelación se realiza con el pulsador o el comando `c` en el nodo correspondiente. Los gráficos se llenan conforme se publican medidas reales y según el historial disponible en tu cuenta.

## 11. Detección de caídas y vigencia de datos

### 11.1. Máquina de estados del nodo

| Estado | Comportamiento |
|---|---|
| `NORMAL` | Supervisa aceleración y giro; actualiza la orientación de referencia en reposo. |
| `POSIBLE_CAIDA` | Espera un impacto tras detectar aceleración baja. |
| `VERIFICANDO` | Busca reposo y evalúa el cambio de orientación. |
| `ALERTA` | Mantiene la alarma y el buzzer hasta la cancelación. |
| `REARMANDO` | Espera al menos 3 segundos y una lectura en reposo para volver a `NORMAL`. |

El recorrido de caída libre requiere impacto y reposo. Un impacto fuerte sin caída libre requiere además cambio de orientación. Los valores siguientes describen el algoritmo implementado; su detección física depende del montaje y debe comprobarse con el dispositivo.

| Parámetro | Valor actual |
|---|---|
| Lectura programada del MPU6050 | Cada 10 ms, objetivo 100 Hz. |
| Rango del acelerómetro | ±16 g. |
| Rango del giroscopio | ±500 °/s. |
| Filtro MPU6050 | 44 Hz. |
| Caída libre | Menos de 0.60 g. |
| Impacto después de caída libre | Al menos 2.60 g. |
| Impacto fuerte directo | Al menos 3.20 g. |
| Cambio de orientación | Al menos 35°. |
| Reposo | De 0.85 a 1.15 g y giro menor de 25 °/s. |
| Ventana para encontrar impacto | 800 ms. |
| Ventana de confirmación | 3000 ms. |
| Inmovilidad requerida | 600 ms. |
| Rearme | Al menos 3000 ms y reposo. |
| Alternancia del buzzer | Cada 250 ms mientras la alarma esté activa. |

### 11.2. Medidas y tiempos

| Dato / proceso | Regla actual |
|---|---|
| MAX30102 | Ventana de 100 muestras; configuración de 100 muestras/s con promedio de 4, aproximadamente 25 registros/s. |
| Primera biometría | Aproximadamente 4 segundos de señal con dedo; puede tardar más en resultar válida. |
| Ausencia de muestras MAX30102 | Tras más de 500 ms se invalida la biometría y se reinicia la ventana. |
| Antigüedad del cálculo biométrico | Más de 6000 ms impide transmitirlo como actual. |
| Detección de dedo | Umbral IR configurado en 10000. |
| Fix GPS en el nodo | Debe ser válido y tener antigüedad de hasta 5000 ms. |
| Solicitud manual GPS | Espera máxima de 120000 ms. |
| Nodo reciente en gateway | Telemetría válida recibida hace 12000 ms o menos. |

`conectadoD1=true` o `conectadoD2=true` indica recepción reciente; por sí solo no confirma que todos los sensores tengan medidas válidas. Un HOLA no renueva la vigencia de los sensores.

### 11.3. Prioridad y cola LoRa

La cola admite ocho paquetes. `CAIDA`, `SOS` y `CANCELADA` tienen prioridad sobre capturas GPS y telemetría pendientes. Se conserva el paquete en vuelo para asociar su respuesta AT correctamente, incluso si se pulsa `d` y después `e`.

Al priorizar una alarma se retiran capturas no críticas anteriores para evitar que un estado viejo revierta la alarma remota. Si la cola contiene ocho eventos críticos, se retira el más antiguo que no esté ya en vuelo para conservar el evento nuevo.

Los fallos de envío tienen hasta tres intentos por paquete. Los reintentos, la recuperación del radio y los eventos pendientes pueden retrasar el siguiente `DATA`; el periodo de 3 segundos es el objetivo de programación cuando el enlace está disponible.

## 12. Prueba completa del sistema

### 12.1. LoRa y sensores sin Cloud

1. Deja vacíos los datos Cloud del gateway y carga ambos sketches completos.
2. Abre ambos monitores a 115200 baudios.
3. Mantén quieto el nodo mientras calibra el MPU6050.
4. Espera `LORA LISTO - UART ... - PARAMETROS VERIFICADOS` en ambas placas. Si aparece `LORA: probando UART ... baudios`, deja que termine: está detectando la velocidad del módulo.
5. En el nodo, envía `h`; comprueba `PRUEBA LORA OK` en el gateway.
6. En el nodo, envía `2`, coloca el dedo en el MAX30102 y espera una ventana completa. Revisa si BPM y SpO₂ son válidos.
7. En el gateway, envía `2` para comparar sus medidas recibidas.
8. Envía `t` en el nodo y comprueba el buzzer y el evento `CAIDA` recibido.
9. Envía `c` en el nodo y comprueba `CANCELADA` y el apagado del buzzer.
10. Solicita GPS con `g` o el pulsador y comprueba el fix y el mapa cuando exista posición válida.

### 12.2. Cloud

1. Crea el dispositivo, Thing y las 13 variables.
2. Completa las credenciales locales y carga nuevamente el gateway.
3. En su menú `5`, comprueba Wi-Fi y sesión Cloud conectados.
4. Comprueba `RX OK` y observa que cambian la secuencia y las medidas del Thing.
5. Ejecuta una prueba `t` / `c` y revisa `caidaD1` o `caidaD2` según el nodo.
6. En el nodo, envía `d`; después de terminar los envíos ya iniciados y pasar más de 12 segundos sin datos, comprueba `conectadoD1=false` o `conectadoD2=false`.
7. Envía `e` y comprueba que vuelven la telemetría y el estado reciente.

Una sesión Cloud conectada confirma la conexión del gateway al servicio. Revisa también los valores en el Thing para verificar la publicación de tus propiedades.

## 13. Solución de problemas

| Síntoma | Qué revisar |
|---|---|
| El nodo no compila y exige USB CDC | Activa `USB CDC On Boot = Enabled` y selecciona una placa ESP32-C3. |
| No aparece el menú | Puerto correcto, monitor a 115200 baudios y comando `m`. |
| Repite `AT TIMEOUT EN PASO: 0` | El radio no responde al primer `AT`: revisa alimentación 3.3 V, GND común, RX/TX cruzados (TX radio → RX placa y RX radio → TX placa) y que el baud sea 9600 o 115200. El firmware prueba ambos; activa `v` para ver cada comando. |
| `AT TIMEOUT EN PASO: 1..7` | El radio respondió al `AT`, pero falló un parámetro. Activa `v` y compara la respuesta con la tabla de configuración; revisa la clave `CPIN` compartida. |
| `AT ERROR EN PASO: n` | El módulo devolvió `+ERR=`; revisa ese comando y vuelve a cargar el firmware en ambos radios. |
| Nodo con `TX OK LOCAL` pero sin `RX OK` | Comprueba el radio receptor y que frecuencia, red, parámetros y clave coincidan. |
| `MAX30102: NO DETECTADO` | Revisa alimentación, SDA GPIO4 y SCL GPIO5. |
| BPM o SpO₂ en `NA` / `-1` | Comprueba dedo, señal IR y tiempo para completar una ventana válida. |
| Error de calibración MPU6050 | Reinicia y mantén quieto el dispositivo durante el arranque. |
| GPS sin fix | Revisa UART, bytes NMEA y condiciones de recepción; espera la adquisición. |
| Cloud pendiente de configuración | Completa SSID, Device ID, Secret Key y Thing ID en `arduino_secrets.h`. |
| Wi-Fi conectado y Cloud sin conectar | Revisa asociación del dispositivo al Thing, identificadores y Secret Key. |
| Cloud conectado pero propiedades sin actualizar | Revisa nombres, tipos, permiso Read Only, Thing correcto y recepción `RX OK`. |
| `RX RECHAZADO` | Activa `v` y compara la trama recibida con los 9 campos V2 y límites del protocolo. |
| `DESBORDE SOFTWARE SERIAL` | Revisa contadores, recepción y uso simultáneo de Wi-Fi; la estabilidad con TLS requiere comprobarse en la placa. |
| Mapa en `(0,0)` o ubicación antigua | Consulta `gpsValidoD1`/`gpsValidoD2`; antes del primer fix no hay posición real y después se conserva la última conocida. |
| El nodo está conectado pero el MPU no es válido | La recepción funciona; consulta el estado y calibración del MPU en el nodo. |
| El buzzer solo hace clic | El código conmuta HIGH/LOW y está preparado para un buzzer activo o módulo con entrada de control; no genera un tono para uno pasivo. |

## 14. Parámetros que puedes modificar

| Ajuste | Dónde cambiarlo | Coordinación necesaria |
|---|---|---|
| Periodo LoRa | `PERIODO_LORA` en el `.ino` del nodo. | Revisar también paneles, vigencia y políticas Cloud si buscas otro periodo global. |
| Periodo del panel | `INTERVALO_PANEL` de cada `.ino`. | Independiente de la transmisión. |
| Frecuencia, red, clave y modulación | `parametrosRadio[]` en ambos `.ino`. | Los parámetros compartidos deben coincidir. |
| Baud UART LoRa | `LORA_BAUD` de cada placa (velocidad preferida; se prueba también la alternativa). | El firmware detecta 9600 o 115200; para fijar uno, configura el módulo con `AT+IPR`. |
| ID del nodo | `NODO_ID` en `ConfigNodo.h`. | Usa 1 para D1 y 2 para D2. La dirección AT se ajusta automáticamente. |
| Dirección del gateway | Actualmente 100; `DESTINO_LORA` en `ConfigNodo.h`, configuración AT y constante del gateway. | Mantener todos en 100 para este montaje. |
| Tiempo sin datos | `TIEMPO_SIN_DATOS` en `ProtocoloLoRa.h`. | Revisar textos del menú, pruebas y documentación asociados a 12 s. |
| Umbrales de caída | Constantes de detección en el `.ino` del nodo. | Validar el comportamiento físico después del cambio. |
| Publicación Cloud | `publishEvery(3)` y `publishOnChange(0)` en `ConexionCloud.h`. | Mantener coherencia con las políticas del Thing. |
| Añadir una medida | Generador del nodo, `ProtocoloLoRa.h`, `ConexionCloud.h` y Thing. | Actualizar formato, validación, publicación y pruebas juntos. |

## 15. Verificaciones realizadas

En la implementación previa se completaron:

- Compilación del nodo para ESP32-C3 con USB CDC habilitado.
- Compilación del gateway para ESP8266 D1 mini.
- Compilación de una copia del gateway con credenciales ficticias para incluir la ruta de conexión Cloud.
- Pruebas de temporización de 3000 ms, cola prioritaria y pausa/reanudación con respuestas AT pendientes.
- Pruebas de tramas válidas, campos no disponibles, números inválidos, longitudes incorrectas y origen ajeno.
- Pruebas de invalidación de biometría, vigencia del enlace y mapeo a las variables Cloud.
- Pruebas de detección, cancelación y rearme de la máquina de estados con entradas simuladas.

Para verificar la detección de baud y la configuración AT del enlace en PC, con PowerShell y `g++` disponible, ejecuta estos comandos desde la raíz del proyecto:

```powershell
.\pruebas\verificar_lora.ps1
.\pruebas\verificar_gateway.ps1
```

Comprueba que nodo y gateway configuran el radio tanto si está a 9600 como si está a 115200. Los registros de verificaciones anteriores se encuentran en `../.verificacion/`, incluidos `pruebas-panel.log`, `compilacion-panel-d1.log`, `compilacion-panel-d2.log`, `compilacion-panel-gateway.log` y `compilacion-panel-cloud.log`.

**Pendiente de comprobación física:** cargar las placas, verificar sensores y recepción LoRa, completar las credenciales y confirmar una sesión real con publicación en tu Thing. Las pruebas de lógica y compilación no sustituyen esas comprobaciones.
