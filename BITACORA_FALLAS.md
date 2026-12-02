# MouseBot: bitácora de fallas y arreglos

Sesión de prueba del hardware: noche del 23 al 24 de noviembre de 2026, horas antes de la revisión
final (24/11, 08:00). Es la primera vez que el robot se prueba con el hardware real.

## Resumen rápido

| # | Falla | Causa | Estado |
|---|---|---|---|
| 1 | La PC no reconocía el Arduino | Cable USB que solo carga | ✅ Arreglado (otro cable) |
| 2 | Sensor derecho muy caliente y la placa se colgaba | Cortocircuito en el conector ICSP: 5 V metidos en D11/D12 | ✅ Arreglado |
| 3 | Sensor derecho dañado | Se quemó por el cortocircuito de la falla 2 | ✅ Reemplazado por uno nuevo |
| 4 | El sensor derecho nuevo no medía | Cables Trig y Echo cruzados | ✅ Arreglado (cables intercambiados) |
| 5 | El sensor izquierdo original no medía | Sensor muerto (se probó en otra posición) | ⚠️ Sin repuesto: hay que comprar uno |
| 6 | Motores sin fuerza / la placa se colgaba al arrancarlos | Pilas descargadas | ✅ Arreglado (pilas cargadas) |
| 7 | Los motores no giraban, LED rojo del L298N apagado | Falso contacto en el cable VIN → 12V (dos cables empalmados) | ⚠️ Funciona moviéndolo; hay que cambiarlo por un cable único y corto |
| 8 | Las ruedas giran al revés y del lado opuesto | Motores conectados a la salida del otro lado y con polaridad invertida | ✅ Corregido en el código (pines intercambiados) |

## Detalle de cada falla

### 1. La PC no reconocía el Arduino
- **Síntoma:** Windows mostraba «Dispositivo USB desconocido (Error de solicitud de descriptor de dispositivo)» y no aparecía ningún puerto COM.
- **Causa:** el cable USB era de los que solo cargan.
- **Arreglo:** otro cable. Ahora aparece como **Arduino UNO en COM3**.
- **Dato:** la placa es un **Arduino UNO original** (VID 2341, PID 0043), no un clon CH340 como decía el CLAUDE.md. No necesita driver.

### 2. Cortocircuito en el ICSP
- **Síntoma:** el sensor derecho se calentaba mucho, ningún motor giraba y el programa se colgaba al arrancar el primer motor.
- **Diagnóstico:** con el programa `Diag_Laterales`, los pines D11 y D12 leían **1 (5 V) en reposo**, cuando tendrían que leer 0.
- **Causa:** D11 y D12 son los mismos pines que salen por el **ICSP**, que es justo donde está conectado el sensor frontal. Un cable estaba corrido o tocaba dos pines, y metía 5 V en D11/D12. Cuando el programa ponía D11 en LOW, eso formaba un cortocircuito.
- **Arreglo:** se revisó el ICSP. El frontal va **solo al pin 2 (5V) y al pin 6 (GND)**.
  ```
  MISO (D12)  ●1  2●  5V      <- VCC del sensor frontal
  SCK  (D13)  ●3  4●  MOSI (D11)
  RESET       ●5  6●  GND     <- GND del sensor frontal
  ```
- **Lección:** el pin 5V del ICSP está pegado a D11 y D12. Hay que tener mucho cuidado ahí.

### 3. Sensor derecho quemado
- **Causa:** el cortocircuito de la falla 2.
- **Arreglo:** se cambió por un HC-SR04 nuevo.

### 4. Sensor derecho nuevo con Trig y Echo cruzados
- **Diagnóstico:** `Diag_Laterales` prueba los pines tal como están y también intercambiados. Con el cableado normal daba -1 y con el cruzado medía bien (140 a 399 mm).
- **Arreglo:** se intercambiaron los dos cables en el sensor. Ahora Trig va a **D11** y Echo a **D12**, como dice el plan. **No se cambió el código.**

### 5. Sensor izquierdo original muerto
- **Diagnóstico:** daba -1 casi siempre. Se lo cambió a la posición del frente y siguió fallando, mientras que el sensor bueno, puesto a la izquierda, midió bien. O sea, la falla viaja con el sensor: **los cables y la alimentación por IOREF están bien**.
- **Estado:** no hay repuesto. Hay que comprar un HC-SR04.
- **Plan si no se consigue a tiempo:** poner los dos sensores buenos en el **frente** y la **derecha**, y en el código agregar `#define USE_LEFT 0` para ignorar el izquierdo. El frontal corrige el mapa solo: si el robot cree que hay paso a la izquierda, gira, ve la pared y la anota con `setWall`.

