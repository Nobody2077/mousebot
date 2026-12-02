/*
  MOUSEBOT FINAL v2 - Seguidor de pared DERECHA para laberinto ESTRECHO
  Laberinto: pasillos de 15 cm, robot de 12 cm -> ~1,5 cm libres por lado.

  Que cambio respecto de v1 (que "giraba y giraba"):
    - Los giros son de 90 grados POR TIEMPO (T_TURN90). Antes giraba "hasta ver el
      frente libre a 22 cm", y en celdas de 15 cm eso casi nunca pasa -> giraba sin parar.
    - Callejon sin salida = dos giros a la izquierda (no un giro infinito).
    - La distancia a la pared derecha se APRENDE SOLA al arrancar: ponga el robot
      centrado en el pasillo, con pared a la derecha, y presione RESET.
    - Usa la mediana de 3 lecturas: a 1,5 cm el HC-SR04 da lecturas falsas.

  Sensores: FRENTE (Trig A0, Echo A1) y DERECHA (Trig D11, Echo D12).

  REGLAS (mano derecha)
    1. Se abre la derecha -> avanzar media celda, girar 90 a la derecha, entrar al pasillo.
    2. Pared adelante     -> girar 90 a la izquierda. Si sigue habiendo pared, otros 90.
    3. Si no              -> avanzar centrado con la pared derecha.
*/

// ====================== CONFIGURACION ======================
#define SERIAL_DEBUG 0    // 1 = imprime lecturas a 9600 (solo en la mesa)

int PWM_BASE = 200;       // por debajo de ~170 los motores no arrancan
int PWM_SLOW = 180;       // cerca de una pared de frente
int PWM_TURN = 200;
int TRIM     = 0;         // + si se va a la izquierda, - si se va a la derecha (de 5 en 5)

// ---- Lo que hay que ajustar en la pista (en este orden) ----
unsigned int T_TURN90 = 230;  // ms para girar 90. Gira de menos -> subir. De mas -> bajar (de 15 en 15)
unsigned int T_CLEAR  = 200;  // ms de avance antes de doblar a la derecha (media celda de 15 cm)
unsigned int T_ENTER  = 400;  // ms de avance despues de doblar (una celda) para ver la pared nueva

// ---- Distancias en mm (laberinto de 15 cm) ----
const int F_STOP    = 40;     // pared de frente a menos de esto -> frenar y girar
const int F_SLOW    = 120;    // pared de frente a menos de esto -> ir lento
const int SIDE_OPEN = 110;    // derecha mas lejos que esto = hay hueco (el pasillo mide 150)
const int SIDE_DEF  = 30;     // distancia a la pared si no la pudo aprender al arrancar

float KP = 1.5, KD = 2.0;     // zigzaguea -> bajar KP a 1.0. Roza la pared -> subir a 2.0
// ===========================================================

const uint8_t ENA = 6, IN1 = 8, IN2 = 7, ENB = 5, IN3 = 4, IN4 = 2;
const uint8_t TRIG_F = A0, ECHO_F = A1, TRIG_R = 11, ECHO_R = 12;
const uint8_t LED = 13;
int sideSet = SIDE_DEF;       // distancia a la pared derecha con el robot centrado (se aprende)

// ---- Motores: -255..255, positivo = adelante ----
void setMotors(int left, int right) {
  left = constrain(left, -255, 255); right = constrain(right, -255, 255);
  digitalWrite(IN1, left > 0);  digitalWrite(IN2, left < 0);
  digitalWrite(IN3, right > 0); digitalWrite(IN4, right < 0);
  analogWrite(ENA, abs(left)); analogWrite(ENB, abs(right));
}
void brake() {
  digitalWrite(IN1, HIGH); digitalWrite(IN2, HIGH);
  digitalWrite(IN3, HIGH); digitalWrite(IN4, HIGH);
  analogWrite(ENA, 255); analogWrite(ENB, 255);
  delay(60);
  setMotors(0, 0);
  delay(40);
}

