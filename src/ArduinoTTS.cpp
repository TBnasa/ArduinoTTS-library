/*
 * ArduinoTTS.cpp — Official Arduino Text-to-Speech Library Implementation
 */

#include "ArduinoTTS.h"

// Define the static instance pointer
ArduinoTTS* ArduinoTTS::_instance = nullptr;

// Global Timer 1 ISR bridges directly to class instance
ISR(TIMER1_COMPA_vect) {
  if (ArduinoTTS::_instance) {
    ArduinoTTS::_instance->handleInterrupt();
  }
}

// Global I2C Callback bridges directly to class instance
void i2cReceiveCallback(int numBytes) {
  if (ArduinoTTS::_instance) {
    ArduinoTTS::_instance->handleI2CReceive(numBytes);
  }
}

ArduinoTTS::ArduinoTTS() {
  _mode = TTS_STANDALONE;
  _play_hz = 16000;
  _slave_addr = 0;
  _slave2_addr = 0;
  _tlen = 0;
  _playing = 0;
  _ph_idx = 0;
  _sp = 0;
  _punc_mode = 'T';
  _instance = this;
}

void ArduinoTTS::beginStandalone(uint16_t play_hz) {
  _mode = TTS_STANDALONE;
  _play_hz = play_hz;
  
  // Set Pin 3 and Pin 11 to Output for Timer 2 PWM
  pinMode(3, OUTPUT);
  pinMode(11, OUTPUT);
  TCCR2A = _BV(COM2A1) | _BV(COM2B1) | _BV(WGM21) | _BV(WGM20); // Fast PWM Mode
  TCCR2B = _BV(CS20); // Prescaler = 1 (62.5kHz carrier)
  OCR2A = 128; OCR2B = 128;

  // Set Timer 1 for audio sample rate interrupt
  cli();
  TCCR1A = 0; TCCR1B = 0; TCNT1 = 0;
  OCR1A  = (F_CPU / _play_hz) - 1; 
  TCCR1B = _BV(WGM12) | _BV(CS10); // CTC Mode, Prescaler = 1
  TIMSK1 = _BV(OCIE1A); // Enable interrupt
  sei();
}

void ArduinoTTS::beginMaster(uint16_t play_hz, uint8_t slave_addr, uint8_t slave2_addr) {
  _mode = TTS_MASTER;
  _play_hz = play_hz;
  _slave_addr = slave_addr;
  _slave2_addr = slave2_addr;

  // Set Pin 3 and Pin 11 to Output for Timer 2 PWM
  pinMode(3, OUTPUT);
  pinMode(11, OUTPUT);
  TCCR2A = _BV(COM2A1) | _BV(COM2B1) | _BV(WGM21) | _BV(WGM20);
  TCCR2B = _BV(CS20);
  OCR2A = 128; OCR2B = 128;

  // Set Timer 1 for audio sample rate interrupt
  cli();
  TCCR1A = 0; TCCR1B = 0; TCNT1 = 0;
  OCR1A  = (F_CPU / _play_hz) - 1; 
  TCCR1B = _BV(WGM12) | _BV(CS10);
  TIMSK1 = _BV(OCIE1A);
  sei();

  // Initialize Wire for Master
  Wire.begin();
  Wire.setClock(100000); // 100kHz highly stable standard speed
#if defined(ARDUINO_ARCH_AVR)
  Wire.setWireTimeout(3000, true); // Automatic recovery on timeouts
#endif
}

void ArduinoTTS::beginSlave(uint8_t address) {
  _mode = TTS_SLAVE;
  
  // Slave always outputs PWM at 24kHz (original Master's play speed)
  _play_hz = 24000;

  // Set Pin 3 and Pin 11 to Output for Timer 2 PWM
  pinMode(3, OUTPUT);
  pinMode(11, OUTPUT);
  TCCR2A = _BV(COM2A1) | _BV(COM2B1) | _BV(WGM21) | _BV(WGM20);
  TCCR2B = _BV(CS20);
  OCR2A = 128; OCR2B = 128;

  // Set Timer 1 for audio sample rate interrupt
  cli();
  TCCR1A = 0; TCCR1B = 0; TCNT1 = 0;
  OCR1A  = (F_CPU / _play_hz) - 1; 
  TCCR1B = _BV(WGM12) | _BV(CS10);
  TIMSK1 = _BV(OCIE1A);
  sei();

  // Initialize Wire for Slave
  Wire.begin(address);
  Wire.onReceive(i2cReceiveCallback);
}

