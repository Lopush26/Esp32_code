#include <Wire.h>
#include <LiquidCrystal_I2C.h>

int lcdColumns = 16;
int lcdRows = 2;
LiquidCrystal_I2C lcd(0x27, lcdColumns, lcdRows);  

void runningText(int baris, String teks, int delayWaktu) {
  String teksPenuh = "                " + teks + "                ";
  
  for (int posisi = 0; posisi < teksPenuh.length() - 16; posisi++) {
    lcd.setCursor(0, baris);
    lcd.print(teksPenuh.substring(posisi, posisi + 16));
    delay(delayWaktu); 
  }
}

void setup() {
  lcd.init();                     
  lcd.backlight();
  lcd.clear();
}

void loop() {
  // --- INTRO / VERSE (Tempo Santai tapi Nge-beat) ---
  // Delay 230ms pas dengan struktur 128 BPM lagu ini
  runningText(0, "Show you off, tonight I wanna show you off", 230);
  delay(200); // jeda antar lirik
  
  runningText(1, "What you got, a billion could've never bought", 230);
  lcd.clear();
  delay(400);

  // --- REFF / CHORUS (Masuk ke bagian "Beauty and a Beat") ---
  // Di bagian ini teks berjalan di baris atas, lalu disusul baris bawah
  runningText(0, "We gonna party like it's 3012 tonight!", 200); 
  delay(100);
  
  runningText(1, "I just wanna show you a good time...", 200);
  lcd.clear();
  delay(400);

  // --- THE HOOK ---
  runningText(0, "All I need is a beauty and a beat", 180);
  runningText(1, "Who can make my life complete!", 180);
  
  // Bersihkan layar total sebelum lagu mengulang dari awal
  lcd.clear();
  delay(1500); 
}