//Servo library
#include <Servo.h>

// Pin definitions
const int buttonPin = 2;

const int potPin = A0;
const int soundPin = A1;

const int trigPin = 7;
const int echoPin = 8;

const int buzzerPin = 3;

// LED
const int ledPin = 5;

// Servo
const int servoPin = 4;

// Motor(H Bridge)
const int enaPin = 6;  //speed pin (Servo Library disables PWM pin 9&10)
const int in1Pin = 11;
const int in2Pin = 12;

// Ultrasonic Sensor + Motor Restraints
const int distMinCm = 5;
const int distMaxCm = 60;     // beyond this motor stops

const int motorMinPwm  = 60;   // when motor runs, never below this
const int motorMaxPwm = 255;

int soundBaseline = 50;       // room base volume(stops ambient room noise effecting the sound sensor)

Servo servo;

int potSmooth = 0;
int soundSmooth = 0;
int distSmooth = 0;

// Reads ultrasonic distance in centimeters
int readDistanceCm() {
  digitalWrite(trigPin, LOW);
  delayMicroseconds(2);
  digitalWrite(trigPin, HIGH);
  delayMicroseconds(10);
  digitalWrite(trigPin, LOW);

  unsigned long duration = pulseIn(echoPin, HIGH, 30000); // uses unsigned since we are measuring time and do not need negetive numbers, which in turn allows for a larger number so its harder to timeout
  if (duration == 0) return distMaxCm + 10; // checks for echo, if echo is not there then assume object is far

  int cm = (int)((duration * 0.0343) / 2.0); //speed of sound and then 2 way distance
  return cm;
}

void setup() {
  pinMode(buttonPin, INPUT_PULLUP);

  pinMode(trigPin, OUTPUT);
  pinMode(echoPin, INPUT);

  pinMode(buzzerPin, OUTPUT);
  pinMode(ledPin, OUTPUT);

  pinMode(enaPin, OUTPUT);
  pinMode(in1Pin, OUTPUT);
  pinMode(in2Pin, OUTPUT);

  digitalWrite(in1Pin, HIGH);
  digitalWrite(in2Pin, LOW);

  servo.attach(servoPin);

  Serial.begin(9600);

  // Calibrate the sound sensor baseline using 50 samples
  long sum = 0;
  for (int i = 0; i < 50; i++) {
    sum += analogRead(soundPin);
    delay(5);
  }
  soundBaseline = (int)(sum / 50);

  potSmooth = analogRead(potPin);
  soundSmooth = analogRead(soundPin);
  distSmooth = readDistanceCm();

  Serial.print("Sound baseline = ");
  Serial.println(soundBaseline);
}

void loop() {
  // Smooth inputs using a simple average (old + new) / 2
  int potRaw = analogRead(potPin);
  potSmooth = (potSmooth + potRaw) / 2;

  int soundRaw = analogRead(soundPin);
  soundSmooth = (soundSmooth + soundRaw) / 2;

  int distRaw = readDistanceCm();
  distSmooth = (distSmooth + distRaw) / 2;

  // Pot controls servo angle and scales LED brightness + buzzer volume
  int sensitivity = map(potSmooth, 0, 1023, 0, 255);

  // Servo angle comes from the potentiometer
  int angle = map(potSmooth, 0, 1023, 0, 180);
  servo.write(angle);

  // Motor speed is controlled by ultrasonic distance and stops when far away
  int motorSpeed = 0;
  if (distSmooth < distMaxCm) {
    int distTemp = distSmooth;

    if (distTemp < distMinCm) distTemp = distMinCm;
    if (distTemp > distMaxCm) distTemp = distMaxCm;

    motorSpeed = map(distTemp, distMaxCm, distMinCm, motorMinPwm, motorMaxPwm) - 50;
  } else {
    motorSpeed = 0;
  }
  analogWrite(enaPin, motorSpeed);

  // LED brightness is controlled by sound level and scaled by potentiometer
  int soundAbove = soundSmooth - soundBaseline;
  if (soundAbove < 0) soundAbove = 0;

  int baseBright = map(soundAbove, 0, 400, 0, 255);
  if (baseBright < 0) baseBright = 0;
  if (baseBright > 255) baseBright = 255;

  int ledBrightness = (baseBright * sensitivity) / 255;
  analogWrite(ledPin, ledBrightness);

  // Buzzer only sounds when the button is pressed, and its volume is scaled by the potentiometer
  bool pressed = (digitalRead(buttonPin) == LOW);
  if (pressed) {
    analogWrite(buzzerPin, sensitivity);
  } else {
    analogWrite(buzzerPin, 0);
  }

  // Debugging and calibration
  static unsigned long lastPrint = 0;
  if (millis() - lastPrint > 300) {
    lastPrint = millis();
    Serial.print("Dist=");
    Serial.print(distSmooth);
    Serial.print("cm  Motor=");
    Serial.print(motorSpeed);
    Serial.print("  Sound=");
    Serial.print(soundAbove);
    Serial.print("  LED=");
    Serial.print(ledBrightness);
    Serial.print("  Pot=");
    Serial.print(potSmooth);
    Serial.print("  Angle=");
    Serial.print(angle);
    Serial.print("  Button=");
    Serial.println(pressed ? "ON" : "OFF");
  }
}