char ArduinoTTS::decodeUTF8(uint8_t uc) {
  static uint8_t state = 0;
  char c = 0;
  
  if (state == 1) {
    state = 0;
    if      (uc==0xA7) c='c'; else if (uc==0x87) c='C';
    else if (uc==0xB6) c='o'; else if (uc==0x96) c='O';
    else if (uc==0xBC) c='u'; else if (uc==0x9C) c='U';
    return c;
  } else if (state == 2) {
    state = 0;
    if      (uc==0x9F) c='g'; else if (uc==0x9E) c='G';
    else if (uc==0xB1) c='i'; else if (uc==0xB0) c='I';
    return c;
  } else if (state == 3) {
    state = 0;
    if      (uc==0x9F) c='s'; else if (uc==0x9E) c='S';
    return c;
  }
  
  if      (uc==0xC3) { state=1; return 0; }
  else if (uc==0xC4) { state=2; return 0; }
  else if (uc==0xC5) { state=3; return 0; }
  
  return (char)uc;
}

void ArduinoTTS::speak(const String &text) {
  speak(text.c_str());
}

void ArduinoTTS::speak(const char* text) {
  if (_mode == TTS_SLAVE) return; // Slave only speaks via I2C commands

  // 1. Process UTF-8 and clean text
  int p = 0;
  char buf[160];
  for (int i = 0; text[i] != 0 && p < 159; i++) {
    char dc = decodeUTF8((uint8_t)text[i]);
    if (dc != 0) buf[p++] = dc;
  }
  buf[p] = 0;

  if (p == 0) return;

  // 2. Detect punctuation mode
  char punc = 'T';
  int last_char_idx = p - 1;
  while (last_char_idx >= 0 && (buf[last_char_idx] == ' ' || buf[last_char_idx] == '\r')) {
    last_char_idx--;
  }
  if (last_char_idx >= 0) {
    char lc = buf[last_char_idx];
    if (lc == '?') { punc = 'Q'; buf[last_char_idx] = ' '; }
    else if (lc == '!') { punc = 'E'; buf[last_char_idx] = ' '; }
    else if (lc == '.') { punc = 'T'; buf[last_char_idx] = ' '; }
  }

  // 3. Map characters to local phonemes
  cli();
  int idx = 0;
  for (int i = 0; i < p && idx < MAX_TEXT; i++) {
    char ch = buf[i];
    if (ch >= 'A' && ch <= 'Z') ch += 32;
    if (ch >= 0 && ch < 128) {
      _tbuf[idx++] = pgm_read_byte(&c2p[(uint8_t)ch]);
    }
  }
  if (idx < MAX_TEXT) _tbuf[idx++] = 23; // SPACE phoneme
  if (idx < MAX_TEXT) _tbuf[idx++] = 23;

  _tlen = idx;
  _punc_mode = punc;
  sei();

  // 4. In Master Mode, transmit to Slaves
  if (_mode == TTS_MASTER) {
    bool ok = true;
    
    // Transmit to Slave 1
    int sent = 0;
    while (sent < _tlen && ok) {
      int retries = 3; byte err = 1;
      int chunk = _tlen - sent;
      if (chunk > 24) chunk = 24;
      while (retries > 0 && err != 0) {
        Wire.beginTransmission(_slave_addr);
        Wire.write(sent == 0 ? punc : 'C');
        for (int i = 0; i < chunk; i++) {
          Wire.write(_tbuf[sent + i]);
        }
        err = Wire.endTransmission();
        if (err != 0) { delay(5); retries--; }
      }
      if (err == 0) { sent += chunk; delay(10); } else { ok = false; }
    }

    // Transmit to Slave 2 if configured
    if (_slave2_addr != 0 && ok) {
      sent = 0;
      while (sent < _tlen && ok) {
        int retries = 3; byte err = 1;
        int chunk = _tlen - sent;
        if (chunk > 24) chunk = 24;
        while (retries > 0 && err != 0) {
          Wire.beginTransmission(_slave2_addr);
          Wire.write(sent == 0 ? punc : 'C');
          for (int i = 0; i < chunk; i++) {
            Wire.write(_tbuf[sent + i]);
          }
          err = Wire.endTransmission();
          if (err != 0) { delay(5); retries--; }
        }
        if (err == 0) { sent += chunk; delay(10); } else { ok = false; }
      }
    }

    if (ok) {
      // Sync play trigger to Slave 1
      int retries = 3; byte err = 1;
      while (retries > 0 && err != 0) {
        Wire.beginTransmission(_slave_addr);
        Wire.write('S');
        err = Wire.endTransmission();
        if (err != 0) { delay(2); retries--; }
      }

      // Sync play trigger to Slave 2 if configured
      if (_slave2_addr != 0) {
        retries = 3; err = 1;
        while (retries > 0 && err != 0) {
          Wire.beginTransmission(_slave2_addr);
          Wire.write('S');
          err = Wire.endTransmission();
          if (err != 0) { delay(2); retries--; }
        }
      }

      startPlayback();
    }
  } else {
    // Standalone playback triggers locally immediately
    startPlayback();
  }
}

