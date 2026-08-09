#include <Wire.h>
#include <Adafruit_GFX.h>
#include <Adafruit_SSD1306.h>
#include <math.h>

// ========== Pin ==========
#define SCREEN_WIDTH 128
#define SCREEN_HEIGHT 64
#define OLED_RESET -1
#define I2C_SDA 9
#define I2C_SCL 8
#define TOUCH_PIN 3

Adafruit_SSD1306 display(SCREEN_WIDTH, SCREEN_HEIGHT, &Wire, OLED_RESET);

// ========== State ==========
enum Emotion { IDLE, HAPPY, SURPRISED, ANGRY };
Emotion currentEmotion = IDLE;
unsigned long emotionStartTime = 0;
const unsigned long emotionDuration = 4000; // 4 detik

// ========== Auto Emoji (Idle) ==========
const int AUTO_EMOJI_COUNT = 25;
int autoEmojiIndex = 0;
unsigned long lastAutoChange = 0;
unsigned long autoChangeInterval = 3000; // akan diacak antara 3-5 detik

// ========== Kedipan ==========
bool isBlinking = false;
unsigned long blinkStartTime = 0;
unsigned long lastBlinkTime = 0;
unsigned long nextBlinkInterval = 3000;

// ========== Multi-tap ==========
int tapCount = 0;
bool lastTouchState = LOW;
unsigned long lastTapTime = 0;
const unsigned long tapTimeout = 500;
bool tapResolved = true;
unsigned long lastDebounceTime = 0;
const unsigned long debounceDelay = 50;
bool buttonState = LOW;

// ========== Efek Spesial ==========
bool specialEffectActive = false;
unsigned long specialEffectStart = 0;
int specialEffectType = 0; // 1=happy, 2=surprise, 3=angry

// ==========================================
//  PROTOTYPE FUNGSI (agar tidak error)
// ==========================================
void drawEyes(int x1, int y1, int x2, int y2, int radius, bool blink, int pupilOffX=0, int pupilOffY=0);
void drawMouthFlat(int x, int y, int w);
void drawMouthHappy(int x, int y, int w, int h);
void drawMouthOpen(int x, int y, int r);
void drawMouthAngry(int x, int y);
void drawMouthSad(int x, int y, int w, int h);
void drawHeart(int x, int y, int size);
void drawStar(int x, int y, int r);
void drawLightning(int x, int y, int size);
void drawFire(int x, int y, int size);

// Semua fungsi emoji
void drawNormal(unsigned long time, bool blink);
void drawHappy(unsigned long time, bool blink);
void drawLove(unsigned long time, bool blink);
void drawSurprised(unsigned long time, bool blink);
void drawAngry(unsigned long time, bool blink);
void drawSad(unsigned long time, bool blink);
void drawLaughing(unsigned long time, bool blink);
void drawCrying(unsigned long time, bool blink);
void drawDizzy(unsigned long time, bool blink);
void drawTongueOut(unsigned long time, bool blink);
void drawCool(unsigned long time, bool blink);
void drawRobot(unsigned long time, bool blink);
void drawHeartEyes(unsigned long time, bool blink);
void drawWink(unsigned long time, bool blink);
void drawStarEyes(unsigned long time, bool blink);
void drawConfused(unsigned long time, bool blink);
void drawSleepy(unsigned long time, bool blink);
void drawSilly(unsigned long time, bool blink);
void drawNerd(unsigned long time, bool blink);
void drawZombie(unsigned long time, bool blink);
void drawAlien(unsigned long time, bool blink);
void drawMonster(unsigned long time, bool blink);
void drawPirate(unsigned long time, bool blink);
void drawNinja(unsigned long time, bool blink);
void drawCowboy(unsigned long time, bool blink);

void drawSpecialEffect(unsigned long time);
void drawAutoEmoji(int index, unsigned long time, bool blink);
void handleIdleAnimation(unsigned long currentMillis);

// ==========================================
//  IMPLEMENTASI FUNGSI GAMBAR DASAR
// ==========================================