### 6. Pilas descargadas
- **Síntoma:** la secuencia de motores se colgaba en «Los dos adelante».
- **Arreglo:** pilas 18650 recién cargadas. Con eso la secuencia se completa sin colgarse.
- **Ojo:** el robot necesita **pilas bien cargadas**. Además, los giros por tiempo (`T_TURN90`) cambian según la carga de las pilas.

### 7. Falso contacto en el cable VIN → 12V del L298N
- **Síntoma:** los motores no giraban ni siquiera a fondo (`VEL = 255`). El LED rojo del L298N estaba apagado, y al prender las pilas solo daba un parpadeo.
- **Causa:** el cable de VIN del UNO al borne 12V del L298N es **largo y está hecho de dos cables empalmados**. Hace contacto a medias.
- **Arreglo provisorio:** moverlo de posición. Así funciona, pero es frágil y puede cortarse en plena competencia.
- **Arreglo definitivo (pendiente):** cambiarlo por **un solo cable corto**. Pelar unos 5 mm de cobre y apretar firme en el borne, para que el tornillo agarre el cobre y no el plástico.
- **Dónde está VIN:** es el último pin de la fila POWER del UNO, al lado del A0. El orden es: (vacío), IOREF, RESET, 3.3V, 5V, GND, GND, **VIN**.

### 8. Motores invertidos (corregido en el código)
**Confirmado con `Prueba_Motores` y fotos:** el Motor A (OUT1/OUT2) es la rueda **derecha** y el Motor B
(OUT3/OUT4) es la **izquierda**, y los dos giran al revés. **Arreglo elegido: por código, sin tocar cables.**
En `MouseBot.ino` y `MouseBot_Prueba.ino`: `ENA=6, IN1=8, IN2=7` (motor izquierdo) y
`ENB=5, IN3=4, IN4=2` (motor derecho). El resto del código no cambia.

Prueba original con la que se detectó:
Esto es lo que se vio con el programa `MouseBot_Prueba`:

| Orden del programa | Qué se esperaba | Qué pasó |
|---|---|---|
| Izquierdo adelante | Rueda izquierda adelante | **Rueda derecha atrás** |
| Derecho adelante | Rueda derecha adelante | **Rueda izquierda atrás** |
| Los dos adelante | Las dos adelante | **Las dos atrás** |
| Girar a la derecha | Izquierda adelante, derecha atrás | Derecha atrás, izquierda adelante |

- **Causa:** los motores están **cambiados de lado** (el de OUT1/OUT2 es el derecho) y además **con la polaridad invertida**.
- **Arreglo propuesto, sin tocar el código:** dar vuelta el orden de los 4 cables de los motores en la bornera del L298N.
  - El cable que está en OUT1 pasa a **OUT4**.
  - El de OUT2 pasa a **OUT3**.
  - El de OUT3 pasa a **OUT2**.
  - El de OUT4 pasa a **OUT1**.
- **Antes de hacerlo:** confirmar que «adelante» quiere decir hacia donde mira el **sensor frontal**. Si se miró el robot desde el otro lado, el diagnóstico cambia.

## Cambios en el código

| Archivo | Cambio | Por qué |
|---|---|---|
| `MouseBot_Prueba.ino` | `VEL` de 150 a **255** | El L298N se queda con ~2 V. Con 150, a los motores TT les llegaban ~2,8 V y no arrancaban |
| `Diag_Laterales/Diag_Laterales.ino` | **Nuevo** | Diagnóstico de sensores: nivel de los pines en reposo y medición con el cableado normal y cruzado. No mueve los motores |
| `MouseBot_Prueba.ino` | Pines de motores corregidos: `ENA=6, IN1=8, IN2=7, ENB=5, IN3=4, IN4=2` | Falla 8. **Verificado:** los 4 pasos giran bien |
| `MouseBot.ino` | Los mismos pines corregidos | Falla 8 |
| `MouseBot.ino` | `PWM_BASE` de 150 a **200**, `PWM_TURN` de 140 a **200** | Con 150 los motores no arrancaban |
| `MouseBot.ino` | `T_CELL` de 620 a **470**, `T_TURN90` de 330 a **230** | Ajuste por regla de tres a la nueva velocidad. **Son estimados: hay que calibrarlos** |
| `MouseBot.ino` | Nuevo `#define USE_LEFT 0` | Ignora el sensor izquierdo (sin repuesto). Con `1` lo vuelve a usar |
| `Calibracion/Calibracion.ino` | **Nuevo** (compila, todavía sin probar) | Avanza 3 celdas por tiempo, hace 4 giros a la derecha y 4 a la izquierda. Sirve para ajustar `T_CELL`, `TRIM` y `T_TURN90` |
| `Prueba_Motores/Prueba_Motores.ino` | **Nuevo** | Prueba larga por canal del L298N (A y B, 3 s por paso). **Usa los pines originales, sin corregir**: sirve para identificar los canales, no para ver «izquierdo/derecho» |

