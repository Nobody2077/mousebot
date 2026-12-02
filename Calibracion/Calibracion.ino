/*
  MOUSEBOT - CALIBRACION EN EL PISO (sin sensores)
  Usa los mismos pines y la misma forma de mover los motores que MouseBot.ino.

  QUE HACE (presionar RESET con el robot en el piso):
    LED parpadea 3 s (cuenta regresiva), luego:
    A) AVANCE: avanza en linea recta durante 3 celdas por tiempo (3 x T_CELL). Se detiene.
       -> Mida cuanto avanzo y si se desvio a un lado.
    (pausa 3 s)
    B) GIRO DERECHA: 4 giros de 90 grados a la derecha, con 1 s de pausa entre cada uno.
       -> Si T_TURN90 esta bien, termina mirando hacia el mismo lado que al empezar.
    (pausa 3 s)
    C) GIRO IZQUIERDA: 4 giros de 90 grados a la izquierda.
    Al final el LED queda fijo.

  COMO AJUSTAR (copiar los valores buenos a MouseBot.ino):
    - Avanzo menos de 3 celdas -> subir T_CELL. Mas -> bajarlo. (regla de tres)
    - Se desvia a la izquierda -> subir TRIM (de 5 en 5). A la derecha -> bajarlo.
    - Tras 4 giros quedo pasado (giro de mas) -> bajar T_TURN90. Le falto -> subirlo.
*/

// ====== VALORES A CALIBRAR (mismos nombres que en MouseBot.ino) ======
int PWM_BASE = 200;
int PWM_TURN = 200;
int TRIM     = 0;
unsigned int T_CELL   = 470;
unsigned int T_TURN90 = 230;
// =====================================================================

// Pines corregidos (motores cambiados de lado y con polaridad invertida, igual que MouseBot.ino)
const uint8_t ENA = 6, IN1 = 8, IN2 = 7, ENB = 5, IN3 = 4, IN4 = 2;
const uint8_t LED = 13;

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
  delay(70);
  setMotors(0, 0);
}
void turn(int dir) {             // +1 derecha, -1 izquierda (igual que hwTurn)
  delay(60);
  setMotors(dir * PWM_TURN, -dir * PWM_TURN);
  delay(T_TURN90);
  brake();
  delay(80);
}

void setup() {
  pinMode(ENA, OUTPUT); pinMode(IN1, OUTPUT); pinMode(IN2, OUTPUT);
  pinMode(ENB, OUTPUT); pinMode(IN3, OUTPUT); pinMode(IN4, OUTPUT);
  pinMode(LED, OUTPUT);
  setMotors(0, 0);
  for (int i = 0; i < 6; i++) { digitalWrite(LED, HIGH); delay(250); digitalWrite(LED, LOW); delay(250); }

  // A) avance recto 3 celdas
  setMotors(PWM_BASE + TRIM, PWM_BASE - TRIM);
  delay((unsigned long)T_CELL * 3);
  brake();
  delay(3000);

  // B) 4 giros a la derecha
  for (int i = 0; i < 4; i++) { turn(1); delay(1000); }
  delay(3000);

  // C) 4 giros a la izquierda
  for (int i = 0; i < 4; i++) { turn(-1); delay(1000); }

  digitalWrite(LED, HIGH);
}

void loop() {}