void drawEyes(int x1, int y1, int x2, int y2, int radius, bool blink, int pupilOffX, int pupilOffY) {
  if (blink) {
    display.drawLine(x1 - radius, y1, x1 + radius, y1, WHITE);
    display.drawLine(x1 - radius, y1 + 1, x1 + radius, y1 + 1, WHITE);
    display.drawLine(x2 - radius, y2, x2 + radius, y2, WHITE);
    display.drawLine(x2 - radius, y2 + 1, x2 + radius, y2 + 1, WHITE);
  } else {
    display.fillCircle(x1, y1, radius, WHITE);
    display.fillCircle(x2, y2, radius, WHITE);
    display.fillCircle(x1 + pupilOffX, y1 + pupilOffY, radius / 3, BLACK);
    display.fillCircle(x2 + pupilOffX, y2 + pupilOffY, radius / 3, BLACK);
    display.fillCircle(x1 + pupilOffX - radius / 4, y1 + pupilOffY - radius / 4, 1, WHITE);
    display.fillCircle(x2 + pupilOffX - radius / 4, y2 + pupilOffY - radius / 4, 1, WHITE);
  }
}

void drawMouthFlat(int x, int y, int w) {
  display.drawLine(x, y, x + w, y, WHITE);
  display.drawLine(x, y + 1, x + w, y + 1, WHITE);
}

void drawMouthHappy(int x, int y, int w, int h) {
  display.drawCircleHelper(x + w / 2, y, h / 2, 2, WHITE);
  display.drawCircleHelper(x + w / 2, y, h / 2, 3, WHITE);
}

void drawMouthOpen(int x, int y, int r) {
  display.fillCircle(x, y, r, WHITE);
  display.fillCircle(x, y, r - 2, BLACK);
}

void drawMouthAngry(int x, int y) {
  display.drawLine(x, y, x + 5, y - 4, WHITE);
  display.drawLine(x + 5, y - 4, x + 10, y, WHITE);
  display.drawLine(x + 10, y, x + 15, y - 4, WHITE);
  display.drawLine(x + 15, y - 4, x + 20, y, WHITE);
}

void drawMouthSad(int x, int y, int w, int h) {
  display.drawCircleHelper(x + w / 2, y, h / 2, 0, WHITE);
}

void drawHeart(int x, int y, int size) {
  display.fillCircle(x - size / 2, y - size / 4, size / 2, WHITE);
  display.fillCircle(x + size / 2, y - size / 4, size / 2, WHITE);
  display.fillTriangle(x - size, y - size / 4, x + size, y - size / 4, x, y + size / 2, WHITE);
}

void drawStar(int x, int y, int r) {
  float angle = -PI / 2;
  for (int i = 0; i < 5; i++) {
    int x1 = x + r * cos(angle);
    int y1 = y + r * sin(angle);
    int x2 = x + (r / 2) * cos(angle + PI / 5);
    int y2 = y + (r / 2) * sin(angle + PI / 5);
    int x3 = x + r * cos(angle + 2 * PI / 5);
    int y3 = y + r * sin(angle + 2 * PI / 5);
    display.drawLine(x1, y1, x2, y2, WHITE);
    display.drawLine(x2, y2, x3, y3, WHITE);
    angle += 2 * PI / 5;
  }
}

void drawLightning(int x, int y, int size) {
  display.drawLine(x, y - size, x + size / 2, y, WHITE);
  display.drawLine(x + size / 2, y, x - size / 2, y + size / 2, WHITE);
  display.drawLine(x - size / 2, y + size / 2, x + size / 4, y + size, WHITE);
}

void drawFire(int x, int y, int size) {
  for (int i = 0; i < 5; i++) {
    int fx = x + (i - 2) * size / 3;
    int fy = y + size / 2 + (int)(sin(i * 1.5 + millis() / 300.0) * size / 4);
    display.fillCircle(fx, fy, size / 4, WHITE);
  }
}

// ==========================================
//  25 EMOJI (dengan animasi time-based)
// ==========================================

void drawNormal(unsigned long time, bool blink) {
  int offset = (int)(sin(time / 1200.0) * 3);
  drawEyes(40 + offset, 28, 88 + offset, 28, 10, blink, offset / 2, 0);
  drawMouthFlat(50, 48, 28);
}

void drawHappy(unsigned long time, bool blink) {
  drawEyes(40, 28, 88, 28, 10, blink, 0, -2);
  int h = 10 + (int)(sin(time / 900.0) * 3);
  drawMouthHappy(42, 44, 44, h);
}

