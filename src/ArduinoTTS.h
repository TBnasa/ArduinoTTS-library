/*
 * ArduinoTTS.h — Official Arduino Text-to-Speech Library
 * Designed for 1-board (Standalone), 2-board (Master-Slave), and 3-board configurations.
 * Supports real-time Turkish synthesis, multi-node I2C synchronization, and pitch bending.
 */

#ifndef ARDUINOTTS_H
#define ARDUINOTTS_H

#include <Arduino.h>
#include <Wire.h>
#include <avr/pgmspace.h>

// Extern definitions for compilation unit linking (resolves at link-time with phonemes.h)
extern const uint16_t ph_off[] PROGMEM;
extern const uint16_t ph_len[] PROGMEM;
extern const unsigned char c2p[] PROGMEM;
extern const unsigned char pcm[] PROGMEM;

#define PHONEME_COUNT           24
#define CROSSFADE_SAMPLES       192
#define MAX_TEXT                150

enum TTSMode {
  TTS_STANDALONE,
  TTS_MASTER,
  TTS_SLAVE
};

class ArduinoTTS {
  public:
    ArduinoTTS();

    // Initialization methods
    void beginStandalone(uint16_t play_hz = 16000);
    void beginMaster(uint16_t play_hz = 24000, uint8_t slave_addr = 8, uint8_t slave2_addr = 0);
    void beginSlave(uint8_t address = 8);

    // Speech execution methods
    void speak(const char* text);
    void speak(const String &text);
    
    // Internal playback helpers (must be public to be accessed from ISR / I2C callbacks)
    void startPlayback();
    void prepareNextPhoneme();
    void handleInterrupt();
    void handleI2CReceive(int numBytes);

  private:
    TTSMode  _mode;
    uint16_t _play_hz;
    uint8_t  _slave_addr;
    uint8_t  _slave2_addr;

    // Volatile playback registers
    volatile uint8_t  _tbuf[MAX_TEXT];
    volatile uint8_t  _tlen;
    volatile uint8_t  _playing;
    volatile uint8_t  _ph_idx;
    volatile uint16_t _sp;
    volatile char     _punc_mode;

    // Static instance pointer for global ISR reference
    static ArduinoTTS* _instance;
    
    // Helper to decode UTF-8 Turkish characters to ASCII equivalents
    char decodeUTF8(uint8_t uc);

    friend void timer1ISR();
    friend void i2cReceiveCallback(int numBytes);
};

#endif
