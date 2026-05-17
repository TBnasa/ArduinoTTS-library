/*
 * Slave_3_Arduino.ino — Example sketch for 3-Arduino (Slave Node 2) configuration
 * 
 * IMPORTANT: You must copy the Slave 2 "phonemes.h" file generated for 3 Arduinos 
 * (at 24000Hz) into this sketch folder before compiling and uploading!
 */

#include <ArduinoTTS.h>
#include "phonemes.h"

ArduinoTTS tts;

void setup() {
  // Initialize Slave Node 2 at Address 9
  tts.beginSlave(9);
}

void loop() {
  // Playback and I2C sync is handled entirely in the background by the library!
}
