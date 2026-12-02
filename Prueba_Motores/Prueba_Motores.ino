/*
  PRUEBA LARGA DE MOTORES (sin sensores)
  Cada paso dura 3 s y entre paso y paso hay 2 s de pausa.
  Antes de cada paso el LED "L" parpadea tantas veces como el numero del paso.
  Al terminar los 6 pasos, el LED queda prendido 4 s y la prueba vuelve a empezar.

  PASOS
    1. Motor A (OUT1/OUT2, pines ENA=D5 IN1=D2 IN2=D4) con IN1 en alto -> "adelante" segun el codigo
    2. Motor A al reves (IN2 en alto)
    3. Motor B (OUT3/OUT4, pines ENB=D6 IN3=D7 IN4=D8) con IN3 en alto -> "adelante" segun el codigo
    4. Motor B al reves (IN4 en alto)
    5. Los dos "adelante" segun el codigo
    6. Giro "a la derecha" segun el codigo (A adelante, B atras)
*/
const uint8_t ENA = 5, IN1 = 2, IN2 = 4, ENB = 6, IN3 = 7, IN4 = 8, LED = 13;
const int VEL = 255;
const unsigned long T_PASO = 3000, T_PAUSA = 2000;

void motores(int a, int b) {
  digitalWrite(IN1, a > 0); digitalWrite(IN2, a < 0);
  digitalWrite(IN3, b > 0); digitalWrite(IN4, b < 0);
  analogWrite(ENA, abs(a)); analogWrite(ENB, abs(b));
}

void paso(uint8_t n, const __FlashStringHelper *txt, int a, int b) {
  for (uint8_t i = 0; i < n; i++) { digitalWrite(LED, HIGH); delay(200); digitalWrite(LED, LOW); delay(250); }
  Serial.print(F("PASO ")); Serial.print(n); Serial.print(F(": ")); Serial.println(txt);
  motores(a, b); delay(T_PASO);
  motores(0, 0); delay(T_PAUSA);
}

void setup() {
  pinMode(ENA, OUTPUT); pinMode(IN1, OUTPUT); pinMode(IN2, OUTPUT);
  pinMode(ENB, OUTPUT); pinMode(IN3, OUTPUT); pinMode(IN4, OUTPUT);
  pinMode(LED, OUTPUT);
  motores(0, 0);
  Serial.begin(9600);
  Serial.println(F("\n=== PRUEBA LARGA DE MOTORES ==="));
  delay(2000);
}

void loop() {
  paso(1, F("Motor A (OUT1/OUT2) 'adelante'"), VEL, 0);
  paso(2, F("Motor A (OUT1/OUT2) al reves"), -VEL, 0);
  paso(3, F("Motor B (OUT3/OUT4) 'adelante'"), 0, VEL);
  paso(4, F("Motor B (OUT3/OUT4) al reves"), 0, -VEL);
  paso(5, F("Los dos 'adelante'"), VEL, VEL);
  paso(6, F("Giro 'a la derecha' (A adelante, B atras)"), VEL, -VEL);
  Serial.println(F("--- fin de la vuelta ---"));
  digitalWrite(LED, HIGH); delay(4000); digitalWrite(LED, LOW); delay(1000);
}
