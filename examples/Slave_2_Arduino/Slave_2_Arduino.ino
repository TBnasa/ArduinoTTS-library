/*
 * Slave_2_Arduino.ino — Example sketch for 2-Arduino (Slave Node 1) configuration
 * 
 * IMPORTANT: You must copy the Slave 1 "phonemes.h" file generated for 2 Arduinos 
 * (at 24000Hz) into this sketch folder before compiling and uploading!
 */

#include <ArduinoTTS.h>
#include "phonemes.h"

ArduinoTTS tts;

void setup() {
  // Initialize Slave Node at Address 8
  tts.beginSlave(8);
}

void loop() {
  // Playback and I2C sync is handled entirely in the background by the library!
}
