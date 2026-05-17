/*
 * Standalone_1_Arduino.ino — Example sketch for 1-Arduino TTS configuration
 * 
 * IMPORTANT: You must copy the "phonemes.h" file generated for 1 Arduino 
 * (at 16000Hz) into this sketch folder before compiling and uploading!
 */

#include <ArduinoTTS.h>
#include "phonemes.h" // Automatically links local phonemes

ArduinoTTS tts;

void setup() {
  Serial.begin(9600);
  
  // Initialize Standalone TTS at 16kHz
  tts.beginStandalone(16000);
  
  Serial.println(F("1-Arduino Standalone Ready. Send a Turkish sentence!"));
}

void loop() {
  if (Serial.available()) {
    String txt = Serial.readStringUntil('\n');
    txt.trim();
    if (txt.length() > 0) {
      Serial.print(F("Speaking: ")); Serial.println(txt);
      
      // Synthesize and play
      tts.speak(txt);
    }
  }
}
