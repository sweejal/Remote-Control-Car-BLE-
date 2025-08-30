#include <string.h>
#include <Arduino.h>
#include <SPI.h>
#include "Adafruit_BLE.h"
#include "Adafruit_BluefruitLE_SPI.h"
#include "Adafruit_BluefruitLE_UART.h"



#if SOFTWARE_SERIAL_AVAILABLE
  #include <SoftwareSerial.h>
#endif

#define FACTORYRESET_ENABLE         1
#define MINIMUM_FIRMWARE_VERSION    "0.6.6"
#define MODE_LED_BEHAVIOUR          "MODE"


const String BROADCAST_NAME = "RC Car";
const String BROADCAST_CMD = String("AT+GAPDEVNAME=" + BROADCAST_NAME);


// Create the Bluefruit LE instance using SPI
Adafruit_BluefruitLE_SPI btle(8,7,4);

// A small helper
void error(const __FlashStringHelper*err) {
  Serial.println(err);
  while (1);
}

// function prototypes over in packetparser.cpp
uint8_t readPacket(Adafruit_BLE *ble, uint16_t timeout);
float parsefloat(uint8_t *buffer);
void printHex(const uint8_t * data, const uint32_t numBytes);

// the packet buffer
extern uint8_t packetbuffer[];

// Motor pins
#define EN1 9
#define EN2 10
#define MC1 11
#define MC2 12
#define MC3 6
#define MC4 5

// Mode toggle pin
#define MODE A0

// Line sensor pins
#define LS A5
#define MS A4
#define RS A3

//Whisker pins
#define LW A2
#define RW A1

int rate = 200;
int shade = 700;
bool lineFollowMode = false;


void setup(void)
{
// Motor pins as outputs
  pinMode(EN1, OUTPUT);
  pinMode(MC1, OUTPUT);
  pinMode(MC2, OUTPUT);
  pinMode(EN2, OUTPUT);
  pinMode(MC3, OUTPUT);
  pinMode(MC4, OUTPUT);
  pinMode(LW, INPUT);
  pinMode(RW, INPUT);
  pinMode(LS, INPUT);
  pinMode(MS, INPUT);
  pinMode(RS, INPUT);
 
  // Mode pin as input
  pinMode(MODE, INPUT);

  Serial.begin(9600);
  Serial.println(F("Your RC car is ready to go!"));
  Serial.println(F("-----------------------------------------"));

  //Initializing
  Serial.print(F("Initialising the Bluefruit LE module: "));

  if ( !btle.begin(VERBOSE_MODE) )
  {
    error(F("Couldn't find Bluefruit, make sure it's in CoMmanD mode & check wiring?"));
  }
  Serial.println( F("OK!") );

  if ( FACTORYRESET_ENABLE )
  {
    /* Perform a factory reset to make sure everything is in a known state */
    Serial.println(F("Performing a factory reset: "));
    if ( ! btle.factoryReset() ){
      error(F("Couldn't factory reset"));
    }
  }

  /* Disable command echo from Bluefruit */
  btle.echo(false);

  Serial.println("Requesting Bluefruit info:");
  /* Print Bluefruit information */
  btle.info();

  btle.verbose(false);  // debug info is a little annoying after this point!

  /* Wait for connection */
  while (! btle.isConnected()) {
      delay(500);
  }

  Serial.println(F("******************************"));

  // LED Activity command is only supported from 0.6.6
  if ( btle.isVersionAtLeast(MINIMUM_FIRMWARE_VERSION) )
  {
  }

  // Set Bluefruit to DATA mode
  Serial.println( F("Switching to DATA mode!") );
  btle.setMode(BLUEFRUIT_MODE_DATA);

  Serial.println(F("******************************"));

}


/**************************************************************************/
/*!
    @brief  Constantly poll for new command or response data
*/
/**************************************************************************/
void loop(void)
{
  /* Wait for new data to arrive */
  uint8_t len = readPacket(&btle, BLE_READPACKET_TIMEOUT);
  readController();
  }

bool readController(){
  // Buttons
  if (packetbuffer[1] == 'B') {
    uint8_t buttnum = packetbuffer[2] - '0';
    boolean pressed = packetbuffer[3] - '0';
    Serial.print ("Button "); Serial.print(buttnum);
    if (pressed) {
      if(buttnum == 1){
        if(robotSpeed <= 245){
          robotSpeed = robotSpeed + 10;
        }

      }
      
      if(buttnum == 2){
        
      }

      if(buttnum == 3){
        if(robotSpeed >=10){
          robotSpeed = robotSpeed - 10;
        }
      }

      if(buttnum == 4){
        
      }

      if(buttnum == 5){
        L_MOTOR->run(FORWARD);
        R_MOTOR->run(FORWARD);
      }
      
      if(buttnum == 6){
        L_MOTOR->run(BACKWARD);
        R_MOTOR->run(BACKWARD);        
      }
      
      if(buttnum == 7){
        L_MOTOR->run(RELEASE);
        R_MOTOR->run(FORWARD);
      }
      
      if(buttnum == 8){
        L_MOTOR->run(FORWARD);
        R_MOTOR->run(RELEASE);        
      }     
  }
  else {
      L_MOTOR->run(RELEASE);
      R_MOTOR->run(RELEASE);
    }
}
}

}

// Motor control functions
void driveForward(int rate) {
  digitalWrite(EN1, LOW);
  digitalWrite(MC1, HIGH);
  digitalWrite(MC2, LOW);
  analogWrite(EN1, rate);
  digitalWrite(EN2, LOW);
  digitalWrite(MC3, HIGH);
  digitalWrite(MC4, LOW);
  analogWrite(EN2, rate);
}


void driveBackward() {
  digitalWrite(EN1, LOW);
  digitalWrite(MC1, HIGH);
  digitalWrite(MC2, LOW);
  analogWrite(EN1, rate);
  digitalWrite(EN2, LOW);
  digitalWrite(MC3, HIGH);
  digitalWrite(MC4, LOW);
  analogWrite(EN2, rate);
}

void turnLeft() {
  digitalWrite(MOTOR1_IN1, LOW);
  digitalWrite(MOTOR1_IN2, HIGH);
  digitalWrite(MOTOR2_IN1, HIGH);
  digitalWrite(MOTOR2_IN2, LOW);
}

void turnRight() {
  digitalWrite(MOTOR1_IN1, HIGH);
  digitalWrite(MOTOR1_IN2, LOW);
  digitalWrite(MOTOR2_IN1, LOW);
  digitalWrite(MOTOR2_IN2, HIGH);
}

void stopMotors() {
  digitalWrite(MOTOR1_IN1, LOW);
  digitalWrite(MOTOR1_IN2, LOW);
  digitalWrite(MOTOR2_IN1, LOW);
  digitalWrite(MOTOR2_IN2, LOW);
}


// Line-following logic
void lineFollowing() {
  int leftSensor = analogRead(LS);
  int midSensor = analogRead(MS);
  int rightSensor = analogRead(MS);

  if (leftSensor < 500 && rightSensor < 500) {
    // Both sensors detect the line
    driveForward();
  } else if (leftSensor < 500) {
    // Only left sensor detects the line
    turnLeft();
  } else if (rightSensor < 500) {
    // Only right sensor detects the line
    turnRight();
  } else {
    // No line detected
    stopMotors();
  }
}

}
