/*
  MOUSEBOT - Categoria Laberinto (UNIFRANZ El Alto 2026)
  Robot: Arduino UNO (o Nano), L298N, 3x HC-SR04, 2 motores TT, rueda loca.
  Algoritmo: flood fill. Aprende el laberinto y guarda el mapa en EEPROM,
  asi cada intento sale mas rapido que el anterior.

  USO (sin botones: se usa el boton RESET del propio UNO)
    - Poner el robot en la celda de salida mirando al "norte" y presionar RESET.
      El LED "L" parpadea 3 s (cuenta regresiva) y el robot arranca.
    - Al llegar a la meta se detiene y el LED queda encendido fijo.
      Si se rinde, el LED parpadea rapido sin parar.
    - Para otro intento: devolverlo a la salida y presionar RESET otra vez.
      El mapa queda guardado, asi que cada intento va mas directo.
    - BORRAR EL MAPA (HAGALO SIEMPRE que cambie de laberinto): tape el sensor
      frontal con la mano a 2-4 cm y presione RESET. El LED parpadea muy rapido;
      retire la mano y arranca la cuenta regresiva normal.

  PINES (iguales en UNO y Nano)
    L298N : cableado real: motor DERECHO en OUT1/OUT2 (ENA=D5 IN1=D2 IN2=D4)
                           motor IZQUIERDO en OUT3/OUT4 (ENB=D6 IN3=D7 IN4=D8)
            y los dos con la polaridad al reves. Se corrige en el codigo (ver "Pines de motores").
    HC-SR04 frente   : Trig=A0  Echo=A1
    HC-SR04 izquierda: Trig=A2  Echo=A3
    HC-SR04 derecha  : Trig=D11 Echo=D12
    LED=D13 (el LED "L" de la placa)
    5V de los sensores: frontal=ICSP 5V, izquierdo=IOREF, derecho=5V
    Energia: cable del portapilas directo al jack del UNO; VIN -> 12V del L298N
    (Opcional MPU6050: SDA=A4 SCL=A5, poner USE_GYRO en 1)
*/

// ====================== CONFIGURACION ======================
#define N 16              // celdas por lado del laberinto (hasta 18). Contarlas antes de la prueba
// Meta: por defecto el cuadro de 2x2 del centro. Las coordenadas se cuentan desde la
// salida, que es (0,0): x = columnas hacia la derecha, y = filas hacia adelante.
#define GOAL_X (N / 2 - 1)
#define GOAL_Y (N / 2 - 1)
#define GOAL_SIZE 2       // 2 = meta de 2x2, 1 = una sola celda
#define USE_GYRO 0        // 1 si agrega un MPU6050 (giros mucho mas exactos)
#define SERIAL_DEBUG 0    // 1 para ver lecturas por el monitor serie (9600)
#define USE_LEFT 0        // 0 = ignorar el sensor izquierdo (sin repuesto el 24/11). 1 = usarlo

// --- Calibracion (ajustar con el robot real, ver guia al final) ---
// El L298N se come ~2 V: con 150 los motores no arrancaban. Subido a 200 (24/11).
int PWM_BASE   = 200;     // velocidad de avance (0-255)
int PWM_TURN   = 200;     // velocidad de giro
int TRIM       = 0;       // + si el robot se desvia a la izquierda, - si se desvia a la derecha
unsigned int T_CELL   = 470;  // ms para avanzar 1 celda a PWM_BASE (ESTIMADO: calibrar)
unsigned int T_TURN90 = 230;  // ms para girar 90 grados a PWM_TURN (ESTIMADO: calibrar)
float KP = 1.2, KD = 3.0;     // correccion para ir centrado entre paredes