void ArduinoTTS::startPlayback() {
  cli();
  _ph_idx = 0; _sp = 0;
  prepareNextPhoneme();
  _playing = (_tlen > 0);
  sei();
}

static uint16_t cur_off, cur_len;
static uint16_t nxt_off, nxt_len;

void ArduinoTTS::prepareNextPhoneme() {
  if (_ph_idx >= _tlen) {
    cur_off = 0xFFFF; cur_len = 0;
    nxt_off = 0xFFFF; nxt_len = 0;
    return;
  }
  uint8_t ph = _tbuf[_ph_idx];
  if (ph >= PHONEME_COUNT) ph = 23; // Default space
  cur_off = pgm_read_word(&ph_off[ph]);
  cur_len = pgm_read_word(&ph_len[ph]);

  nxt_off = 0xFFFF; nxt_len = 0;
  if (_ph_idx + 1 < _tlen) {
    uint8_t n = _tbuf[_ph_idx + 1];
    if (n < PHONEME_COUNT) {
      nxt_off = pgm_read_word(&ph_off[n]);
      nxt_len = pgm_read_word(&ph_len[n]);
    }
  }
}

void ArduinoTTS::handleI2CReceive(int numBytes) {
  if (_mode != TTS_SLAVE || numBytes == 0) return;

  uint8_t cmd = Wire.read();
  if (cmd == 'S') {
    // SYNC Play trigger received
    startPlayback();
  } else if (cmd == 'C') {
    // Continuation packet containing text chunks
    while (Wire.available() && _tlen < MAX_TEXT) {
      _tbuf[_tlen++] = Wire.read();
    }
  } else {
    // New sentence packet containing punctuation mode
    _tlen = 0;
    _punc_mode = cmd;
    while (Wire.available() && _tlen < MAX_TEXT) {
      _tbuf[_tlen++] = Wire.read();
    }
  }
}

void ArduinoTTS::handleInterrupt() {
  static uint16_t slide_counter = 0;
  if (!_playing || _ph_idx >= _tlen) {
    slide_counter = 0;
    DDRD |= (1 << 3); // Maintain low-impedance driving pin set
    OCR2A = 128; OCR2B = 128; _playing = 0; return;
  }

  // Pitch bends calculations depending on sample rate
  uint16_t base = (F_CPU / _play_hz) - 1;
  if (_punc_mode == 'E') {
    OCR1A = base * 0.9; // 10% higher pitch for exclamations
  } else if (_punc_mode == 'Q' && _tlen >= 4 && _ph_idx >= (_tlen - 4)) {
    // Soru glides up
    uint16_t drop = slide_counter >> 6;
    if (drop > (base * 0.15)) drop = (base * 0.15);
    OCR1A = base - drop;
    slide_counter++;
  } else if (_punc_mode == 'T' && _tlen >= 4 && _ph_idx >= (_tlen - 4)) {
    // Statement glides down
    uint16_t rise = slide_counter >> 7;
    if (rise > (base * 0.08)) rise = (base * 0.08);
    OCR1A = base + rise;
    slide_counter++;
  } else {
    slide_counter = 0;
    OCR1A = base;
  }

  uint8_t s = 128;
  if (cur_off != 0xFFFF) {
    s = pgm_read_byte(&pcm[cur_off + _sp]);
  }

  // Crossfade between adjacent phonemes to prevent clicking/pops
  if (cur_len > CROSSFADE_SAMPLES && _sp >= (cur_len - CROSSFADE_SAMPLES)) {
    uint16_t fade = _sp - (cur_len - CROSSFADE_SAMPLES);
    uint16_t target_len = (nxt_len > 0) ? nxt_len : CROSSFADE_SAMPLES;
    if (fade < target_len) {
      uint8_t ns = 128;
      if (nxt_off != 0xFFFF && nxt_len > 0) {
        ns = pgm_read_byte(&pcm[nxt_off + fade]);
      }
      s = ((uint16_t)s * (CROSSFADE_SAMPLES - fade) + (uint16_t)ns * fade) / CROSSFADE_SAMPLES;
    }
  }

  // Write sample to OCR2A/B.
  // We keep pin active (DDRD |= 1 << 3) to keep resistors parallel (imp. = 333/500 ohms) and preserve filter cutoff!
  DDRD |= (1 << 3);
  OCR2A = s;
  OCR2B = s;

  _sp++;
  if (_sp >= cur_len) {
    _ph_idx++; _sp = 0;
    if (_ph_idx >= _tlen) { OCR2A = 128; OCR2B = 128; _playing = 0; }
    else prepareNextPhoneme();
  }
}