void drawLove(unsigned long time, bool blink) {
  drawEyes(40, 28, 88, 28, 10, blink, 0, 0);
  int heartSize = 10 + (int)(sin(time / 600.0) * 3);
  drawHeart(64, 42, heartSize);
}

void drawSurprised(unsigned long time, bool blink) {
  int radius = 12 + (int)(sin(time / 700.0) * 2);
  drawEyes(40, 26, 88, 26, radius, blink, 0, 0);
  int r = 8 + (int)(sin(time / 800.0) * 2);
  drawMouthOpen(64, 46, r);
}

void drawAngry(unsigned long time, bool blink) {
  drawEyes(40, 28, 88, 28, 10, blink, 0, 0);
  int angle = 15 + (int)(sin(time / 1000.0) * 4);
  display.drawLine(18, 14, 45, 22 + angle / 5, WHITE);
  display.drawLine(18, 15, 45, 23 + angle / 5, WHITE);
  display.drawLine(110, 14, 83, 22 + angle / 5, WHITE);
  display.drawLine(110, 15, 83, 23 + angle / 5, WHITE);
  drawMouthAngry(52, 50);
}

void drawSad(unsigned long time, bool blink) {
  drawEyes(40, 28, 88, 28, 10, blink, 0, 2);
  drawMouthSad(44, 48, 40, 10);
  int tearY = 42 + (int)(sin(time / 1200.0) * 4);
  display.drawLine(40, 38, 42, tearY, WHITE);
  display.drawLine(88, 38, 86, tearY, WHITE);
}

void drawLaughing(unsigned long time, bool blink) {
  drawEyes(40, 28, 88, 28, 10, blink, 0, -3);
  int w = 48 + (int)(sin(time / 700.0) * 4);
  drawMouthHappy(40, 44, w, 12);
  display.drawPixel(34, 32, WHITE);
  display.drawPixel(94, 32, WHITE);
}

void drawCrying(unsigned long time, bool blink) {
  drawEyes(40, 28, 88, 28, 10, blink, 0, 2);
  drawMouthSad(44, 48, 40, 8);
  for (int i = 0; i < 3; i++) {
    int yOff = 36 + i * 4 + (int)(sin(time / 900.0 + i) * 2);
    display.drawLine(40 - i * 2, 34 + i * 2, 42 - i * 2, yOff, WHITE);
    display.drawLine(88 + i * 2, 34 + i * 2, 86 + i * 2, yOff, WHITE);
  }
}

void drawDizzy(unsigned long time, bool blink) {
  drawEyes(40, 28, 88, 28, 8, blink, 0, 0);
  for (int r = 2; r < 10; r += 2) {
    display.drawCircle(40, 28, r, WHITE);
    display.drawCircle(88, 28, r, WHITE);
  }
  // mulut bergelombang
  for (int x = 48; x < 80; x += 2) {
    int y = 46 + (int)(sin(x / 3.0 + time / 600.0) * 4);
    display.drawPixel(x, y, WHITE);
  }
}

void drawTongueOut(unsigned long time, bool blink) {
  drawEyes(40, 28, 88, 28, 10, blink, 0, 0);
  drawMouthOpen(64, 44, 10);
  int tongueY = 50 + (int)(sin(time / 800.0) * 3);
  display.fillRoundRect(56, tongueY, 16, 12, 4, WHITE);
}

void drawCool(unsigned long time, bool blink) {
  // kacamata hitam
  display.drawLine(30, 24, 50, 28, WHITE);
  display.drawLine(30, 25, 50, 29, WHITE);
  display.drawLine(78, 28, 98, 24, WHITE);
  display.drawLine(78, 29, 98, 25, WHITE);
  drawMouthHappy(46, 46, 36, 6);
  drawStar(20, 18, 5);
  drawStar(108, 18, 5);
}

void drawRobot(unsigned long time, bool blink) {
  display.fillRect(30, 24, 20, 12, WHITE);
  display.fillRect(78, 24, 20, 12, WHITE);
  display.fillRect(34, 26, 12, 8, BLACK);
  display.fillRect(82, 26, 12, 8, BLACK);
  display.drawLine(64, 16, 64, 8, WHITE);
  display.fillCircle(64, 6, 4, WHITE);
  int mouthW = 20 + (int)(sin(time / 600.0) * 8);
  display.fillRect(54, 44, mouthW, 8, WHITE);
  display.fillRect(56, 46, mouthW - 4, 4, BLACK);
}

