/*
 * Blink Test for Adafruit Feather nRF52832
 * 
 * Blinks the onboard red LED to verify toolchain works.
 * LED_RED is defined by the board package (pin 17).
 */

#include <Arduino.h>

void setup() {
  Serial.begin(115200);
  
  // Wait a bit for serial
  delay(1000);
  
  Serial.println("Blink test starting!");
  Serial.println("LED should blink every 500ms");
  
  pinMode(LED_RED, OUTPUT);
}

void loop() {
  digitalWrite(LED_RED, HIGH);
  Serial.println("ON");
  delay(500);
  
  digitalWrite(LED_RED, LOW);
  Serial.println("OFF");
  delay(500);
}