// --- Geometria en mm: MEDIR el laberinto y poner aqui sus valores ---
const int CELL_MM = 180;      // de centro a centro de dos paredes paralelas
const int WALL_MM = 10;       // grosor de pared
// Lo siguiente se calcula solo (el frontal esta a 54 mm del eje y los laterales a 43 mm del centro)
const int FRONT_STOP  = CELL_MM / 2 - WALL_MM / 2 - 54;   // lectura frontal con el robot centrado (31 con 180)
const int SIDE_CENTER = CELL_MM / 2 - WALL_MM / 2 - 43;   // lectura lateral con el robot centrado (42 con 180)
const int WALL_SIDE   = SIDE_CENTER + CELL_MM / 3;        // menos que esto = hay pared al costado
const int WALL_FRONT  = FRONT_STOP + CELL_MM / 2;         // menos que esto = hay pared al frente
// ===========================================================

#include <stdint.h>

const uint8_t INF = 255;
uint8_t walls[N][N];          // bit0=N bit1=E bit2=S bit3=O, bit4=visitada
uint8_t dist[N][N];
int8_t px = 0, py = 0;        // celda actual (0,0 = salida)
uint8_t heading = 0;          // 0=N 1=E 2=S 3=O
const int8_t DX[4] = {0, 1, 0, -1};
const int8_t DY[4] = {1, 0, -1, 0};

// ---- funciones de hardware (definidas mas abajo) ----
void hwSense(bool &front, bool &left, bool &right);
bool hwForward();             // avanza 1 celda; false si no pudo (pared)
void hwTurn(int8_t rel);      // +1 derecha, -1 izquierda, 2 media vuelta
void saveMap();
void alertError();

// ====================== LOGICA DEL LABERINTO ======================
bool hasWall(int8_t x, int8_t y, uint8_t d) { return walls[x][y] & (1 << d); }

void setWall(int8_t x, int8_t y, uint8_t d) {
  walls[x][y] |= (1 << d);
  int8_t nx = x + DX[d], ny = y + DY[d];
  if (nx >= 0 && nx < N && ny >= 0 && ny < N) walls[nx][ny] |= (1 << ((d + 2) & 3));
}

void initMaze() {
  for (uint8_t x = 0; x < N; x++)
    for (uint8_t y = 0; y < N; y++) {
      uint8_t w = 0;
      if (y == N - 1) w |= 1;
      if (x == N - 1) w |= 2;
      if (y == 0)     w |= 4;
      if (x == 0)     w |= 8;
      walls[x][y] = w;
    }
}

bool isGoal(int8_t x, int8_t y) {
  return x >= GOAL_X && x < GOAL_X + GOAL_SIZE && y >= GOAL_Y && y < GOAL_Y + GOAL_SIZE;
}

// Inunda distancias desde la meta (toCenter) o desde la salida.
void flood(bool toCenter) {
  for (uint8_t x = 0; x < N; x++)
    for (uint8_t y = 0; y < N; y++)
      dist[x][y] = toCenter ? (isGoal(x, y) ? 0 : INF) : ((x == 0 && y == 0) ? 0 : INF);
  bool changed = true, fwd = true;
  while (changed) {
    changed = false;
    for (int16_t i = 0; i < N * N; i++) {
      int16_t k = fwd ? i : (N * N - 1 - i);
      int8_t x = k / N, y = k % N;
      uint8_t best = dist[x][y];
      for (uint8_t d = 0; d < 4; d++) {
        if (hasWall(x, y, d)) continue;
        uint8_t nd = dist[x + DX[d]][y + DY[d]];
        if (nd < INF - 1 && nd + 1 < best) best = nd + 1;
      }
      if (best < dist[x][y]) { dist[x][y] = best; changed = true; }
    }
    fwd = !fwd;
  }
}

// Mejor direccion: la vecina abierta con menor distancia (prefiere seguir recto).
int8_t bestDir() {
  static const uint8_t order[4] = {0, 1, 3, 2};   // recto, derecha, izquierda, atras
  int8_t best = -1; uint8_t bd = INF;
  for (uint8_t i = 0; i < 4; i++) {
    uint8_t d = (heading + order[i]) & 3;
    if (hasWall(px, py, d)) continue;
    uint8_t nd = dist[px + DX[d]][py + DY[d]];
    if (nd < bd) { bd = nd; best = d; }
  }
  return best;
}

