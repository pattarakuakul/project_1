
#include <LiquidCrystal_I2C.h>
#include <Wire.h>
#include "thingProperties.h"
#include <Stepper.h>

//lcd
LiquidCrystal_I2C lcd(0x27, 16, 2);

//led
const int greenLED = 6; // LED สีเขียว
const int redLED = 7;   // LED สีแดง

//stepper
const int IN1_PIN = 8;   
const int IN2_PIN = 9;   
const int IN3_PIN = 10;  
const int IN4_PIN = 11; 
const int STEPS_PER_REV = 500;        
int MOTOR_SPEED_RPM = 1000;               // ความเร็ว (RPM)
int direction = 1;                      // 1 = forward, -1 = backward
Stepper stepper(STEPS_PER_REV, IN1_PIN, IN2_PIN, IN3_PIN, IN4_PIN);

// Non-blocking timing
unsigned long lastStepMillis = 0;
unsigned long stepIntervalMs = 0;

bool motorRunning = false;
int stepsRemaining = 0;
bool prevTActive = false;

void calculateStepInterval() {
  if (MOTOR_SPEED_RPM <= 0) MOTOR_SPEED_RPM = 1;
  // เวลา (มิลลิวินาที) ต่อสเต็ป = 60,000 ms / (RPM * steps_per_rev)
  stepIntervalMs = (60000UL) / ((unsigned long)MOTOR_SPEED_RPM * (unsigned long)STEPS_PER_REV);
  if (stepIntervalMs == 0) stepIntervalMs = 1;
}

void setup() {
  Serial.begin(115200);
  while (!Serial && millis() < 2000) { /* wait a bit for Serial on some boards */ }

lcd.init();
  lcd.backlight();

  pinMode(greenLED, OUTPUT);
  pinMode(redLED, OUTPUT);
  
  stepper.setSpeed(MOTOR_SPEED_RPM);
  calculateStepInterval();

  Serial.println("Setup complete. Will rotate 1 revolution when t becomes active.");

  delay(1500);
  initProperties();
  ArduinoCloud.begin(ArduinoIoTPreferredConnection);

  setDebugMessageLevel(2);
  ArduinoCloud.printDebugInfo();
  lcd.setCursor(0, 0);
  lcd.print("wifi_connect");
  lcd.setCursor(0, 0);
  lcd.print("motor online");
  
}

void loop() {
  // ต้องเรียก update เสมอ เพื่อรับค่าจาก Cloud
  ArduinoCloud.update();

  // รองรับการเปลี่ยนความเร็วถ้าต่อมาเปลี่ยนค่า MOTOR_SPEED_RPM จาก Cloud (ถ้าตั้ง)
  stepper.setSpeed(MOTOR_SPEED_RPM);
  calculateStepInterval();

  unsigned long now = millis();

  bool curTActive = t.isActive();

  // edge detect: ถ้าเปลี่ยนจากไม่ active → active ให้เริ่มหมุน 1 รอบ
  if (curTActive && !prevTActive) {
    // เริ่มหมุน 1 รอบ
    stepsRemaining = STEPS_PER_REV;
    motorRunning = true;
    lastStepMillis = now;
    Serial.println("t became active: starting 1 revolution.");
    
     s=true;
    digitalWrite(redLED, HIGH);
    digitalWrite(greenLED, LOW);
  }

  prevTActive = curTActive;
  if (motorRunning && stepsRemaining > 0) {
    if (now - lastStepMillis >= stepIntervalMs) {
      stepper.step(direction); // 1 step ต่อครั้ง
      stepsRemaining--;
      lastStepMillis = now;
      
    }
  }

  // เมื่อทำครบ 1 รอบ ให้หยุด
  if (motorRunning && stepsRemaining == 0) {
    motorRunning = false;
    Serial.println("Completed 1 revolution. Motor stopped.");
    // ถ้าต้องการ ให้ที่นี่ set ค่า t เป็น false กลับไป (ถ้า t เป็น writable และต้องการ)
    // ตัวอย่าง: t = false; ArduinoCloud.update();  // <-- ถ้าต้องการเขียนกลับไป Cloud
    s=false;
    digitalWrite(redLED, LOW);
    digitalWrite(greenLED, HIGH);
  }

  delay(1); // เล็กน้อยเพื่อไม่ให้ loop ทำงานหนักเกินไป
}
void onTChange()  {
  Serial.println("onTChange() called.");
}
void onSChange()  {
}