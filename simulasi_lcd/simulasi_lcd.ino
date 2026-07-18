/*
 * OSCAR_LCD_SIMULATOR.ino
 * Simulasi prototipe OSCAR di LCD I2C 16x2
 * Menampilkan semua tahapan secara berurutan
 * 
 * Koneksi:
 * ESP32    LCD
 * 5V    -> VCC
 * GND   -> GND
 * GPIO21 -> SDA
 * GPIO22 -> SCL
 */

#include <Wire.h>
#include <LiquidCrystal_I2C.h>

// Coba alamat 0x27 atau 0x3F
#define LCD_ADDR 0x27
#define LCD_COLS 16
#define LCD_ROWS 2

LiquidCrystal_I2C lcd(LCD_ADDR, LCD_COLS, LCD_ROWS);

unsigned long lastChange = 0;
int stage = 0;
int cycleCount = 0;

// ==========================================
// FUNGSI BANTUAN
// ==========================================
void lcdClear() {
  lcd.clear();
  delay(200);
}

void lcdPrint(int row, const char* msg) {
  lcd.setCursor(0, row);
  lcd.print(msg);
}

// ==========================================
// TAHAPAN TAMPILAN
// ==========================================
void stageStartup() {
  lcdClear();
  lcdPrint(0, "OSCAR v3.0");
  lcdPrint(1, "Initializing...");
  Serial.println("[LCD] Startup");
}

void stageLoading() {
  lcdClear();
  lcdPrint(0, "Loading Model");
  lcdPrint(1, "Please wait...");
  Serial.println("[LCD] Loading Model");
}

void stageReady() {
  lcdClear();
  lcdPrint(0, "Model Ready");
  lcdPrint(1, "Connecting ESP32");
  Serial.println("[LCD] Model Ready");
}

void stageConnecting() {
  lcdClear();
  lcdPrint(0, "Connecting ESP32");
  lcdPrint(1, "Port: /dev/ttyUSB0");
  Serial.println("[LCD] Connecting...");
}

void stageConnected() {
  lcdClear();
  lcdPrint(0, "ESP32 Connected");
  lcdPrint(1, "Reading sensors...");
  Serial.println("[LCD] Connected");
}

void stageWaiting() {
  lcdClear();
  lcdPrint(0, "Waiting Sensor");
  lcdPrint(1, "Data...");
  Serial.println("[LCD] Waiting Data");
}

void stageReading(float m, float l, float i) {
  lcdClear();
  char line1[17], line2[17];
  snprintf(line1, sizeof(line1), "m:%.1f l:%.2f", m, l);
  snprintf(line2, sizeof(line2), "IL8:%.1f", i);
  lcdPrint(0, line1);
  lcdPrint(1, line2);
  Serial.printf("[LCD] Reading: m=%.2f l=%.2f i=%.2f\n", m, l, i);
}

void stageProcessing() {
  lcdClear();
  lcdPrint(0, "Processing...");
  lcdPrint(1, "GNN Inference");
  Serial.println("[LCD] Processing");
}

void stageResultNormal(float prob, float il8, float lactate) {
  lcdClear();
  char line1[17], line2[17];
  snprintf(line1, sizeof(line1), "NORMAL %.1f%%", prob*100);
  snprintf(line2, sizeof(line2), "IL8:%.0f L:%.2f", il8, lactate);
  lcdPrint(0, line1);
  lcdPrint(1, line2);
  Serial.printf("[LCD] Result: NORMAL (%.1f%%)\n", prob*100);
}

void stageResultOSCC(float prob, float il8, float lactate) {
  lcdClear();
  char line1[17], line2[17];
  snprintf(line1, sizeof(line1), "OSCC %.1f%%", prob*100);
  snprintf(line2, sizeof(line2), "IL8:%.0f L:%.2f", il8, lactate);
  lcdPrint(0, line1);
  lcdPrint(1, line2);
  Serial.printf("[LCD] Result: OSCC (%.1f%%)\n", prob*100);
}

void stageAlert(float prob) {
  lcdClear();
  char line2[17];
  snprintf(line2, sizeof(line2), "Prob: %.1f%%", prob*100);
  lcdPrint(0, "OSCC DETECTED");
  lcdPrint(1, line2);
  Serial.println("[LCD] ALERT!");
}

void stageShutdown() {
  lcdClear();
  lcdPrint(0, "OSCAR Stopped");
  lcdPrint(1, "Goodbye");
  Serial.println("[LCD] Shutdown");
}

// ==========================================
// TEST LCD (BLINK)
// ==========================================
void testLCD() {
  lcd.backlight();
  lcd.clear();
  lcd.print("Testing...");
  delay(1000);
  for (int i = 0; i < 3; i++) {
    lcd.noBacklight();
    delay(300);
    lcd.backlight();
    delay(300);
  }
  lcd.clear();
}

// ==========================================
// SETUP
// ==========================================
void setup() {
  Serial.begin(115200);
  Wire.begin();
  
  // Inisialisasi LCD
  lcd.init();
  lcd.backlight();
  
  // Test LCD
  testLCD();
  
  Serial.println("OSCAR LCD Simulator Started");
  Serial.println("Cycle count: 0");
  
  stage = 0;
  lastChange = millis();
}

// ==========================================
// LOOP
// ==========================================
void loop() {
  unsigned long now = millis();
  
  // Ganti stage setiap 3 detik
  if (now - lastChange >= 3000) {
    lastChange = now;
    stage++;
  }
  
  // Data simulasi (di-generate ulang setiap siklus)
  static float mirna = 0, lactate = 0, il8 = 0, prob = 0;
  static bool isOSCC = false;
  
  // Reset stage setelah shutdown
  if (stage > 11) {
    stage = 0;
    cycleCount++;
    Serial.printf("--- NEW CYCLE %d ---\n", cycleCount);
  }
  
  // Generate data baru saat masuk stage reading
  if (stage == 6) {
    mirna = random(50, 1000) / 100.0;      // 0.50 - 10.00
    lactate = random(30, 350) / 100.0;     // 0.30 - 3.50
    il8 = random(30, 600);                 // 30 - 600
    prob = random(1, 100) / 100.0;         // 0.01 - 1.00
    isOSCC = (prob > 0.5);
  }
  
  // Tampilkan stage
  switch(stage) {
    case 0:  stageStartup();     break;
    case 1:  stageLoading();     break;
    case 2:  stageReady();       break;
    case 3:  stageConnecting();  break;
    case 4:  stageConnected();   break;
    case 5:  stageWaiting();     break;
    case 6:  stageReading(mirna, lactate, il8); break;
    case 7:  stageProcessing();  break;
    case 8:
      if (isOSCC) stageResultOSCC(prob, il8, lactate);
      else stageResultNormal(prob, il8, lactate);
      break;
    case 9:
      if (isOSCC && prob > 0.8) stageAlert(prob);
      else {
        if (isOSCC) stageResultOSCC(prob, il8, lactate);
        else stageResultNormal(prob, il8, lactate);
      }
      break;
    case 10: stageShutdown();    break;
    default: break;
  }
  
  delay(100);
}