void turnTo(uint8_t d) {
  uint8_t diff = (d - heading) & 3;
  if (diff == 1) hwTurn(1);
  else if (diff == 3) hwTurn(-1);
  else if (diff == 2) hwTurn(2);
  heading = d;
}

void senseCell() {
  bool f, l, r;
  hwSense(f, l, r);
  if (f) setWall(px, py, heading);
  if (l) setWall(px, py, (heading + 3) & 3);
  if (r) setWall(px, py, (heading + 1) & 3);
  walls[px][py] |= 16;
  saveMap();
}

// Navega hasta la meta (toCenter=true) o de vuelta a la salida. Devuelve false si se rinde.
bool runTo(bool toCenter) {
  uint8_t resets = 0;
  while (toCenter ? !isGoal(px, py) : !(px == 0 && py == 0)) {
    senseCell();
    flood(toCenter);
    int8_t d = (dist[px][py] == INF) ? -1 : bestDir();
    if (d < 0) {
      // El mapa quedo "cerrado": alguna lectura falsa puso una pared de mas. Se borra y se reaprende.
      alertError();
      if (++resets > 3) return false;
      initMaze();
      continue;
    }
    turnTo(d);
    if (hwForward()) { px += DX[d]; py += DY[d]; }
    else setWall(px, py, d);   // habia pared: se anota y se recalcula
  }
  walls[px][py] |= 16;
  saveMap();
  return true;
}

#ifndef HOST_TEST
// ====================== HARDWARE ======================
#include <EEPROM.h>
#if USE_GYRO
#include <Wire.h>
#endif

// Pines de motores. Aqui "ENA/IN1/IN2" = motor IZQUIERDO y "ENB/IN3/IN4" = motor DERECHO,
// pero en el robot los motores quedaron cambiados de lado y con la polaridad invertida
// (prueba del 24/11/2026). Por eso el izquierdo usa el canal B del L298N con IN4/IN3 y el
// derecho usa el canal A con IN2/IN1. Si algun dia se recablea como el plan original,
// volver a: ENA=5, IN1=2, IN2=4, ENB=6, IN3=7, IN4=8.
const uint8_t ENA = 6, IN1 = 8, IN2 = 7, ENB = 5, IN3 = 4, IN4 = 2;
const uint8_t TRIG_F = A0, ECHO_F = A1, TRIG_L = A2, ECHO_L = A3, TRIG_R = 11, ECHO_R = 12;
const uint8_t LED = 13;
const uint8_t EE_MAGIC = 0xA7;

void blinkN(uint8_t n, int on, int off) {
  for (uint8_t i = 0; i < n; i++) { digitalWrite(LED, HIGH); delay(on); digitalWrite(LED, LOW); delay(off); }
}
void alertError() { blinkN(4, 80, 80); }

// ---- Motores: valores de -255 a 255 ----
void setMotors(int left, int right) {
  left = constrain(left, -255, 255); right = constrain(right, -255, 255);
  digitalWrite(IN1, left > 0);  digitalWrite(IN2, left < 0);
  digitalWrite(IN3, right > 0); digitalWrite(IN4, right < 0);
  analogWrite(ENA, abs(left)); analogWrite(ENB, abs(right));
}
void brake() {   // freno electrico: las dos entradas en alto
  digitalWrite(IN1, HIGH); digitalWrite(IN2, HIGH);
  digitalWrite(IN3, HIGH); digitalWrite(IN4, HIGH);
  analogWrite(ENA, 255); analogWrite(ENB, 255);
  delay(70);
  setMotors(0, 0);
}

// ---- Ultrasonidos ----
int readMM(uint8_t trig, uint8_t echo) {
  digitalWrite(trig, LOW);  delayMicroseconds(3);
  digitalWrite(trig, HIGH); delayMicroseconds(10);
  digitalWrite(trig, LOW);
  unsigned long us = pulseIn(echo, HIGH, 9000UL);      // 9 ms = aprox. 1.5 m
  if (us == 0) {                                       // sin eco: esperar a que el sensor se libere
    unsigned long t = millis();
    while (digitalRead(echo) && millis() - t < 45) {}
    return 999;
  }
  delay(3);                                            // deja morir el eco antes del siguiente sensor
  return (int)(us * 0.1715f);
}
int median3(uint8_t trig, uint8_t echo) {
  int a = readMM(trig, echo), b = readMM(trig, echo), c = readMM(trig, echo);
  if (a > b) { int t = a; a = b; b = t; }
  if (b > c) { int t = b; b = c; c = t; }
  if (a > b) { int t = a; a = b; b = t; }
  return b;
}

