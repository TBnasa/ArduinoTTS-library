/*
 * Master_3_Arduino.ino — Example sketch for 3-Arduino (Master Node) configuration
 * 
 * IMPORTANT: You must copy the Master "phonemes.h" file generated for 3 Arduinos 
 * (at 24000Hz) into this sketch folder before compiling and uploading!
 */

#include <ArduinoTTS.h>
#include "phonemes.h"

ArduinoTTS tts;

void setup() {
  Serial.begin(9600);
  
  // Initialize Master Node at 24kHz with Slave 1 at Address 8 and Slave 2 at Address 9
  tts.beginMaster(24000, 8, 9);
  
  Serial.println(F("3-Arduino Master Node Ready. Send a Turkish sentence!"));
}

void loop() {
  if (Serial.available()) {
    String txt = Serial.readStringUntil('\n');
    txt.trim();
    if (txt.length() > 0) {
      Serial.print(F("Transmitting and Speaking: ")); Serial.println(txt);
      
      // Processes text, syncs Slave 1 and Slave 2, and plays
      tts.speak(txt);
    }
  }
}
