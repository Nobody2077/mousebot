/*
  MOUSEBOT - PROGRAMA DE PRUEBA
  Revisa cada parte por separado antes de cargar el programa del laberinto.

  COMO USARLO
  1. Levante el robot para que las ruedas no toquen la mesa.
  2. Cargue este programa y abra el Monitor Serie a 9600 baudios.
  3. Siga lo que dice el monitor. Cada 10 s repite la prueba.

  Mismos pines que MouseBot.ino:
    L298N: ENA=D5 IN1=D2 IN2=D4 (motor izquierdo) | ENB=D6 IN3=D7 IN4=D8 (motor derecho)
    Ultrasonidos: frente Trig=A0 Echo=A1 | izquierdo Trig=A2 Echo=A3 | derecho Trig=D11 Echo=D12
*/

// Motores cambiados de lado y con polaridad invertida en el robot: se corrige aqui (igual que MouseBot.ino).
// "ENA/IN1/IN2" = motor IZQUIERDO (canal B del L298N), "ENB/IN3/IN4" = motor DERECHO (canal A).
const uint8_t ENA = 6, IN1 = 8, IN2 = 7, ENB = 5, IN3 = 4, IN4 = 2;
const uint8_t TRIG_F = A0, ECHO_F = A1, TRIG_L = A2, ECHO_L = A3, TRIG_R = 11, ECHO_R = 12;
const uint8_t LED = 13;
const int VEL = 255;   // prueba a fondo: el L298N se come ~2 V y con 150 los TT pueden no arrancar

void motores(int izq, int der) {
  digitalWrite(IN1, izq > 0); digitalWrite(IN2, izq < 0);
  digitalWrite(IN3, der > 0); digitalWrite(IN4, der < 0);
  analogWrite(ENA, abs(izq)); analogWrite(ENB, abs(der));
}

int medir(uint8_t trig, uint8_t echo) {
  digitalWrite(trig, LOW);  delayMicroseconds(3);
  digitalWrite(trig, HIGH); delayMicroseconds(10);
  digitalWrite(trig, LOW);
  unsigned long us = pulseIn(echo, HIGH, 25000UL);
  delay(30);
  if (us == 0) return -1;                 // sin eco
  return (int)(us * 0.1715f);             // milimetros
}

void probarMotor(const char *nombre, int izq, int der) {
  Serial.print(F("  ")); Serial.println(nombre);
  motores(izq, der); delay(1000);
  motores(0, 0);     delay(600);
}

void setup() {
  pinMode(ENA, OUTPUT); pinMode(IN1, OUTPUT); pinMode(IN2, OUTPUT);
  pinMode(ENB, OUTPUT); pinMode(IN3, OUTPUT); pinMode(IN4, OUTPUT);
  pinMode(TRIG_F, OUTPUT); pinMode(TRIG_L, OUTPUT); pinMode(TRIG_R, OUTPUT);
  pinMode(ECHO_F, INPUT);  pinMode(ECHO_L, INPUT);  pinMode(ECHO_R, INPUT);
  pinMode(LED, OUTPUT);
  motores(0, 0);
  Serial.begin(9600);
  Serial.println(F("\n=== MOUSEBOT: PRUEBA ==="));
}

void loop() {
  digitalWrite(LED, HIGH);
  Serial.println(F("\n1) MOTORES (ruedas en el aire). Mire si cada una gira hacia ADELANTE:"));
  probarMotor("Izquierdo adelante", VEL, 0);
  probarMotor("Derecho adelante", 0, VEL);
  probarMotor("Los dos adelante", VEL, VEL);
  probarMotor("Girar a la derecha (izq. adelante, der. atras)", VEL, -VEL);
  Serial.println(F("   Si una rueda gira al reves: intercambie sus 2 cables en la bornera del L298N."));
  Serial.println(F("   Si no se mueve: revise ENA/ENB (sin puentes), VIN->12V y GND->GND."));
  digitalWrite(LED, LOW);

  Serial.println(F("\n2) SENSORES (acerque la mano a cada uno). Distancia en mm:"));
  for (int i = 0; i < 10; i++) {
    int f = medir(TRIG_F, ECHO_F), l = medir(TRIG_L, ECHO_L), r = medir(TRIG_R, ECHO_R);
    Serial.print(F("  Izq: ")); Serial.print(l);
    Serial.print(F("   Frente: ")); Serial.print(f);
    Serial.print(F("   Der: ")); Serial.println(r);
    delay(400);
  }
  Serial.println(F("   -1 = sin eco: revise ese sensor (VCC, GND, Trig y Echo). 0 o numeros locos: cable flojo."));
  Serial.println(F("\nRepitiendo en 3 s..."));
  delay(3000);
}