void hwSense(bool &front, bool &left, bool &right) {
#if USE_LEFT
  int l = median3(TRIG_L, ECHO_L);
#else
  int l = 999;                 // sin sensor izquierdo: se asume que no hay pared (el frontal corrige)
#endif
  int f = median3(TRIG_F, ECHO_F), r = median3(TRIG_R, ECHO_R);
  front = f < WALL_FRONT; left = l < WALL_SIDE; right = r < WALL_SIDE;
#if SERIAL_DEBUG
  Serial.print(F("celda ")); Serial.print(px); Serial.print(','); Serial.print(py);
  Serial.print(F("  F=")); Serial.print(f); Serial.print(F(" I=")); Serial.print(l);
  Serial.print(F(" D=")); Serial.println(r);
#endif
}

// ---- Avanzar una celda ----
// Si hay pared al frente a menos de ~2 celdas, se mide el avance con el sensor frontal
// (preciso). Si no, se avanza por tiempo. Siempre va corrigiendo con los laterales.
bool hwForward() {
  int f0 = median3(TRIG_F, ECHO_F);
  if (f0 < FRONT_STOP + 40) return false;              // pared pegada: no hay celda adelante
  bool byFront = f0 < 420;
  int target = 0;
  if (byFront) {
    int cells = (f0 - FRONT_STOP + CELL_MM / 2) / CELL_MM;   // celdas libres hasta la pared
    if (cells < 1) return false;
    target = FRONT_STOP + (cells - 1) * CELL_MM;
  }
  unsigned long t0 = millis();
  int prevErr = 0;
  while (true) {
    unsigned long el = millis() - t0;
#if USE_LEFT
    int l = readMM(TRIG_L, ECHO_L);
#else
    int l = 999;
#endif
    int r = readMM(TRIG_R, ECHO_R), f = readMM(TRIG_F, ECHO_F);
    if (f <= FRONT_STOP + 4) break;                    // seguridad: nunca chocar de frente
    if (byFront && f <= target + 6) break;
    if (!byFront && el >= T_CELL && f > 150) break;    // por tiempo; si aparece pared cerca, sigue hasta FRONT_STOP
    if (el > (unsigned long)T_CELL * 2) break;         // limite duro
    // err > 0  = el robot esta cargado a la derecha -> hay que girar a la izquierda
    int err = 0;
    if (l < WALL_SIDE && r < WALL_SIDE) err = (l - r) / 2;
    else if (l < WALL_SIDE) err = l - SIDE_CENTER;
    else if (r < WALL_SIDE) err = SIDE_CENTER - r;
    int corr = constrain((int)(KP * err + KD * (err - prevErr)), -60, 60);
    prevErr = err;
    setMotors(PWM_BASE + TRIM - corr, PWM_BASE - TRIM + corr);
  }
  brake();
  delay(60);
  return true;
}

// ---- Giros ----
#if USE_GYRO
float gyroBias = 0;
int16_t gyroZraw() {
  Wire.beginTransmission(0x68); Wire.write(0x47); Wire.endTransmission(false);
  Wire.requestFrom(0x68, 2);
  return (int16_t)((Wire.read() << 8) | Wire.read());
}
void gyroInit() {
  Wire.begin();
  Wire.beginTransmission(0x68); Wire.write(0x6B); Wire.write(0); Wire.endTransmission();
  Wire.beginTransmission(0x68); Wire.write(0x1B); Wire.write(0x08); Wire.endTransmission(); // +-500 grados/s
  delay(100);
  long s = 0;
  for (int i = 0; i < 300; i++) { s += gyroZraw(); delay(3); }   // robot QUIETO al encender
  gyroBias = s / 300.0;
}
#endif

