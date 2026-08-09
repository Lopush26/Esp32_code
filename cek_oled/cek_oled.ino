#include <Wire.h>
#include <Adafruit_GFX.h>
#include <Adafruit_SSD1306.h>

// Ukuran Layar OLED (128x64)
#define SCREEN_WIDTH 128
#define SCREEN_HEIGHT 64

// Konfigurasi Pin I2C 
#define SDA_PIN 9   // GPIO 9 sebagai SDA
#define SCL_PIN 8   // GPIO 8 sebagai SCL

// Alamat I2C umum OLED: 0x3C
#define OLED_RESET -1
#define SCREEN_ADDRESS 0x3C 

Adafruit_SSD1306 display(SCREEN_WIDTH, SCREEN_HEIGHT, &Wire, OLED_RESET);

void setup() {
  Serial.begin(115200);
  delay(1000);
  
  Serial.println("\n--- Memulai Tes (GPIO 9=SDA, GPIO 8=SCL) ---");

  // Inisialisasi I2C: Format Wire.begin(SDA, SCL)
  Wire.begin(SDA_PIN, SCL_PIN);

  // Inisialisasi OLED
  if (!display.begin(SSD1306_SWITCHCAPVCC, SCREEN_ADDRESS)) {
    Serial.println(F("[GAGAL] OLED tidak terdeteksi! Cek kabel/alamat I2C."));
    for (;;); // Berhenti jika gagal
  }

  Serial.println(F("[BERHASIL] Layar OLED Terhubung!"));

  // Bersihkan layar
  display.clearDisplay();

  // Tampilkan Teks Pengujian
  display.setTextSize(1);
  display.setTextColor(SSD1306_WHITE);
  display.setCursor(0, 10);
  display.println(F("ESP32 Test OK"));
  
  display.setTextSize(2);
  display.setCursor(0, 30);
  display.println(F("SDA:9 SCL:8"));
  
  display.display();
}

void loop() {
  // Indikator kedip di pojok kanan atas
  static boolean status = false;
  
  display.fillRect(110, 0, 10, 10, status ? SSD1306_WHITE : SSD1306_BLACK);
  display.display();
  
  status = !status;
  delay(500);
}