/*
  DIAGNOSTICO DE SENSORES LATERALES (no mueve motores)
  Para cada sensor prueba los pines como estan cableados y tambien cruzados
  (Trig<->Echo), y muestra el nivel en reposo de cada pin.
*/
const uint8_t PINES[3][2] = { {A0, A1}, {A2, A3}, {11, 12} };   // frente, izq, der: {Trig, Echo}
const char *NOMBRE[3] = { "Frente", "Izq   ", "Der   " };

long medir(uint8_t trig, uint8_t echo) {
  pinMode(trig, OUTPUT); pinMode(echo, INPUT);
  digitalWrite(trig, LOW);  delayMicroseconds(3);
  digitalWrite(trig, HIGH); delayMicroseconds(10);
  digitalWrite(trig, LOW);
  unsigned long us = pulseIn(echo, HIGH, 25000UL);
  delay(40);
  if (us == 0) return -1;
  return (long)(us * 0.1715f);
}

void setup() {
  // motores quietos
  uint8_t m[] = {5, 2, 4, 6, 7, 8};
  for (uint8_t i = 0; i < 6; i++) { pinMode(m[i], OUTPUT); digitalWrite(m[i], LOW); }
  Serial.begin(9600);
  Serial.println(F("\n=== DIAGNOSTICO LATERALES ==="));
}

void loop() {
  for (uint8_t s = 0; s < 3; s++) {
    uint8_t t = PINES[s][0], e = PINES[s][1];
    pinMode(t, INPUT); pinMode(e, INPUT);
    delay(5);
    int rt = digitalRead(t), re = digitalRead(e);
    long normal = medir(t, e);
    long cruzado = medir(e, t);
    pinMode(t, OUTPUT); digitalWrite(t, LOW);
    Serial.print(NOMBRE[s]);
    Serial.print(F("  reposo Trig=")); Serial.print(rt);
    Serial.print(F(" Echo=")); Serial.print(re);
    Serial.print(F("  normal=")); Serial.print(normal);
    Serial.print(F("  cruzado=")); Serial.println(cruzado);
  }
  Serial.println();
  delay(700);
}
