# MouseBot · Robot de laberinto con Arduino

Robot autónomo que recorre un laberinto, armado y programado por mí para la competencia **MOUSEBOT**
(categoría laberinto, El Alto, noviembre de 2026). Arduino UNO, driver L298N, dos motores TT y sensores
ultrasónicos HC-SR04, montado sobre un chasis de cartón hecho a mano.

<p align="center">
  <img src="fotos/01-robot-lateral.jpg" width="32%" alt="MouseBot de lado: sensor HC-SR04 al frente y driver L298N arriba">
  <img src="fotos/02-robot-encendido.jpg" width="32%" alt="MouseBot encendido, con el driver L298N y el Arduino conectados">
  <img src="fotos/04-robot-frente.jpg" width="32%" alt="MouseBot de frente">
</p>

## Dos programas, dos estrategias

| Programa | Estrategia | Cuándo usarlo |
|---|---|---|
| `MouseBot/MouseBot.ino` | **Flood fill**: explora, guarda el mapa en la **EEPROM** y en cada intento va más directo a la meta (2×2 del centro). | Laberinto grande, con tiempo para calibrar. |
| `MouseBot_Final/MouseBot_Final.ino` | **Seguidor de pared derecha** con control **PD** (mediana de 3 lecturas para filtrar el ruido del sensor). Aprende sola la distancia a la pared al arrancar. | La versión de la competencia: pasillos de 15 cm con un robot de 12 cm. |

Programas de apoyo: `MouseBot_Prueba` (motores y sensores por el monitor serie), `Prueba_Motores`,
`Diag_Laterales` (sensores laterales) y `Calibracion` (tiempos de avance y de giro de 90°).

## Hardware

- Arduino UNO R3 · driver L298N con velocidad por PWM (puentes ENA/ENB quitados).
- 2 motores TT con ruedas de 65 mm y rueda loca atrás. Sin encoders: los giros se calibran por tiempo.
- 3 HC-SR04: frente (A0/A1), izquierda (A2/A3) y derecha (D11/D12).
- 2 baterías 18650 (7,4 V). Sin botones: cada intento arranca con el **RESET** del UNO y el LED de la placa
  hace la cuenta regresiva.

## Lo que aprendí (bitácora de fallas)

El robot se probó por primera vez la noche antes de la competencia. En [`BITACORA_FALLAS.md`](BITACORA_FALLAS.md)
están las fallas reales y cómo se resolvió cada una, por ejemplo:

- **Motores cruzados y con la polaridad invertida:** se corrigió en el código, sin recablear.
- **Un cortocircuito en el conector ICSP** quemó un sensor: se encontró el pin mal puesto y se reemplazó el sensor.
- **Sensores sin repuesto:** el código permite apagar el sensor izquierdo (`USE_LEFT 0`) y seguir con dos.
- **Giraba sin parar** en pasillos de 15 cm: los giros pasaron a ser por tiempo (`T_TURN90`) en lugar de
  «girar hasta ver el frente libre».
- **Lecturas falsas a 1,5 cm de la pared:** mediana de 3 lecturas.

## Bocetos del caparazón

Diseñé cuatro caparazones de cartulina negra en un visor 3D, con medidas para que el robot siga girando
dentro del pasillo. El favorito es el **ratón completo**:

<p align="center">
  <img src="fotos/05-boceto-caparazon.jpg" width="45%" alt="Boceto 3D del caparazón con forma de ratón">
  <img src="fotos/03-robot-mesa.jpg" width="45%" alt="MouseBot en la mesa de trabajo">
</p>

## Cómo cargarlo

1. Abrir la carpeta del programa en el IDE de Arduino (cada `.ino` va en una carpeta con su mismo nombre).
2. Placa **Arduino UNO**, el puerto COM que corresponda, y **Subir**.
3. Para ver lecturas: poner `SERIAL_DEBUG` en `1` y abrir el monitor serie a 9600.

**Tecnologías:** Arduino (C++) · L298N · HC-SR04 · PWM · control PD · flood fill · EEPROM
