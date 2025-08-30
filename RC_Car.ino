#include <string.h>
#include <Arduino.h>
#include <SPI.h>
#include "Adafruit_BLE.h"
#include "Adafruit_BluefruitLE_SPI.h"
#include "Adafruit_BluefruitLE_UART.h"

#include "BluefruitConfig.h"

#if SOFTWARE_SERIAL_AVAILABLE
  #include <SoftwareSerial.h>
#endif

/*=========================================================================
    APPLICATION SETTINGS

    FACTORYRESET_ENABLE       Perform a factory reset when running this sketch
   
                              Enabling this will put your Bluefruit LE module
                              in a 'known good' state and clear any config
                              data set in previous sketches or projects, so
                              running this at least once is a good idea.
   
                              When deploying your project, however, you will
                              want to disable factory reset by setting this
                              value to 0.  If you are making changes to your
                              Bluefruit LE device via AT commands, and those
                              changes aren't persisting across resets, this
                              is the reason why.  Factory reset will erase
                              the non-volatile memory where config data is
                              stored, setting it back to factory default
                              values.
       
                              Some sketches that require you to bond to a
                              central device (HID mouse, keyboard, etc.)
                              won't work at all with this feature enabled
                              since the factory reset will clear all of the
                              bonding data stored on the chip, meaning the
                              central device won't be able to reconnect.
    MINIMUM_FIRMWARE_VERSION  Minimum firmware version to have some new features
    MODE_LED_BEHAVIOUR        LED activity, valid options are
                              "DISABLE" or "MODE" or "BLEUART" or
                              "HWUART"  or "SPI"  or "MANUAL"
    -----------------------------------------------------------------------*/
    #define FACTORYRESET_ENABLE         1
    #define MINIMUM_FIRMWARE_VERSION    "0.6.6"
    #define MODE_LED_BEHAVIOUR          "MODE"
/*=========================================================================*/

// Create the bluefruit object, either software serial...uncomment these lines
/*
SoftwareSerial bluefruitSS = SoftwareSerial(BLUEFRUIT_SWUART_TXD_PIN, BLUEFRUIT_SWUART_RXD_PIN);

Adafruit_BluefruitLE_UART ble(bluefruitSS, BLUEFRUIT_UART_MODE_PIN,
                      BLUEFRUIT_UART_CTS_PIN, BLUEFRUIT_UART_RTS_PIN);
*/

/* ...or hardware serial, which does not need the RTS/CTS pins. Uncomment this line */
// Adafruit_BluefruitLE_UART ble(BLUEFRUIT_HWSERIAL_NAME, BLUEFRUIT_UART_MODE_PIN);

String BROADCAST_NAME = "RC Car using Feather";
String BROADCAST_CMD = String("AT+GAPDEVNAME=" + BROADCAST_NAME);

/* ...hardware SPI, using SCK/MOSI/MISO hardware SPI pins and then user selected CS/IRQ/RST */
Adafruit_BluefruitLE_SPI ble(BLUEFRUIT_SPI_CS, BLUEFRUIT_SPI_IRQ, BLUEFRUIT_SPI_RST);

/* ...software SPI, using SCK/MOSI/MISO user-defined SPI pins and then user selected CS/IRQ/RST */
//Adafruit_BluefruitLE_SPI ble(BLUEFRUIT_SPI_SCK, BLUEFRUIT_SPI_MISO,
//                             BLUEFRUIT_SPI_MOSI, BLUEFRUIT_SPI_CS,
//                             BLUEFRUIT_SPI_IRQ, BLUEFRUIT_SPI_RST);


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

char buf[60];

// Motor pins
#define EN1 5
#define EN2 9
#define MC1 11
#define MC2 12
#define MC3 6
#define MC4 10

// Line sensor pins
#define LS A5
#define MS A4
#define RS A3

//Whisker pins
#define LW A2
#define RW A1

// Current mode: 0 = Manual (Line Following), 1 = Remote

int rate = 200;
int shade = 700;


/**************************************************************************/
/*!
    @brief  Sets up the HW an the BLE module (this function is called
            automatically on startup)
*/
/**************************************************************************/
void setup(void)
{
  Serial.begin(9600);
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
  //while (!Serial);  // required for Flora & Micro
  //delay(500);


  Serial.begin(115200);
  Serial.println(F("Adafruit Bluefruit App Controller Example"));
  Serial.println(F("-----------------------------------------"));

  /* Initialise the module */
  Serial.print(F("Initialising the Bluefruit LE module: "));

  if ( !ble.begin(VERBOSE_MODE) )
  {
    error(F("Couldn't find Bluefruit, make sure it's in CoMmanD mode & check wiring?"));
  }
  Serial.println( F("OK!") );

  if ( FACTORYRESET_ENABLE )
  {
    /* Perform a factory reset to make sure everything is in a known state */
    Serial.println(F("Performing a factory reset: "));
    if ( ! ble.factoryReset() ){
      error(F("Couldn't factory reset"));
    }
  }
  BROADCAST_CMD.toCharArray(buf, 60);
  if (ble.sendCommandCheckOK(buf)){
    Serial.println("name changed");
  }
  delay(250);
  if (ble.sendCommandCheckOK("ATZ")){
    Serial.println("resetting");
  }
  delay(250);
  ble.sendCommandCheckOK("AT+GAPDEVNAME");

  /* Disable command echo from Bluefruit */
  ble.echo(false);

  Serial.println("Requesting Bluefruit info:");
  /* Print Bluefruit information */
  ble.info();

  Serial.println(F("Please use Adafruit Bluefruit LE app to connect in Controller mode"));
  Serial.println(F("Then activate/use the sensors, color picker, game controller, etc!"));
  Serial.println();

  ble.verbose(false);  // debug info is a little annoying after this point!

  /* Wait for connection */
  while (! ble.isConnected()) {
      delay(500);
  }

  Serial.println(F("******************************"));

  // LED Activity command is only supported from 0.6.6
  if ( ble.isVersionAtLeast(MINIMUM_FIRMWARE_VERSION) )
  {
    // Change Mode LED Activity
    Serial.println(F("Change LED activity to " MODE_LED_BEHAVIOUR));
    ble.sendCommandCheckOK("AT+HWModeLED=" MODE_LED_BEHAVIOUR);
  }

  // Set Bluefruit to DATA mode
  Serial.println( F("Switching to DATA mode!") );
  ble.setMode(BLUEFRUIT_MODE_DATA);

  Serial.println(F("******************************"));

}

