# Algoritmo de deteccion de caidas

## Resumen

El nodo ESP32-C3 detecta caidas con un algoritmo determinista de umbrales y una
maquina de estados. Lee acelerometro y giroscopio del MPU6050, busca una secuencia
de caida libre e impacto o un impacto fuerte, y confirma el evento si despues hay
inmovilidad y, segun la ruta, un cambio de orientacion. No es un modelo de
inteligencia artificial.

La implementacion principal esta en
[`DetectorCaidas.cpp`](../firmware/Nodo_ESP32C3_Diagnostico/DetectorCaidas.cpp);
los estados y datos estan en
[`EstadoNodo.h`](../firmware/Nodo_ESP32C3_Diagnostico/EstadoNodo.h), los umbrales
en [`ConfigNodo.h`](../firmware/Nodo_ESP32C3_Diagnostico/ConfigNodo.h) y los
perfiles en
[`CalibracionNodo.cpp`](../firmware/Nodo_ESP32C3_Diagnostico/CalibracionNodo.cpp).

## Flujo de datos

1. Al iniciar, el nodo carga el perfil de sensibilidad guardado; si no hay uno
   valido, usa **MEDIO**.
2. Inicializa el MPU6050 y lo calibra con 300 lecturas, separadas por 10 ms,
   mientras el dispositivo debe permanecer inmovil. La calibracion comprueba que
   la magnitud de aceleracion promedio este entre 0.8 y 1.2 g, que su variacion
   sea como maximo 0.15 g y que el giro maximo no exceda 20 grados/s. Si no se
   cumplen esas condiciones, el sensor se marca como no disponible y la
   deteccion queda deshabilitada.
3. La calibracion calcula una escala para el acelerometro, offsets del
   giroscopio y el vector inicial de referencia de orientacion.
4. Durante la operacion, `leerMPU6050()` toma una muestra como maximo cada
   **10 ms**. Convierte la aceleracion a m/s2, corrige el giroscopio y calcula:

   - Magnitud de aceleracion: `sqrt(ax² + ay² + az²) / 9.80665`, en **g**.
   - Magnitud de velocidad angular: `sqrt(gx² + gy² + gz²)`, en **grados/s**.
   - Roll y pitch, usados para diagnostico; la confirmacion de caida usa el
     angulo entre vectores, no roll/pitch directamente.

5. Cada muestra procesada llama a `detectarCaida()`.

El MPU6050 se configura en rango de aceleracion de ±16 g, rango de giroscopio de
±500 grados/s y filtro de 44 Hz. La frecuencia efectiva de ejecucion depende
tambien del ciclo principal del firmware.

## Estados y reglas de transicion

| Estado | Funcion y transicion |
| --- | --- |
| `NORMAL` | Vigila aceleracion. Si baja del umbral de caida libre, pasa a `POSIBLE_CAIDA`. Si no, un impacto fuerte pasa directamente a `VERIFICANDO`. En reposo actualiza lentamente el vector de orientacion de referencia. |
| `POSIBLE_CAIDA` | Espera un impacto de al menos el umbral normal dentro de la ventana de impacto. Si vence la ventana antes del impacto, vuelve a `NORMAL` y descarta la caida libre. |
| `VERIFICANDO` | Tras el impacto, busca reposo continuo. Cuando se alcanza el tiempo de inmovilidad, confirma si hubo caida libre o si el cambio de orientacion supera el umbral. Si vence la ventana de confirmacion, descarta el evento. |
| `ALERTA` | Mantiene la alarma hasta que se cancele. El buzzer se enciende y apaga alternadamente cada 250 ms. |
| `REARMANDO` | Despues de cancelar, espera al menos 3 s y que el sensor vuelva a estar en reposo. Actualiza la referencia de orientacion y vuelve a `NORMAL`. |

### Criterio de reposo y orientacion

Una muestra cuenta como reposo cuando se cumplen simultaneamente estas
condiciones:

- La magnitud de aceleracion esta entre `reposoMin` y `reposoMax` (incluidos).
- La velocidad angular total es menor que `giroReposo`.

El cambio de orientacion se calcula como el angulo entre el vector actual del
acelerometro y el vector de referencia:

```text
angulo = acos((actual · referencia) / (|actual| * |referencia|))
```

