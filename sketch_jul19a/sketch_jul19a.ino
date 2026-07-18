#include <Wire.h>
#include <LiquidCrystal_I2C.h>

// Inisialisasi LCD. Biasanya alamat I2C LCD adalah 0x27 atau 0x3F.
// Untuk LCD 16x2 -> (0x27, 16, 2). Jika pakai 20x4 -> (0x27, 20, 4).
LiquidCrystal_I2C lcd(0x27, 16, 2);

void setup() {
  Serial.begin(115200);
  delay(1000);
  
  Serial.println("=== Memulai Uji Coba LCD ===");

  // Inisialisasi LCD
  lcd.init();
  
  // Menyalakan lampu latar (backlight)
  lcd.backlight();

  // --- TES 1: Teks Statis Biasa ---
  lcd.setCursor(0, 0); // Kolom 0, Baris 0 (Baris atas)
  lcd.print("LCD Test: OK!");
  
  lcd.setCursor(0, 1); // Kolom 0, Baris 1 (Baris bawah)
  lcd.print("ESP32 Connected");
  
  Serial.println("[OK] Menampilkan teks awal di LCD.");
  delay(3000); // Tampilkan selama 3 detik
}

void loop() {
  // --- TES 2: Efek Lampu Berkedip (Blink Backlight) ---
  lcd.clear();
  lcd.setCursor(0, 0);
  lcd.print("Testing Blinking");
  Serial.println("[TES] Menguji Backlight LCD...");
  
  for(int i = 0; i < 3; i++) {
    lcd.noBacklight();
    delay(400);
    lcd.backlight();
    delay(400);
  }

  // --- TES 3: Teks Berjalan (Scrolling Text) ---
  lcd.clear();
  lcd.setCursor(0, 0);
  lcd.print("Testing Scroll..");
  delay(1000);
  
  lcd.clear();
  lcd.setCursor(0, 0);
  lcd.print("Halo Rifaldi! ");
  lcd.setCursor(0, 1);
  lcd.print("Informatika UNHAS");
  Serial.println("[TES] Menguji Teks Berjalan...");

  // Geser teks ke kiri sebanyak 16 kali
  for (int positionCounter = 0; positionCounter < 16; positionCounter++) {
    lcd.scrollDisplayLeft();
    delay(250);
  }
  
  delay(1000);
  lcd.clear();

  // --- TES 4: Penghitung Angka (Counter Loop) ---
  lcd.setCursor(0, 0);
  lcd.print("Sistem Berjalan:");
  Serial.println("[TES] Menguji Fitur Live Counter...");
  
  for (int counter = 1; counter <= 5; counter++) {
    lcd.setCursor(0, 1);
    lcd.print("Detik ke: ");
    lcd.print(counter);
    delay(1000);
  }
  
  lcd.clear();
}