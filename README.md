# 🗣️ ArduinoTTS Library

**ArduinoTTS**, kısıtlı donanıma sahip AVR tabanlı Arduino geliştirme kartlarında (Uno, Nano, Mega vb.) **gerçek zamanlı ve pürüzsüz Türkçe ses sentezlemeyi (Text-to-Speech)** inanılmaz derecede kolaylaştıran resmi C++ sınıf kütüphanesidir.

Bu kütüphane; tüm karmaşık Timer 1 (örnekleme kesmeleri), Timer 2 (PWM taşıyıcı sinyal), I2C haberleşme protokolleri, UTF-8 Türkçe karakter çözücüleri ve dinamik çapraz geçiş (crossfade) yumuşatma algoritmalarını arka planda otomatik olarak yürütür.

---

## 🚀 Kütüphane Kurulumu

1. `/home/tahir/İndirilenler/ArduinoTTS-library` klasörünü kopyalayın.
2. Bilgisayarınızdaki Arduino kütüphaneleri dizinine yapıştırın:
   - **Linux:** `~/Arduino/libraries/` veya `~/sketchbook/libraries/`
   - **Windows:** `Belgelerim\Arduino\libraries\`
3. Arduino IDE'yi kapatıp açın. **Dosya -> Örnekler -> ArduinoTTS** menüsü altında tüm hazır şablonlarımızı göreceksiniz!

---

## 🛠️ API Kullanım Kılavuzu

Kütüphane, donanım katmanınıza göre üç farklı modda başlatılabilir:

### 1️⃣ Tek Kart (Standalone) Modu
Sadece tek bir Arduino kullanarak 16kHz kalitesinde sentezleme yapar:
```cpp
#include <ArduinoTTS.h>
#include "phonemes.h" // Bilgisayardan üretilen 16kHz ses kütüphanesi

ArduinoTTS tts;

void setup() {
  tts.beginStandalone(16000); // 16kHz örnekleme hızıyla başlat
}

void loop() {
  tts.speak("Merhaba dünya!"); // Konuş ve çal
}
```

### 2️⃣ Çift Kart (Master-Slave) Modu
İki kartın hafızasını I2C üzerinden birleştirerek 24kHz CD kalitesinde sentezleme yapar:
```cpp
// --- Master Kart Kodu ---
#include <ArduinoTTS.h>
#include "phonemes.h" // Master için üretilen 24kHz ses kütüphanesi

ArduinoTTS tts;

void setup() {
  tts.beginMaster(24000, 8); // 24kHz hızında, 8 numaralı adresteki Slave'i yönetir
}

void loop() {
  tts.speak("Hava bugün çok sıcak!"); // Metni işler, Slave 1'i tetikler ve çalar
}
```

```cpp
// --- Slave Kart Kodu (Adres: 8) ---
#include <ArduinoTTS.h>
#include "phonemes.h" // Slave 1 için üretilen 24kHz ses kütüphanesi

ArduinoTTS tts;

void setup() {
  tts.beginSlave(8); // 8 numaralı adreste Slave olarak başlar
}

void loop() {
  // Arka planda senkronizasyon ve çalma kütüphane tarafından otomatik yapılır!
}
```

### 3️⃣ Üç Kart (Master + 2 Slave) Modu
Üç kartın hafızasını birleştirerek maksimum ses kalitesi ve bellek kapasitesi (96KB) sağlar:
```cpp
// --- Master Kart Kodu ---
#include <ArduinoTTS.h>
#include "phonemes.h" // Master için üretilen 3-kart 24kHz ses kütüphanesi

ArduinoTTS tts;

void setup() {
  tts.beginMaster(24000, 8, 9); // Adres 8 (Slave 1) ve Adres 9 (Slave 2) kartlarını yönetir
}

void loop() {
  tts.speak("Arduino ile konuşmak artık çok kolay!");
}
```

---

## ⚡ Neden ArduinoTTS?

* **Kusursuz Ses Yumuşatma (Crossfade):** Fonemler arasındaki tıklama, pıtırtı ve çıtırtı seslerini önleyen 192 örnekli gerçek zamanlı doğrusal enterpolasyon motoru.
* **UTF-8 Türkçe Çözücü:** Serial porttan gelen Türkçe karakterleri (`ç, ğ, ı, ö, ş, ü, Ç, Ğ, İ, Ö, Ş, Ü`) otomatik olarak çözümler ve eşleştirir.
* **Akıllı Tonlama (Pitch Bending):** Soru cümlelerinde (`?`) tonlamayı otomatik olarak yukarı kaydırır, ünlemlerde (`!`) tonu yükseltir, normal cümle sonlarında ise yumuşakça aşağı indirir.
* **I2C Paket Güvenliği:** AVR tabanlı çiplerde Wire tıkanmalarını engelleyen otomatik zaman aşımı sıfırlaması (setWireTimeout) ile kesintisiz çalışma.