void drawHeartEyes(unsigned long time, bool blink) {
  drawHeart(40, 28, 10);
  drawHeart(88, 28, 10);
  drawMouthHappy(44, 44, 40, 10);
  int hx = 16 + (int)(sin(time / 1400.0) * 10);
  int hy = 12 + (int)(cos(time / 1200.0) * 5);
  drawHeart(hx, hy, 6);
  int hx2 = 112 + (int)(sin(time / 1100.0 + 2) * 10);
  int hy2 = 12 + (int)(cos(time / 1000.0 + 1) * 5);
  drawHeart(hx2, hy2, 6);
}

void drawWink(unsigned long time, bool blink) {
  bool leftBlink = (sin(time / 1800.0) > 0);
  if (leftBlink) {
    display.drawLine(30, 28, 50, 28, WHITE);
    display.drawLine(30, 29, 50, 29, WHITE);
  } else {
    display.fillCircle(40, 28, 10, WHITE);
    display.fillCircle(40, 28, 3, BLACK);
  }
  display.fillCircle(88, 28, 10, WHITE);
  display.fillCircle(88, 28, 3, BLACK);
  drawMouthHappy(44, 46, 40, 8);
}

void drawStarEyes(unsigned long time, bool blink) {
  drawStar(40, 28, 12);
  drawStar(88, 28, 12);
  drawMouthOpen(64, 46, 8);
  for (int i = 0; i < 4; i++) {
    int angle = i * 90 + (int)(time / 2500.0);
    int sx = 64 + 35 * cos(angle / 10.0);
    int sy = 30 + 25 * sin(angle / 10.0);
    drawStar(sx, sy, 4);
  }
}

void drawConfused(unsigned long time, bool blink) {
  drawEyes(40, 28, 88, 28, 10, blink, 0, 0);
  // alis miring
  display.drawLine(30, 18, 50, 22, WHITE);
  display.drawLine(78, 22, 98, 18, WHITE);
  drawMouthOpen(64, 46, 6);
}

void drawSleepy(unsigned long time, bool blink) {
  drawEyes(40, 28, 88, 28, 8, blink, 0, 0);
  // mata setengah tertutup
  display.drawLine(30, 28, 50, 28, WHITE);
  display.drawLine(78, 28, 98, 28, WHITE);
  drawMouthOpen(64, 46, 5);
  // Zzz
  display.setCursor(100, 10);
  display.setTextSize(1);
  display.setTextColor(WHITE);
  display.print("Z");
  display.setCursor(112, 4);
  display.print("z");
}

void drawSilly(unsigned long time, bool blink) {
  drawEyes(40, 28, 88, 28, 10, blink, 0, -2);
  // mulut miring
  display.drawLine(48, 50, 72, 44, WHITE);
  display.drawLine(48, 51, 72, 45, WHITE);
}

void drawNerd(unsigned long time, bool blink) {
  // kacamata bulat
  display.drawCircle(40, 28, 14, WHITE);
  display.drawCircle(88, 28, 14, WHITE);
  display.drawLine(26, 28, 26, 20, WHITE);
  display.drawLine(74, 28, 74, 20, WHITE);
  display.drawLine(26, 20, 74, 20, WHITE);
  drawMouthFlat(50, 48, 28);
}

void drawZombie(unsigned long time, bool blink) {
  drawEyes(40, 28, 88, 28, 10, blink, 0, 0);
  display.fillCircle(40, 28, 3, BLACK);
  display.fillCircle(88, 28, 3, BLACK);
  drawMouthAngry(52, 50);
  // luka
  display.drawLine(20, 18, 30, 14, WHITE);
  display.drawLine(100, 14, 110, 18, WHITE);
}

void drawAlien(unsigned long time, bool blink) {
  drawEyes(40, 24, 88, 24, 12, blink, 0, 0);
  // mulut kecil
  drawMouthOpen(64, 46, 5);
  // antena
  display.drawLine(40, 12, 36, 6, WHITE);
  display.drawLine(88, 12, 92, 6, WHITE);
  display.fillCircle(36, 6, 3, WHITE);
  display.fillCircle(92, 6, 3, WHITE);
}

