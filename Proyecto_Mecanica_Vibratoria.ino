#include <AccelStepper.h>

#define PUL_PIN 2
#define DIR_PIN 3

// Configuración de pasos por revolución (1600 = 1/8 microstepping)
const int stepsPerRev = 1600; 

// Configurar el motor en modo DRIVER (1 pin de paso, 1 pin de dirección)
AccelStepper motor(AccelStepper::DRIVER, PUL_PIN, DIR_PIN);

float rpmActual = 0;
bool motorOn = false;
bool sweeping = false;
bool sweepUp = true;
float sweepMin = 60;
float sweepMax = 150;
float sweepStep = 1.0;
unsigned long sweepHold = 20000; // 20 segundos entre cambios
unsigned long sweepTimer = 0;
unsigned long printTimer = 0;
bool direccion = true; // true = horario, false = antihorario

// Función matemática para convertir RPM a Pasos por Segundo
float rpmToStepsPerSec(float rpm) {
  return (rpm * stepsPerRev) / 60.0;
}

void setup() {
  Serial.begin(115200);

  // Configuración inicial de la librería
  motor.setMaxSpeed(10000); 
  motor.setSpeed(0);

  Serial.println("=== Control Motor con AccelStepper (1/8 Step) ===");
  Serial.println("Comandos:");
  Serial.println("  rpm [valor]  -> setea RPM (ej: rpm 80)");
  Serial.println("  sweep        -> barrido auto 60-150 RPM");
  Serial.println("  stop         -> para el motor");
  Serial.println("  dir          -> invierte direccion");
  Serial.println("=================================================");
}

void loop() {
  // 1. Leer comandos del Monitor Serie
  if (Serial.available()) {
    String cmd = Serial.readStringUntil('\n');
    cmd.trim();
    procesarComando(cmd);
  }

  // 2. Lógica del barrido automático
  if (sweeping && millis() - sweepTimer >= sweepHold) {
    if (sweepUp) {
      rpmActual += sweepStep;
      if (rpmActual >= sweepMax) sweepUp = false;
    } else {
      rpmActual -= sweepStep;
      if (rpmActual <= sweepMin) sweepUp = true;
    }
    sweepTimer = millis();
    actualizarVelocidadMotor();
    imprimirEstado();
  }

  // 3. Generar pulsos (Esta función NO bloquea el código)
  if (motorOn) {
    motor.runSpeed();
  }
}

// Función auxiliar para aplicar los cambios físicos al motor
void actualizarVelocidadMotor() {
  float pasosPorSegundo = rpmToStepsPerSec(rpmActual);
  
  // AccelStepper maneja la dirección mediante velocidades positivas o negativas
  if (!direccion) {
    pasosPorSegundo = -pasosPorSegundo; 
  }
  
  motor.setSpeed(pasosPorSegundo);
}

void procesarComando(String cmd) {
  if (cmd.startsWith("rpm ")) {
    float val = cmd.substring(4).toFloat();
    if (val >= 1 && val <= 2000) {
      rpmActual = val;
      motorOn = true;
      sweeping = false;
      actualizarVelocidadMotor();
      Serial.print(">> RPM = ");
      Serial.println(rpmActual, 1);
      imprimirEstado();
    } else {
      Serial.println("RPM fuera de rango (1-2000)");
    }
  }
  else if (cmd == "sweep") {
    sweeping = true;
    motorOn = true;
    rpmActual = sweepMin;
    sweepUp = true;
    sweepTimer = millis();
    actualizarVelocidadMotor();
    Serial.println(">> Barrido iniciado (60-150 RPM)");
  }
  else if (cmd == "stop") {
    motorOn = false;
    sweeping = false;
    rpmActual = 0;
    motor.setSpeed(0);
    Serial.println(">> Motor detenido");
  }
  else if (cmd == "dir") {
    direccion = !direccion;
    actualizarVelocidadMotor();
    Serial.print(">> Direccion: ");
    Serial.println(direccion ? "HORARIO" : "ANTIHORARIO");
  }
  else {
    Serial.println("Comando no reconocido");
  }
}

void imprimirEstado() {
  Serial.print("RPM: ");
  Serial.print(rpmActual, 1);
  Serial.print(" | Freq: ");
  Serial.print(rpmActual / 60.0, 3);
  Serial.print(" Hz");
  if (sweeping) Serial.print(" [SWEEP]");
  Serial.println();
  printTimer = millis();
}