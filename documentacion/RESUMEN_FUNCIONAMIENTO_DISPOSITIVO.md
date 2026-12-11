# Resumen del funcionamiento del dispositivo

## ¿Que hace?

El proyecto monitorea a una persona mediante un nodo portable. El nodo toma
lecturas de movimiento, estima pulso y SpO2, obtiene ubicacion GPS cuando esta
disponible y envia sus datos por LoRa a un gateway. Si el detector confirma una
posible caida, activa un buzzer y comunica el evento. El gateway recibe los
paquetes, actualiza el estado de cada nodo y puede mostrarlo en su panel web y
publicarlo en Arduino Cloud.

Es un prototipo de monitoreo y aviso. No sustituye atencion medica, supervision
ni un sistema de seguridad certificado.

## Partes principales

| Parte | Funcion |
| --- | --- |
| **Nodo ESP32-C3** | Lee los sensores, ejecuta la deteccion de caidas, controla el buzzer y los pulsadores, y envia datos. |
| **MPU6050** | Mide aceleracion y giro. Sus lecturas alimentan el algoritmo de caidas. |
| **MAX30102** | Proporciona señales opticas usadas para estimar pulso y SpO2. Estos valores son complementarios: no deciden si hubo una caida. |
| **GPS NEO-7M** | Proporciona coordenadas cuando obtiene una posicion valida. No interviene en la deteccion de caidas. |
| **Radio LoRa RYLR498** | Transporta mensajes entre el nodo y el gateway. |
| **Gateway ESP8266 D1 mini** | Recibe y valida mensajes de los nodos, mantiene el estado de cada uno y sirve el panel web. Con Wi-Fi y credenciales configuradas, tambien publica datos en Arduino Cloud. |

```mermaid
flowchart LR
  MPU[MPU6050: movimiento] --> N[Nodo ESP32-C3]
  MAX[MAX30102: pulso y SpO2] --> N
  GPS[GPS: ubicacion] --> N
  N --> A[Detector y alerta sonora]
  N --> R1[Radio LoRa del nodo]
  R1 --> R2[Radio LoRa del gateway]
  R2 --> G[Gateway ESP8266]
  G --> W[Panel web local]
  G --> C[Arduino Cloud por Wi-Fi, si se configura]
```

## Como funciona en operacion

1. **Arranque:** el nodo inicializa los sensores y calibra el MPU6050. Durante
   esa calibracion se debe mantener quieto el dispositivo. Si la calibracion
   falla, la deteccion automatica de caidas queda deshabilitada.
2. **Monitoreo:** el nodo lee el movimiento aproximadamente cada 10 ms y procesa
   por separado las muestras del sensor biometrico y del GPS.
3. **Decision:** el detector evalua la secuencia de movimiento, impacto,
   orientacion e inmovilidad. Si confirma una caida, activa la alerta local y
   encola el evento para transmitirlo.
4. **Transmision:** se envia telemetria periodica con una base de 3 segundos,
   ademas de eventos como caida, cancelacion o auxilio. Si no hay posicion GPS
   reciente al solicitar auxilio o generar una alerta, el nodo puede enviar el
   aviso primero y la ubicacion cuando este disponible.
5. **Recepcion:** el gateway valida los paquetes, actualiza por separado los
   datos de D1 y D2 y los presenta en el panel. Si estan configurados el Wi-Fi y
   Arduino Cloud, tambien actualiza esas variables.
6. **Cancelacion y rearme:** se puede cancelar la alarma desde el pulsador 1 o
   con `c` en el monitor serial. Despues el detector espera las condiciones de
   rearme antes de volver al monitoreo normal.

Para entender la **logica exacta, sus estados y umbrales**, consulta
[`ALGORITMO_DETECCION_CAIDAS.md`](./ALGORITMO_DETECCION_CAIDAS.md). Para
instalacion, conexiones, trama LoRa, menus y configuracion de Cloud, consulta
[`GUIA_NODO_GATEWAY.md`](./GUIA_NODO_GATEWAY.md).

## Interaccion con el usuario

- **Pulsador 1 / comando `c`:** cancelar una alarma o una posible caida en
  verificacion.
- **Pulsador 2 / comando `u`:** solicitar auxilio manual; no necesita que el
  algoritmo haya detectado una caida.
- **Comando `t`:** probar una alarma desde el monitor serial del nodo.
- **Comandos `6`, `7`, `8` y `s`:** cambiar o consultar el perfil de sensibilidad
  y sus umbrales; el cambio solo se acepta cuando el detector esta en estado
  normal.

El monitor serial de los nodos y del gateway trabaja a 115200 baudios. El nodo
se identifica como D1 o D2; cada unidad debe tener un identificador distinto.

## Que conviene demostrar y explicar

Para una presentacion, resulta util mostrar el flujo completo:

1. Identificar sensores, nodo, radio y gateway.
2. Mostrar en el monitor serial que los sensores se inicializan y que el MPU6050
   completa su calibracion.
3. Revisar una lectura normal y explicar cual sensor aporta cada dato.
4. Simular o probar el evento de forma controlada y mostrar el cambio de estado,
   el buzzer y la recepcion en el gateway.
5. Explicar que GPS y Cloud dependen de sus condiciones de señal/configuracion;
   LoRa puede transportar el evento localmente sin credenciales de Cloud.

No se deben afirmar tasas de acierto, alcance garantizado ni valor diagnostico
sin mediciones y validacion especificas. Las pruebas de logica del codigo no
demuestran por si solas el rendimiento con personas ni en todas las condiciones
de uso.