void drawMonster(unsigned long time, bool blink) {
  drawEyes(40, 28, 88, 28, 10, blink, 0, 0);
  display.fillCircle(40, 28, 4, BLACK);
  display.fillCircle(88, 28, 4, BLACK);
  // mulut besar dengan gigi
  display.fillRoundRect(44, 44, 40, 12, 4, WHITE);
  display.fillRect(46, 46, 8, 8, BLACK);
  display.fillRect(58, 46, 8, 8, BLACK);
  display.fillRect(70, 46, 8, 8, BLACK);
  // tanduk
  display.fillTriangle(32, 16, 40, 8, 48, 16, WHITE);
  display.fillTriangle(80, 16, 88, 8, 96, 16, WHITE);
}

void drawPirate(unsigned long time, bool blink) {
  drawEyes(40, 28, 88, 28, 10, blink, 0, 0);
  // penutup mata kiri
  display.fillCircle(40, 28, 12, WHITE);
  display.drawLine(28, 28, 52, 28, BLACK);
  // mata kanan normal
  display.fillCircle(88, 28, 3, BLACK);
  drawMouthHappy(46, 46, 36, 8);
  // topi bajak laut
  display.fillTriangle(40, 8, 88, 8, 64, 2, WHITE);
}

void drawNinja(unsigned long time, bool blink) {
  // mata menyipit
  display.drawLine(30, 28, 50, 28, WHITE);
  display.drawLine(78, 28, 98, 28, WHITE);
  drawMouthFlat(50, 48, 28);
  // ikat kepala
  display.drawLine(30, 14, 98, 14, WHITE);
  display.drawLine(30, 15, 98, 15, WHITE);
}

void drawCowboy(unsigned long time, bool blink) {
  drawEyes(40, 28, 88, 28, 10, blink, 0, 0);
  drawMouthHappy(44, 46, 40, 8);
  // topi
  display.drawLine(24, 18, 104, 18, WHITE);
  display.drawLine(40, 8, 88, 8, WHITE);
  display.drawLine(24, 18, 40, 8, WHITE);
  display.drawLine(104, 18, 88, 8, WHITE);
}

// ==========================================
//  EFEK SPESIAL UNTUK SENTUHAN
// ==========================================

void drawSpecialEffect(unsigned long time) {
  switch(specialEffectType) {
    case 1: { // Happy - ledakan hati
      drawHappy(time, false);
      for (int i = 0; i < 6; i++) {
        int angle = i * 60 + (time / 300);
        int radius = 20 + (int)(sin(time / 500.0 + i) * 10);
        int hx = 64 + radius * cos(angle / 10.0);
        int hy = 32 + radius * sin(angle / 10.0);
        drawHeart(hx, hy, 4);
      }
      break;
    }
    case 2: { // Surprise - bintang berkilau
      drawSurprised(time, false);
      for (int i = 0; i < 8; i++) {
        int angle = i * 45 + (time / 400);
        int radius = 25 + (int)(sin(time / 600.0 + i) * 8);
        int sx = 64 + radius * cos(angle / 10.0);
        int sy = 32 + radius * sin(angle / 10.0);
        drawStar(sx, sy, 5);
      }
      break;
    }
    case 3: { // Angry - petir dan api
      drawAngry(time, false);
      drawLightning(20, 16, 12);
      drawLightning(108, 16, 12);
      drawFire(30, 40, 10);
      drawFire(98, 40, 10);
      break;
    }
  }
}

// ==========================================
//  PEMILIH EMOJI OTOMATIS
// ==========================================

void drawAutoEmoji(int index, unsigned long time, bool blink) {
  switch(index) {
    case 0: drawNormal(time, blink); break;
    case 1: drawHappy(time, blink); break;
    case 2: drawLove(time, blink); break;
    case 3: drawSurprised(time, blink); break;
    case 4: drawAngry(time, blink); break;
    case 5: drawSad(time, blink); break;
    case 6: drawLaughing(time, blink); break;
    case 7: drawCrying(time, blink); break;
    case 8: drawDizzy(time, blink); break;
    case 9: drawTongueOut(time, blink); break;
    case 10: drawCool(time, blink); break;
    case 11: drawRobot(time, blink); break;
    case 12: drawHeartEyes(time, blink); break;
    case 13: drawWink(time, blink); break;
    case 14: drawStarEyes(time, blink); break;
    case 15: drawConfused(time, blink); break;
    case 16: drawSleepy(time, blink); break;
    case 17: drawSilly(time, blink); break;
    case 18: drawNerd(time, blink); break;
    case 19: drawZombie(time, blink); break;
    case 20: drawAlien(time, blink); break;
    case 21: drawMonster(time, blink); break;
    case 22: drawPirate(time, blink); break;
    case 23: drawNinja(time, blink); break;
    case 24: drawCowboy(time, blink); break;
    default: drawNormal(time, blink); break;
  }
}