/**************************************************************************/
/*!
    @brief  Constantly poll for new command or response data
*/
/**************************************************************************/
void loop(void)
{
  int SL = analogRead(LS);
  int SM = analogRead(MS);
  int SR = analogRead(RS);
  int WL = digitalRead(LW);
  int WR = digitalRead(RW);

  /* Wait for new data to arrive */
  uint8_t len = readPacket(&ble, BLE_READPACKET_TIMEOUT);
  if (len == 0) return;

  // Buttons
  if (packetbuffer[1] == 'B') {
    uint8_t buttnum = packetbuffer[2] - '0';
    boolean pressed = packetbuffer[3] - '0';
    if (pressed) {
      if (buttnum==4){
        brake();
        brake2();
      }
      else if (buttnum==5){
        forward(rate);
        forward2(rate);
      }
      else if (buttnum==6){
        reverse(rate);
        reverse2(rate);
      }
      else if (buttnum==7){
        forward2(rate);
        reverse(rate);
        delay(1000);
        forward(rate);
        forward2(rate);
      }
      else if (buttnum==8){
        forward(rate);
        reverse2(rate);
        delay(1000);
        forward(rate);
        forward2(rate);
      }      
      else if (buttnum==1){
        rate = rate + 50;
      }
      else if (buttnum==2){
        rate = rate - 50;
      }
      else if (buttnum==3){
        if (SL < shade) {
          if (SM >= shade) {
            if (SR >= shade) {
              brake2();
              forward(rate);
                } 
            else if (SR < shade) {
                forward(rate);
                forward2(rate);
                delay(100);
                brake();
                brake2();
                delay(100);
                }
              } 
          else if (SM < shade) {
            if (SR >= shade) {
              brake2();
              forward(rate);
                } 
            else if (SR < shade) {
              reverse(rate);
              reverse2(rate);
              delay(100);
              brake();
              brake2();
              delay(100);
                }
              }
            } 
        else if (SL >= shade) {
          if (SM >= shade) {
            if (SR >= shade) {
              forward2(rate);
              forward(rate);
              delay(100);
              brake();
              brake2();
              delay(100);
              } 
            else if (SR < shade) {
              brake();
              forward2(rate);
                }
              } 
          else if (SM < shade) {
            if (SR >= shade) {
              forward2(rate);
              forward(rate);
                } 
            else if (SR < shade) {
              brake();
              forward2(rate);
              }
            }
          }
        }
    }
  }
  /*
  if (WL == 0) {
    brake();
    brake2();
    delay(2000);
    reverse(rate);
    reverse2(rate);
    delay(1000);
    forward(rate);
    reverse2(rate);
    delay(500);
  } 
  else if (WR == 0) {
    brake();
    brake2();
    delay(2000);
    reverse(rate);
    reverse2(rate);
    delay(1000);
    forward2(rate);
    reverse(rate);
    delay(500);

  } 
  */
}

void forward(int rate) {
  digitalWrite(EN1, LOW);
  digitalWrite(MC1, HIGH);
  digitalWrite(MC2, LOW);
  analogWrite(EN1, rate);
}

void forward2(int rate) {
  digitalWrite(EN2, LOW);
  digitalWrite(MC3, HIGH);
  digitalWrite(MC4, LOW);
  analogWrite(EN2, rate);
}

void reverse(int rate) {
  digitalWrite(EN1, LOW);
  digitalWrite(MC1, LOW);
  digitalWrite(MC2, HIGH);
  analogWrite(EN1, rate);
}

void reverse2(int rate) {
  digitalWrite(EN2, LOW);
  digitalWrite(MC3, LOW);
  digitalWrite(MC4, HIGH);
  analogWrite(EN2, rate);
}

void brake() {
  digitalWrite(EN1, LOW);
  digitalWrite(MC1, LOW);
  digitalWrite(MC2, LOW);
  digitalWrite(EN1, HIGH);
}

void brake2() {
  digitalWrite(EN2, LOW);
  digitalWrite(MC3, LOW);
  digitalWrite(MC4, LOW);
  digitalWrite(EN2, HIGH);
}
