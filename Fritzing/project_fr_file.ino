#include <Servo.h>


#include <Wire.h>
#include "MAX30105.h"
#include "heartRate.h"


Servo servo;
MAX30105 particleSensor;


#define RATE_SIZE 4
#define SENSOR_PIN A0
#define THRESHOLD 300 // ?????? ??????? ????? ??? ???????
#define TIME_TO_PRINT 300 // ????? ??? ?????? ?????? ? ???????
#define BUTTON_PIN 2
#define BEAT_MASS_SIZE 5
#define TIME_TO_WR 4000 // ????? ??? ?????? ?????? ? ??????
#define TIME_TO_WEAK (45UL * 60UL * 1000UL) // 45 ????? ? ????????????
#define TIME_TO_TIGH (3UL * 60UL * 1000UL) // 3 ?????? ? ????????????


byte beats[BEAT_MASS_SIZE];
byte beatSpot = 0;
byte rates[RATE_SIZE]; 
byte rateSpot = 0;
long lastBeat = 0;
int beatAvg;
unsigned long lastPrintTime = 0;
unsigned long lastWRTime = 0;


byte targetAngle = 0; 


void init_max_sensor(){


  if (!particleSensor.begin(Wire, I2C_SPEED_FAST)) {
    Serial.println("??????: ?????? MAX30102 ?? ??????!");
    while (1);
  }


  particleSensor.setup(); 
  particleSensor.setPulseAmplitudeRed(0x1F);
  particleSensor.setPulseAmplitudeGreen(0);
}


void tighten(){
  for (byte angle = targetAngle; angle <= 180; angle += 2) {
    servo.write(angle);
    delay(25);
  }
  targetAngle = 180;  
}


void save_program(){
  while(true){
    delay(TIME_TO_WEAK);
    targetAngle = 145;
    servo.write(targetAngle);
    delay(TIME_TO_TIGH);
    targetAngle = 180;
    servo.write(targetAngle);
  }
}


void setup() {
  pinMode(BUTTON_PIN, INPUT_PULLUP);


  servo.attach(9);
  servo.write(targetAngle);
  // Servo.detach();


  Serial.begin(9600);
  Serial.println("/n????? ??????????");


  Wire.begin();
  Wire.setWireTimeout(3000, true);


  init_max_sensor();
}


void loop() {


  bool but_flag = !digitalRead(BUTTON_PIN);


  if (but_flag){
    tighten();
    save_program();
  }


  if (Wire.getWireTimeoutFlag()) {
    Serial.println("???? ???? I2C! ???????????? ??????");
    Wire.clearWireTimeoutFlag();
    init_max_sensor();
    return;
  }


  long irValue = particleSensor.getIR();


  if (irValue == 0) {
    init_max_sensor();
    delay(50);
    return;
  }


  int value_vlag = analogRead(SENSOR_PIN);


  if (irValue > 50000) {
    
    if (checkForBeat(irValue) == true) {
      long delta = millis() - lastBeat;
      lastBeat = millis();


      float beatsPerMinute = 60 / (delta / 1000.0);


      if (beatsPerMinute < 255 && beatsPerMinute > 20) {
        rates[rateSpot++] = (byte)beatsPerMinute;
        rateSpot %= RATE_SIZE;


        beatAvg = 0;
        for (byte x = 0 ; x < RATE_SIZE ; x++)
          beatAvg += rates[x];
        beatAvg /= RATE_SIZE;
      }


      if (millis() - lastWRTime > TIME_TO_WR) {
        lastWRTime = millis();
        beats[beatSpot++] = (byte)beatAvg;
        beatSpot %= BEAT_MASS_SIZE;
      }
    }


    if (millis() - lastPrintTime > TIME_TO_PRINT) {
      lastPrintTime = millis();


      Serial.print("??: ");
      Serial.print(irValue);
      Serial.print(" | ?????: ");
      Serial.print(beatAvg);
      Serial.print(" ??/???");
      Serial.print("| ??: ");
      Serial.println(value_vlag);
    }
  } 


  else {
    if (millis() - lastPrintTime > TIME_TO_PRINT) {
      lastPrintTime = millis();
      Serial.print("????? ?? ?????????");
      Serial.print("| ??: ");
      Serial.println(value_vlag);
    }
  }


  if (((beats[0] + beats[1])>>1 - (beats[-1] + beats[-2])>>1) > 40 && value_vlag < THRESHOLD){
    tighten();
    save_program();
  }


  delay(30);
}