// ==========================================
//  HANDLER IDLE (perubahan natural)
// ==========================================

void handleIdleAnimation(unsigned long currentMillis) {
  // Ganti emoji secara acak antara 3-5 detik
  if (currentMillis - lastAutoChange > autoChangeInterval) {
    autoEmojiIndex = (autoEmojiIndex + 1) % AUTO_EMOJI_COUNT;
    lastAutoChange = currentMillis;
    autoChangeInterval = random(3000, 5000);
  }

  // Kedipan acak
  if (!isBlinking && (currentMillis - lastBlinkTime > nextBlinkInterval)) {
    isBlinking = true;
    blinkStartTime = currentMillis;
  }
  if (isBlinking) {
    if (currentMillis - blinkStartTime > 180) {
      isBlinking = false;
      lastBlinkTime = currentMillis;
      nextBlinkInterval = random(2500, 6000);
    }
  }

  drawAutoEmoji(autoEmojiIndex, currentMillis, isBlinking);
}

// ==========================================
//  SETUP
// ==========================================

void setup() {
  Serial.begin(115200);
  pinMode(TOUCH_PIN, INPUT);

  Wire.begin(I2C_SDA, I2C_SCL);

  if (!display.begin(SSD1306_SWITCHCAPVCC, 0x3C)) {
    Serial.println(F("OLED gagal inisialisasi!"));
    for (;;);
  }

  randomSeed(analogRead(0));
  display.clearDisplay();
  display.setTextSize(1);
  display.setTextColor(WHITE);
}

// ==========================================
//  LOOP UTAMA
// ==========================================

void loop() {
  unsigned long currentMillis = millis();

  // ---------- BACA SENSOR SENTUH ----------
  int reading = digitalRead(TOUCH_PIN);
  if (reading != lastTouchState) {
    lastDebounceTime = currentMillis;
  }
  if ((currentMillis - lastDebounceTime) > debounceDelay) {
    if (reading != buttonState) {
      buttonState = reading;
      if (buttonState == HIGH) {
        tapCount++;
        lastTapTime = currentMillis;
        tapResolved = false;
      }
    }
  }
  lastTouchState = reading;

  // ---------- PROSES TAP ----------
  if (!tapResolved && (currentMillis - lastTapTime > tapTimeout)) {
    if (tapCount == 1) {
      currentEmotion = HAPPY;
      specialEffectType = 1;
      specialEffectActive = true;
      specialEffectStart = currentMillis;
    } else if (tapCount == 2) {
      currentEmotion = SURPRISED;
      specialEffectType = 2;
      specialEffectActive = true;
      specialEffectStart = currentMillis;
    } else if (tapCount >= 3) {
      currentEmotion = ANGRY;
      specialEffectType = 3;
      specialEffectActive = true;
      specialEffectStart = currentMillis;
    }
    emotionStartTime = currentMillis;
    tapCount = 0;
    tapResolved = true;
  }

  // ---------- RESET KE IDLE ----------
  if (currentEmotion != IDLE && (currentMillis - emotionStartTime > emotionDuration)) {
    currentEmotion = IDLE;
    specialEffectActive = false;
  }

  // ---------- RENDER ----------
  display.clearDisplay();

  if (specialEffectActive && (currentMillis - specialEffectStart < 2000)) {
    drawSpecialEffect(currentMillis);
  } else {
    switch (currentEmotion) {
      case IDLE:
        handleIdleAnimation(currentMillis);
        break;
      case HAPPY:
        drawHappy(currentMillis, false);
        break;
      case SURPRISED:
        drawSurprised(currentMillis, false);
        break;
      case ANGRY:
        drawAngry(currentMillis, false);
        break;
    }
  }

  display.display();
}