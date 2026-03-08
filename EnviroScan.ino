#include <Wire.h>
#include <Adafruit_Sensor.h>
#include <Adafruit_BMP280.h>
#include <Servo.h>

// --- Devices ---
Adafruit_BMP280 bmp;
Servo scanServo;

// --- Pins ---
const int motorPin1 = 8;
const int motorPin2 = 9;
const int enablePin = 10;
const int ledPin = 7;
const int trigPin = 2;
const int echoPin = 3;
const int servoPin = 6;

// --- Variables ---
long duration;
int distance;
float smoothedDistance = 0;
float temp;

// Non-blocking servo variables
int servoAngle = 90;
unsigned long lastServoMove = 0;
bool isScanning = false;
int scanDirection = 10;

void setup() {
  pinMode(motorPin1, OUTPUT);
  pinMode(motorPin2, OUTPUT);
  pinMode(enablePin, OUTPUT);
  pinMode(ledPin, OUTPUT);
  pinMode(trigPin, OUTPUT);
  pinMode(echoPin, INPUT);

  Serial.begin(115200); 
  scanServo.attach(servoPin);
  scanServo.write(90);

  if (!bmp.begin(0x76)) {
    while (1); 
  }
}

void loop() {
  readSensors();
  
  // Serial Plotter output: comma-separated values
  // Line 1: Temp, Line 2: Distance
  Serial.print(temp);
  Serial.print(",");
  Serial.println(smoothedDistance);

  // Obstacle Logic
  if (distance > 0 && distance <= 10) {
    stopMotor();
    digitalWrite(ledPin, HIGH);
    isScanning = true; 
  } else {
    digitalWrite(ledPin, LOW);
    isScanning = false;
    scanServo.write(90);
    driveForward(200);
  }

  if (isScanning) {
    updateServoNonBlocking();
  }
}

void readSensors() {
  digitalWrite(trigPin, LOW);
  delayMicroseconds(2);
  digitalWrite(trigPin, HIGH);
  delayMicroseconds(10);
  digitalWrite(trigPin, LOW);
  duration = pulseIn(echoPin, HIGH, 30000);
  distance = duration * 0.034 / 2;

  if (distance > 0 && distance < 400) {
    smoothedDistance = (smoothedDistance * 0.8) + (distance * 0.2);
  }

  temp = bmp.readTemperature();
}

void updateServoNonBlocking() {
  if (millis() - lastServoMove > 50) { 
    servoAngle += scanDirection;
    if (servoAngle >= 180 || servoAngle <= 0) scanDirection *= -1;
    scanServo.write(servoAngle);
    lastServoMove = millis();
  }
}

void driveForward(int speed) {
  digitalWrite(motorPin1, HIGH);
  digitalWrite(motorPin2, LOW);
  analogWrite(enablePin, speed);
}

void stopMotor() {
  digitalWrite(motorPin1, LOW);
  digitalWrite(motorPin2, LOW);
  analogWrite(enablePin, 0);
}