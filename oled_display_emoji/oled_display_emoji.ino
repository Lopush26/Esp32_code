#include <Wire.h>
#include <Adafruit_GFX.h>
#include <Adafruit_SSD1306.h>

#define SCREEN_WIDTH 128
#define SCREEN_HEIGHT 64
#define OLED_RESET -1

// Pin Kustom ESP32 Mini
#define I2C_SDA 8
#define I2C_SCL 9
#define TOUCH_PIN 3

Adafruit_SSD1306 display(SCREEN_WIDTH, SCREEN_HEIGHT, &Wire, OLED_RESET);

// --- Variabel State Animasi ---
enum Emotion { IDLE, HAPPY, SURPRISED, ANGRY };
Emotion currentEmotion = IDLE;
unsigned long emotionStartTime = 0;
const unsigned long emotionDuration = 3000; // Ekspresi bertahan 3 detik sebelum kembali Idle

// --- Variabel Berkedip (Idle) ---
unsigned long lastBlinkTime = 0;
unsigned long nextBlinkInterval = 3000; 
bool isBlinking = false;
unsigned long blinkStartTime = 0;

// --- Variabel Multi-Tap Sensor ---
int tapCount = 0;
bool lastTouchState = LOW;
unsigned long lastTapTime = 0;
const unsigned long tapTimeout = 400; // Waktu maksimal antar ketukan (400ms)
bool tapResolved = true;

// Variabel Debounce agar sentuhan akurat
unsigned long lastDebounceTime = 0;
unsigned long debounceDelay = 50; 
bool buttonState = LOW;

void setup() {
  Serial.begin(115200);
  pinMode(TOUCH_PIN, INPUT);

  Wire.begin(I2C_SDA, I2C_SCL);

  if(!display.begin(SSD1306_SWITCHCAPVCC, 0x3C)) {
    Serial.println(F("OLED gagal inisialisasi!"));
    for(;;);
  }
  
  // Seed random untuk kedipan mata yang tidak berpola
  randomSeed(analogRead(0)); 
}

void loop() {
  unsigned long currentMillis = millis();

  // 1. BACA SENSOR SENTUH (DEBOUNCE & MULTI-TAP)
  int reading = digitalRead(TOUCH_PIN);

  if (reading != lastTouchState) {
    lastDebounceTime = currentMillis;
  }

  if ((currentMillis - lastDebounceTime) > debounceDelay) {
    if (reading != buttonState) {
      buttonState = reading;
      // Jika terdeteksi sentuhan (Rising Edge)
      if (buttonState == HIGH) {
        tapCount++;
        lastTapTime = currentMillis;
        tapResolved = false;
      }
    }
  }
  lastTouchState = reading;

  // 2. PROSES HASIL TAP (Jika waktu tunggu tap berikutnya habis)
  if (!tapResolved && (currentMillis - lastTapTime > tapTimeout)) {
    if (tapCount == 1) {
      currentEmotion = HAPPY;
    } else if (tapCount == 2) {
      currentEmotion = SURPRISED;
    } else if (tapCount >= 3) {
      currentEmotion = ANGRY;
    }
    
    emotionStartTime = currentMillis; // Mulai hitung waktu ekspresi
    tapCount = 0;
    tapResolved = true;
  }

  // 3. AUTO-RESET EKSPRESI (Kembali ke Normal setelah 3 detik)
  if (currentEmotion != IDLE && (currentMillis - emotionStartTime > emotionDuration)) {
    currentEmotion = IDLE;
  }

  // 4. RENDER WAJAH KE OLED
  display.clearDisplay();
  
  switch(currentEmotion) {
    case IDLE:
      handleIdleAnimation(currentMillis);
      break;
    case HAPPY:
      drawHappy();
      break;
    case SURPRISED:
      drawSurprised();
      break;
    case ANGRY:
      drawAngry();
      break;
  }
  
  display.display();
}

// ==========================================
// LOGIKA ANIMASI & MENGGAMBAR WAJAH
// ==========================================

void handleIdleAnimation(unsigned long currentMillis) {
  // Cek apakah sudah waktunya berkedip
  if (!isBlinking && (currentMillis - lastBlinkTime > nextBlinkInterval)) {
    isBlinking = true;
    blinkStartTime = currentMillis;
  }

  // Jika sedang berkedip, tahan selama 150ms
  if (isBlinking) {
    drawBlink();
    if (currentMillis - blinkStartTime > 150) {
      isBlinking = false;
      lastBlinkTime = currentMillis;
      nextBlinkInterval = random(2000, 5000); // Kedipan berikutnya acak antara 2 - 5 detik
    }
  } else {
    drawNormal();
  }
}

void drawNormal() {
  // Mata Terbuka
  display.fillCircle(40, 28, 8, WHITE);
  display.fillCircle(88, 28, 8, WHITE);
  // Mulut Datar
  display.drawLine(52, 48, 76, 48, WHITE);
  display.drawLine(52, 49, 76, 49, WHITE);
}

void drawBlink() {
  // Mata Berkedip (Garis tertutup)
  display.drawLine(32, 28, 48, 28, WHITE);
  display.drawLine(32, 29, 48, 29, WHITE);
  display.drawLine(80, 28, 96, 28, WHITE);
  display.drawLine(80, 29, 96, 29, WHITE);
  // Mulut Datar
  display.drawLine(52, 48, 76, 48, WHITE);
  display.drawLine(52, 49, 76, 49, WHITE);
}

void drawHappy() {
  // Mata Melengkung
  display.fillCircle(40, 28, 8, WHITE);
  display.fillCircle(88, 28, 8, WHITE);
  // Mulut Senyum Lebar
  display.fillRoundRect(44, 40, 40, 16, 8, WHITE); 
  display.fillRect(40, 36, 48, 12, BLACK); 
}

void drawSurprised() {
  // Mata Membesar
  display.drawCircle(40, 24, 12, WHITE);
  display.drawCircle(88, 24, 12, WHITE);
  display.fillCircle(40, 24, 3, WHITE);
  display.fillCircle(88, 24, 3, WHITE);
  // Mulut Terbuka 'O'
  display.fillCircle(64, 46, 7, WHITE);
  display.fillCircle(64, 46, 5, BLACK);
}

void drawAngry() {
  // Mata
  display.fillCircle(40, 28, 7, WHITE);
  display.fillCircle(88, 28, 7, WHITE);
  // Alis Menukik Tajam (Kiri & Kanan)
  display.fillTriangle(20, 15, 45, 23, 45, 18, WHITE);
  display.fillTriangle(108, 15, 83, 23, 83, 18, WHITE);
  // Mulut Zig-Zag atau Kecil Menggerutu
  display.drawLine(55, 52, 60, 48, WHITE);
  display.drawLine(60, 48, 68, 52, WHITE);
  display.drawLine(68, 52, 73, 48, WHITE);
}