// ---- Ultrasonido ----
int readMM(uint8_t trig, uint8_t echo) {
  digitalWrite(trig, LOW);  delayMicroseconds(3);
  digitalWrite(trig, HIGH); delayMicroseconds(10);
  digitalWrite(trig, LOW);
  unsigned long us = pulseIn(echo, HIGH, 6000UL);      // ~1 m maximo
  if (us == 0) {
    unsigned long t = millis();
    while (digitalRead(echo) && millis() - t < 40) {}
    return 999;
  }
  delay(2);
  return (int)(us * 0.1715f);
}
int med3(uint8_t trig, uint8_t echo) {
  int a = readMM(trig, echo), b = readMM(trig, echo), c = readMM(trig, echo);
  if (a > b) { int t = a; a = b; b = t; }
  if (b > c) { int t = b; b = c; c = t; }
  if (a > b) { int t = a; a = b; b = t; }
  return b;
}

// ---- Movimientos ----
void turn90(int dir) {                 // +1 derecha, -1 izquierda
  brake();
  setMotors(dir * PWM_TURN, -dir * PWM_TURN);
  delay(T_TURN90);
  brake();
}
void straightFor(unsigned int ms) {    // recto, pero frena si aparece pared adelante
  unsigned long t0 = millis();
  setMotors(PWM_SLOW + TRIM, PWM_SLOW - TRIM);
  while (millis() - t0 < ms) {
    if (readMM(TRIG_F, ECHO_F) < F_STOP) break;
  }
  brake();
}

int prevErr = 0;
uint8_t openCount = 0;

void setup() {
  pinMode(ENA, OUTPUT); pinMode(IN1, OUTPUT); pinMode(IN2, OUTPUT);
  pinMode(ENB, OUTPUT); pinMode(IN3, OUTPUT); pinMode(IN4, OUTPUT);
  pinMode(TRIG_F, OUTPUT); pinMode(ECHO_F, INPUT);
  pinMode(TRIG_R, OUTPUT); pinMode(ECHO_R, INPUT);
  pinMode(LED, OUTPUT);
  setMotors(0, 0);
#if SERIAL_DEBUG
  Serial.begin(9600);
#endif
  for (uint8_t i = 0; i < 6; i++) {    // cuenta regresiva de 3 s
    digitalWrite(LED, HIGH); delay(250); digitalWrite(LED, LOW); delay(250);
  }
  // Aprender la distancia a la pared derecha (robot centrado en el pasillo)
  int s = med3(TRIG_R, ECHO_R);
  if (s >= 8 && s < SIDE_OPEN - 20) sideSet = s;
  else for (uint8_t i = 0; i < 3; i++) {                 // 3 destellos rapidos = no la aprendio
    digitalWrite(LED, HIGH); delay(80); digitalWrite(LED, LOW); delay(80);
  }
#if SERIAL_DEBUG
  Serial.print(F("sideSet=")); Serial.println(sideSet);
#endif
  digitalWrite(LED, HIGH);
}

void loop() {
  int f = med3(TRIG_F, ECHO_F);
  int s = med3(TRIG_R, ECHO_R);
  if (s < 8) s = sideSet;              // lectura imposible (pegado): tratar como "en su lugar"
#if SERIAL_DEBUG
  Serial.print(F("F=")); Serial.print(f); Serial.print(F(" D=")); Serial.println(s);
#endif

  // Regla 1: se abrio la derecha (2 veces seguidas, para no doblar por una lectura falsa)
  if (s > SIDE_OPEN) {
    if (++openCount >= 2) {
      straightFor(T_CLEAR);
      turn90(+1);
      straightFor(T_ENTER);
      openCount = 0; prevErr = 0;
      return;
    }
  } else openCount = 0;

  // Regla 2: pared adelante -> izquierda; si sigue la pared, otra vez (callejon = media vuelta)
  if (f < F_STOP) {
    turn90(-1);
    if (med3(TRIG_F, ECHO_F) < F_STOP + 30) turn90(-1);
    prevErr = 0;
    return;
  }

  // Regla 3: avanzar centrado con la pared derecha
  int err = (s > SIDE_OPEN) ? 0 : constrain(s - sideSet, -25, 25);   // > 0 = lejos -> acercarse
  int steer = constrain((int)(KP * err + KD * (err - prevErr)), -50, 50);
  prevErr = err;
  int base = (f < F_SLOW) ? PWM_SLOW : PWM_BASE;
  setMotors(base + TRIM + steer, base - TRIM - steer);   // steer > 0 = girar a la derecha
}