Todo compila. Lo último que quedó cargado en la placa es `MouseBot_Prueba` (corregido).

## Riesgos que quedan en `MouseBot.ino`
1. **Nada se calibró con el robot real**: `TRIM`, `T_CELL`, `T_TURN90`, `KP` y `KD` son estimados. Es el riesgo más grande.
2. **La geometría del laberinto no se midió**: `N = 16`, `CELL_MM = 180` y `WALL_MM = 10` son los valores por defecto. De esto dependen todas las distancias de los sensores.
3. **El cable de 12V** sigue siendo el empalmado (falla 7).
4. **Alimentación:** toda la corriente de los motores pasa por el diodo del jack del UNO, que hace perder ~0,7 V y aguanta alrededor de 1 A. La mejora sería llevar el + del portapilas directo al borne 12V del L298N y alimentar el UNO desde el 5V del L298N. Es un cambio de cableado, así que conviene hacerlo con calma.

## DÓNDE NOS QUEDAMOS (24/11/2026, madrugada)

**Estado:** placa, motores y sensores derecho e izquierdo funcionan. El sensor del **frente** es el muerto.
El código del laberinto está listo para calibrar.

**Para seguir, en este orden:**
1. **Hardware:**
   - Cambiar el cable empalmado VIN → 12V por **un solo cable corto** (falla 7).
   - **Poner el sensor bueno de la izquierda en el FRENTE.** Sin el frontal el robot no puede andar.
   - Si se compra un HC-SR04 nuevo, ponerlo a la izquierda y en `MouseBot.ino` cambiar `USE_LEFT` a `1`. Comprobarlo con `Diag_Laterales`.
2. **Medir el laberinto:** celdas por lado (`N`), celda de centro a centro (`CELL_MM`) y grosor de pared (`WALL_MM`).
3. **Calibrar en el piso** con `Calibracion.ino`, con pilas recién cargadas y ~1 m libre:
   - Ajustar `T_CELL` hasta que avance exactamente 3 celdas.
   - Ajustar `TRIM` hasta que vaya recto.
   - Ajustar `T_TURN90` hasta que 4 giros den la vuelta completa.
   - Copiar los valores a `MouseBot.ino`.
4. **Probar los sensores dentro del laberinto:** `MouseBot.ino` con `SERIAL_DEBUG 1` y el robot centrado en una celda con pared adelante. Con celdas de 180 debería leer F≈31 y D≈42.
5. **Cargar `MouseBot.ino`**, borrar el mapa (mano tapando el frontal al presionar RESET) y hacer una corrida completa. Ajustar `KP`/`KD` si zigzaguea.
6. Llevar **pilas cargadas** a la competencia: los giros por tiempo cambian con la batería.

**Ojo con el horario:** la revisión final es a las **08:00 del 24/11** y después no se permiten cambios.

## Versión para la competencia (24/11/2026)
Sin tiempo para calibrar, se cambió a `MouseBot_Final.ino`: un **seguidor de pared derecha** que solo usa el sensor frontal y el derecho.
No necesita medir celdas. Lo único que conviene ajustar en la pista es `T_TURN90`. Compila: 3368 bytes.

## Herramientas
- arduino-cli: `G:\Desarrollo\Herramientas\arduino-cli\arduino-cli.exe` (movido el 2026-12-02 desde `G:\Desarrollo\arduino-cli`), con el núcleo `arduino:avr 1.8.8`.
- Compilar: `arduino-cli compile --fqbn arduino:avr:uno <carpeta>`
- Cargar: `arduino-cli upload --fqbn arduino:avr:uno -p COM3 <carpeta>`
