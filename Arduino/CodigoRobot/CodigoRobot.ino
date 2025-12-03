/* ROVER TOPÓGRAFO V5 - SLAM READY
   Hardware: Arduino Uno + L298N + HC-SR04 + HC-05 (Esclavo)
*/

#include <SoftwareSerial.h>
#include <NewPing.h>

SoftwareSerial BT(2, 3);  // RX, TX

// Configuración Sensor
const int TRIG_PIN = 8;
const int ECHO_PIN = 9;
const int MAX_DISTANCE = 50;
NewPing sonar(TRIG_PIN, ECHO_PIN, MAX_DISTANCE);

// Configuración Motores
const int IN1 = 4;
const int IN2 = 5;
const int IN3 = 6;
const int IN4 = 7;
const int ENA = 10;
const int ENB = 11;

// Variables
unsigned long lastTelemetryTime = 0;
const long TELEMETRY_INTERVAL = 100;  // 10Hz
float ultimaDistanciaValida = 15.0;
int currentSpeedLeft = 0;
int currentSpeedRight = 0;

void setup() {
  Serial.begin(9600);
  BT.begin(9600);

  pinMode(IN1, OUTPUT);
  pinMode(IN2, OUTPUT);
  pinMode(IN3, OUTPUT);
  pinMode(IN4, OUTPUT);
  pinMode(ENA, OUTPUT);
  pinMode(ENB, OUTPUT);
}

void loop() {
  // 1. Recibir órdenes de motor
  checkBluetooth();

  // 2. Enviar datos de mapa
  if (millis() - lastTelemetryTime >= TELEMETRY_INTERVAL) {
    lastTelemetryTime = millis();
    enviarDatosTopograficos();
  }
}

void enviarDatosTopograficos() {
  unsigned int uS = sonar.ping_median(5);
  float distancia = sonar.convert_cm(uS);

  if (distancia > 0 && distancia < 40) {
    ultimaDistanciaValida = distancia;
  }

  // PAQUETE UNIFICADO PARA EL MAPA <T, D, VI, VD>
  BT.print("<");
  BT.print(millis());
  BT.print(",");
  BT.print(ultimaDistanciaValida);
  BT.print(",");
  BT.print(currentSpeedLeft);
  BT.print(",");
  BT.print(currentSpeedRight);
  BT.println(">");
}

// --- CONTROL DE MOTORES ---

void checkBluetooth() {
  static String buffer = "";
  while (BT.available()) {
    char c = BT.read();
    if (c == '<') buffer = "";
    else if (c == '>') parsearComando(buffer);
    else buffer += c;
  }
}

void parsearComando(String datos) {
  int commaIndex = datos.indexOf(',');
  if (commaIndex > 0) {
    int valIzq = datos.substring(0, commaIndex).toInt();
    int valDer = datos.substring(commaIndex + 1).toInt();
    controlarMotor(1, valIzq);
    controlarMotor(2, valDer);
  }
}

void controlarMotor(int motorID, int velocidad) {
  int pin1, pin2, pinPWM;
  if (motorID == 1) {
    pin1 = IN1;
    pin2 = IN2;
    pinPWM = ENA;
  } else {
    pin1 = IN3;
    pin2 = IN4;
    pinPWM = ENB;
  }

  // LIMITADOR SUAVE (110 es bueno para mapeo)
  int VEL_MAX = 110;
  if (velocidad > VEL_MAX) velocidad = VEL_MAX;
  if (velocidad < -VEL_MAX) velocidad = -VEL_MAX;
  if (abs(velocidad) < 60) velocidad = 0;

  if (velocidad > 0) {
    digitalWrite(pin1, HIGH);
    digitalWrite(pin2, LOW);
    analogWrite(pinPWM, velocidad);
  } else if (velocidad < 0) {
    digitalWrite(pin1, LOW);
    digitalWrite(pin2, HIGH);
    analogWrite(pinPWM, abs(velocidad));
  } else {
    digitalWrite(pin1, LOW);
    digitalWrite(pin2, LOW);
    analogWrite(pinPWM, 0);
  }

  if (motorID == 1) currentSpeedLeft = velocidad;
  else currentSpeedRight = velocidad;
}