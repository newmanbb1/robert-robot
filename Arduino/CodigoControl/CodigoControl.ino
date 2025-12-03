/* MANDO PRO V5 - CONTROL TOTAL DE DIRECCIÓN
   Hardware: Arduino Nano + Joystick + HC-05 (Maestro)
*/
#include <SoftwareSerial.h>
SoftwareSerial BT(2, 3); 

const int X_PIN = A0;
const int Y_PIN = A1;

// --- SECCIÓN DE CALIBRACIÓN (¡CAMBIA ESTO A TU GUSTO!) ---
// Si el robot hace lo contrario, cambia false por true
const bool INVERT_Y = false;     // ¿Adelante va para atrás? Pon true.
const bool INVERT_X = false;     // ¿Izquierda va derecha? Pon true.
const bool SWAP_MOTORS = false;  // ¿Gira raro? Intercambia izquierda/derecha.

// Ajustes finos
const int ZONA_MUERTA = 30; // Para que no se mueva solo
const int VELOCIDAD_MAX = 255; 

// Variables de calibración automática
int centroX, centroY;

void setup() {
  Serial.begin(9600);
  BT.begin(9600);
  
  // Calibramos el centro al encender (NO TOCAR JOYSTICK AL PRENDER)
  centroX = analogRead(X_PIN);
  centroY = analogRead(Y_PIN);
  
  Serial.println("--- MANDO LISTO ---");
  Serial.print("Centro X: "); Serial.println(centroX);
  Serial.print("Centro Y: "); Serial.println(centroY);
}

void loop() {
  // 1. LEER DATOS CRUDOS
  int rawX = analogRead(X_PIN);
  int rawY = analogRead(Y_PIN);
  
  // 2. MAPEO INTELIGENTE (Centrado en 0)
  // Rango resultante: -255 a +255
  int x = map(rawX, 0, 1023, -255, 255) - map(centroX, 0, 1023, -255, 255);
  int y = map(rawY, 0, 1023, -255, 255) - map(centroY, 0, 1023, -255, 255);

  // 3. APLICAR INVERSIONES (Aquí ocurre la magia)
  if (INVERT_X) x = -x;
  if (INVERT_Y) y = -y; // Invertimos Y para que arriba sea positivo

  // Limpiar zona muerta (ruido central)
  if (abs(x) < ZONA_MUERTA) x = 0;
  if (abs(y) < ZONA_MUERTA) y = 0;

  // 4. MEZCLA TIPO ARCADE (Adelante + Giro)
  int motorIzq = y + x;
  int motorDer = y - x;

  // Si los motores están cruzados lógicamente
  if (SWAP_MOTORS) {
    int temp = motorIzq;
    motorIzq = motorDer;
    motorDer = temp;
  }

  // Recortar excesos
  motorIzq = constrain(motorIzq, -VELOCIDAD_MAX, VELOCIDAD_MAX);
  motorDer = constrain(motorDer, -VELOCIDAD_MAX, VELOCIDAD_MAX);

  // 5. ENVIAR PAQUETE
  String paquete = "<" + String(motorIzq) + "," + String(motorDer) + ">";
  BT.println(paquete);
  
  // --- ESCUCHAR AL ROVER (Telemetría de vuelta para la PC) ---
  while (BT.available()) {
    char recibido = BT.read();
    Serial.write(recibido); 
  }
  
  delay(50); 
}