El coseno se limita al intervalo [-1, 1] antes de aplicar `acos`. La referencia
se adapta durante el reposo normal con un promedio exponencial: 95 % del valor
previo y 5 % de la muestra actual. Al rearmar, se reemplaza por la muestra
actual.

### Dos rutas para confirmar

1. **Caida libre + impacto:** la aceleracion cae por debajo del umbral de caida
   libre; dentro de la ventana correspondiente aparece un impacto de al menos el
   umbral `impacto`; despues se mantiene en reposo durante `tiempoInmovilidad`.
   Esta ruta no exige un cambio adicional de orientacion.
2. **Impacto fuerte sin caida libre previa:** en `NORMAL`, la aceleracion alcanza
   `impactoFuerte`; en `VERIFICANDO` se exige reposo durante
   `tiempoInmovilidad` y un cambio de orientacion de al menos `inclinacion`.

El reposo debe mantenerse sin interrupciones: si una muestra deja de cumplirlo,
el temporizador de inmovilidad se reinicia. La ventana de confirmacion empieza
al registrar el impacto.

## Perfiles de sensibilidad

Los valores se definen en
[`CalibracionNodo.cpp`](../firmware/Nodo_ESP32C3_Diagnostico/CalibracionNodo.cpp).
Las aceleraciones estan expresadas en g, los angulos en grados, el giro en
grados/s y los tiempos en milisegundos.

| Perfil | Caida libre `<` | Impacto `>=` | Impacto fuerte `>=` | Inclinacion `>=` | Giro en reposo `<` | Rango de reposo | Ventana impacto | Confirmacion | Inmovilidad |
| --- | ---: | ---: | ---: | ---: | ---: | ---: | ---: | ---: | ---: |
| BAJO | 0.45 | 3.00 | 3.80 | 50 | 15 | 0.90–1.10 | 600 | 2500 | 800 |
| MEDIO (predeterminado) | 0.60 | 2.60 | 3.20 | 35 | 25 | 0.85–1.15 | 800 | 3000 | 600 |
| ALTO | 0.75 | 2.20 | 2.80 | 25 | 35 | 0.75–1.25 | 1000 | 3500 | 450 |

**BAJO** requiere condiciones mas estrictas y reduce la sensibilidad;
**ALTO** hace mas permisivos los umbrales para detectar mas eventos, con el
posible costo de mas falsas alarmas. Esos nombres describen la configuracion,
no una garantia de deteccion.

En el monitor serial del nodo, `6`, `7` y `8` seleccionan BAJO, MEDIO y ALTO;
`s` muestra perfil y umbrales. El cambio se guarda en memoria persistente y
solo se acepta cuando el detector esta en `NORMAL` y no hay una alerta activa.

## Alerta, cancelacion y envio

Al confirmar una caida, el nodo activa el buzzer, cambia a `ALERTA` y encola el
evento `CAIDA` para LoRa. Si no hay una ubicacion GPS reciente, solicita una
posicion. La alerta permanece activa hasta cancelarse; el pulsador 1 o el comando
serial `c` cancelan tambien una posible caida o una verificacion en curso y
ponen el sistema en rearme.

El pulsador 2 o el comando `u` solicitan auxilio manual inmediatamente
(`SOS`), independientemente de la deteccion automatica. `t` permite probar una
alarma automatica desde el monitor serial. La logica de deteccion reside en el
nodo; LoRa transporta el evento al gateway.

## Limites e interpretacion

- Es una heuristica basada en umbrales y en el MPU6050; la colocacion del sensor,
  el movimiento de la persona y la calibracion afectan el resultado.
- Un movimiento brusco puede parecer una caida; una caida que no produzca la
  secuencia de aceleracion, impacto, reposo y orientacion esperada puede no ser
  detectada.
- La deteccion automatica no sustituye supervision ni un dispositivo medico o
  de seguridad certificado. Los umbrales deben validarse con el montaje y las
  personas previstas, priorizando pruebas controladas y seguras.

## Pruebas relacionadas

[`pruebas/verificar_calibracion.ps1`](../pruebas/verificar_calibracion.ps1)
compila y ejecuta pruebas de host para ambos IDs de nodo. Los casos cubren
umbrales y perfiles, caida libre seguida de impacto, impacto fuerte con cambio
de orientacion, descarte por timeout, rearme, persistencia de sensibilidad y
activacion/cancelacion de alarmas.
