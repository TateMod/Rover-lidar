#include <SPI.h>
#include <nRF24L01.h>
#include <RF24.h>

#define CE_PIN 2
#define CSN_PIN 21
#define SCK_PIN 47
#define MISO_PIN 48
#define MOSI_PIN 38

RF24 radio(CE_PIN, CSN_PIN);
uint8_t address[6] = "1Node";

void setup() {
  Serial.begin(115200);

 // Serial.begin(115200);
  SPI.begin(SCK_PIN, MISO_PIN, MOSI_PIN, CSN_PIN);
  radio.begin(&SPI);
  radio.setPALevel(RF24_PA_LOW);
  radio.openReadingPipe(1, address);
  radio.startListening();

  



}
void loop() {
  int8_t motorData[2];
    if (radio.available()) {

    radio.read(&motorData, sizeof(motorData));//should be 2 bytes
    
    int leftPWM = motorData[0];
    int rightPWM = motorData[1];
    
    //Serial.println(leftPWM);
    //Serial.println(rightPWM);

    Serial.write(0xAA);          // sync/header byte
    Serial.write(leftPWM);//vais uart
    Serial.write(rightPWM);//vais uart
    delay(10);
    }







}