void hwTurn(int8_t rel) {
  int dir = (rel < 0) ? -1 : 1;          // +1 = derecha (horario)
  int quarter = (rel == 2) ? 2 : 1;
  delay(60);
#if USE_GYRO
  float angle = 0, goal = 90.0 * quarter - 6;          // 6 grados de inercia; ajustar
  unsigned long last = micros(), t0 = millis();
  setMotors(dir * PWM_TURN, -dir * PWM_TURN);
  while (fabs(angle) < goal && millis() - t0 < 2500) {
    unsigned long now = micros();
    angle += (gyroZraw() - gyroBias) / 65.5 * ((now - last) * 1e-6);
    last = now;
  }
#else
  setMotors(dir * PWM_TURN, -dir * PWM_TURN);
  delay((unsigned long)T_TURN90 * quarter);
#endif
  brake();
  delay(80);
}

// ---- Mapa en EEPROM ----
void saveMap() {
  EEPROM.update(0, EE_MAGIC); EEPROM.update(1, N);
  for (int i = 0; i < N * N; i++) EEPROM.update(2 + i, walls[i / N][i % N]);   // solo escribe lo que cambio
}
bool loadMap() {
  if (EEPROM.read(0) != EE_MAGIC || EEPROM.read(1) != N) return false;
  for (int i = 0; i < N * N; i++) walls[i / N][i % N] = EEPROM.read(2 + i);
  return true;
}

bool finished = false, reached = false;

void setup() {
  pinMode(ENA, OUTPUT); pinMode(IN1, OUTPUT); pinMode(IN2, OUTPUT);
  pinMode(ENB, OUTPUT); pinMode(IN3, OUTPUT); pinMode(IN4, OUTPUT);
  pinMode(TRIG_F, OUTPUT); pinMode(TRIG_L, OUTPUT); pinMode(TRIG_R, OUTPUT);
  pinMode(ECHO_F, INPUT);  pinMode(ECHO_L, INPUT);  pinMode(ECHO_R, INPUT);
  pinMode(LED, OUTPUT);
  setMotors(0, 0);
#if SERIAL_DEBUG
  Serial.begin(9600);
#endif
  initMaze();
  delay(300);
  if (median3(TRIG_F, ECHO_F) < 60) {      // mano tapando el sensor frontal: borrar mapa
    EEPROM.update(0, 0);
    blinkN(12, 40, 40);
    while (median3(TRIG_F, ECHO_F) < 120) blinkN(1, 40, 40);   // espera a que retire la mano
    delay(500);
  } else if (loadMap()) {
    blinkN(2, 150, 150);                   // dos destellos: mapa cargado
  }
#if USE_GYRO
  gyroInit();                              // el robot debe estar quieto
#endif
  for (int i = 0; i < 6; i++) blinkN(1, 250, 250);   // cuenta regresiva de 3 s
  px = 0; py = 0; heading = 0;             // siempre sale de la esquina mirando al norte
  reached = runTo(true);
  setMotors(0, 0);
  finished = true;
}

void loop() {
  if (reached) digitalWrite(LED, HIGH);                  // meta: LED fijo
  else digitalWrite(LED, (millis() / 100) & 1);          // se rindio: parpadeo rapido
}

/* GUIA DE CALIBRACION (en este orden, con pilas cargadas)
   1. Sensores: SERIAL_DEBUG=1, robot centrado en una celda con pared al frente.
      Debe leer F~31, I~42, D~42 (con celdas de 180 mm). Si no coincide, revise
      CELL_MM y WALL_MM; como ultimo recurso ajuste las formulas a mano.
   2. Recta: en un pasillo largo sin tocar KP. Si se va a un lado, ajustar TRIM de 5 en 5.
   3. T_CELL: que avance exactamente 18 cm por celda en pasillo abierto.
   4. T_TURN90: que gire 90 grados exactos. Recalibrar si baja la bateria
      (por eso conviene el MPU6050).
   5. KP/KD: si zigzaguea, bajar KP; si roza paredes, subirlo.
*/
#endif
