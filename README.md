# Sistema de caídas con LoRa y Arduino Cloud

## Estructura

```text
CAIDAS PROYECTO/
├─ firmware/
│  ├─ Nodo_ESP32C3_Diagnostico/   Firmware del nodo D1/D2 (ESP32-C3)
│  └─ Gateway_ESP8266_Diagnostico/ Firmware del gateway (ESP8266 D1 mini)
├─ documentacion/
│  ├─ GUIA_NODO_GATEWAY.md        Guía completa de montaje, menús y Cloud
│  └─ INSTRUCCIONES.txt           Resumen operativo
├─ pruebas/
│  ├─ verificar_lora.ps1          Prueba de baud/configuración LoRa en PC
│  ├─ verificar_gateway.ps1       Prueba de lógica del gateway en PC
│  ├─ protocolo_test.cpp          Prueba del protocolo V2
│  └─ WiFiTest/                   Prueba mínima de Wi-Fi para el ESP8266
├─ archivo/
│  └─ Gateway_ESP8266_original.rar  Paquete original de respaldo
└─ .verificacion/                  Registros y artefactos de compilación
```

## Dónde trabajar

- **Nodo:** abre `firmware/Nodo_ESP32C3_Diagnostico/Nodo_ESP32C3_Diagnostico.ino`.
  Cambia `NODO_ID` en `ConfigNodo.h` (`1` para D1, `2` para D2).
- **Gateway:** abre `firmware/Gateway_ESP8266_Diagnostico/Gateway_ESP8266_Diagnostico.ino`.
  Completa `arduino_secrets.h` solo en local y no lo compartas.

Ambos monitores seriales usan **115200 baudios**.

## Indicadores de señal LoRa

La web del gateway muestra **Alcance y señal LoRa** para Persona 1 y Persona 2:
último RSSI en dBm, último SNR recibido y ganancia (margen) respecto a la referencia
de −129 dBm, sin gráficas ni escala de colores. La guía de prueba es:
buena desde −105 dBm, atención desde −115, débil desde −122 y crítica por debajo.
Las pausas y la falta de conexión degradan el estado aunque la última señal fuera
fuerte. Son rangos orientativos, no una garantía de cobertura ni una conversión a
metros. El proyecto transmite a 0 dBm; las distancias deben medirse en el recorrido.

Esta función requiere actualizar **solo el gateway** y no cambia la configuración
de radio de los nodos. Más detalles y fuentes en la guía del proyecto.

## Solicitar auxilio

El **pulsador 2 (GPIO8)** o el comando serial `u` solicita rescate: activa el
buzzer y envía el aviso al gateway y Arduino Cloud. Incluye las coordenadas si
están disponibles; de lo contrario, envía primero la solicitud y añade la
ubicación cuando el GPS consiga señal. El aviso distingue las coordenadas
actuales de la última ubicación conocida. El pulsador 1 o `c` cancela la alarma.
El comando `g` conserva la consulta de ubicación sin solicitar auxilio.

Para habilitar esta función, carga primero el firmware actualizado del gateway
y después el de cada nodo con su `NODO_ID` correspondiente.

## Sensibilidad de caídas por serial (nodo)

Con el firmware actualizado en el ESP32-C3, envía un carácter desde el monitor serial:

- `s`: consultar el perfil activo y todos sus umbrales.
- `6`: sensibilidad **BAJA** (umbrales más estrictos).
- `7`: sensibilidad **MEDIA** (valores originales, predeterminados).
- `8`: sensibilidad **ALTA** (umbrales más permisivos).
- `3`: ver el MPU6050, el estado del detector y los umbrales activos.

El perfil se aplica al detector y se guarda en la memoria del nodo para el siguiente
reinicio. Solo se permite cambiarlo con el detector en estado `NORMAL`; durante una
posible caída, verificación, alerta o rearme, el comando se rechaza.
Se admite cualquier terminación de línea (ninguna, LF o CRLF).

Este ajuste selecciona perfiles de sensibilidad. La calibración del MPU6050 sigue
siendo automática al encender: mantén el dispositivo inmóvil durante ese proceso.

## Niveles del MAX30102 por serial (nodo)

El sensor mantiene una ventana de 100 muestras a 100 Hz; el nivel cambia el brillo
de los LED, el promedio de muestras, el rango del ADC y el umbral de detección de
dedo, y se guarda para el siguiente reinicio:

- `9`: **SUAVE** (dedo fino o poca perfusión): brillo 120, 8 muestras, rango 8192 nA, dedo IR ≥ 8000.
- `0`: **NORMAL** (predeterminado): brillo 60, 4 muestras, rango 4096 nA, dedo IR ≥ 10000.
- `f`: **FUERTE** (dedo grueso o mucha luz ambiente): brillo 200, 2 muestras, rango 16384 nA, dedo IR ≥ 15000.
- `s`: consultar el nivel activo y los límites.

Después del algoritmo se descartan las lecturas fuera de **40–180 BPM** y
**85–100 % de SpO₂**: el monitor las marca como `(FUERA DE RANGO)` y por LoRa se
envían como `NA`.

## Pruebas rápidas

Desde la raíz del proyecto, con PowerShell y `g++` disponible:

```powershell
.\pruebas\verificar_lora.ps1
.\pruebas\verificar_gateway.ps1
.\pruebas\verificar_calibracion.ps1
.\pruebas\verificar_senal.ps1
```

## Compilación por CLI (opcional)

La prueba `verificar_senal.ps1` también requiere Node.js para verificar los indicadores web.

```powershell
& 'C:\Program Files\Arduino\resources\app\lib\backend\resources\arduino-cli.exe' compile --fqbn esp8266:esp8266:d1_mini 'firmware\Gateway_ESP8266_Diagnostico'
```

La guía detallada está en `documentacion/GUIA_NODO_GATEWAY.md`.

`.verificacion/` y `pruebas/WiFiTest/` pueden contener copias locales de `arduino_secrets.h`; no las compartas.
