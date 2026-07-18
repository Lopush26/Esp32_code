#include <ThreeWire.h>  
#include <RtcDS1302.h>

// 1. Definisi Pin Komponen
const int PIN_RST = 19;
const int PIN_CLK = 22;
const int PIN_DAT = 21;

const int PIN_LDR = 34;      // Dihubungkan ke kaki AO (Analog Output) sensor
const int PIN_MERAH = 13;
const int PIN_KUNING = 12;
const int PIN_HIJAU = 14;

// 2. Inisialisasi Modul RTC DS1302
ThreeWire myWire(PIN_DAT, PIN_CLK, PIN_RST);
RtcDS1302<ThreeWire> Rtc(myWire);

// 3. Konfigurasi Batas Sensor (Ambang Gelap)
const int AMBANG_GELAP = 2500; 

void setup() {
  // Membuka jalur komunikasi serial dengan baud rate 115200
  Serial.begin(115200);
  delay(1000); 
  
  Serial.println("=========================================");
  Serial.println("Sistem Smart Street Light Sedang Memulai...");
  Serial.println("=========================================");

  // Set pin LED sebagai OUTPUT
  pinMode(PIN_MERAH, OUTPUT);
  pinMode(PIN_KUNING, OUTPUT);
  pinMode(PIN_HIJAU, OUTPUT);

  // Inisialisasi RTC
  Rtc.Begin();

  // --- BAGIAN CEK ERROR RTC ---
  // Cek 1: Apakah chip RTC merespon dan berdetak?
  if (!Rtc.GetIsRunning()) {
    Serial.println("[ERROR] Modul RTC DS1302 tidak berdetak/berjalan!");
    Serial.println("[SOLUSI] Periksa kabel CLK/DAT/RST atau pastikan baterai kancing RTC terpasang.");
    Rtc.SetIsRunning(true); 
  } else {
    Serial.println("[OK] Modul RTC terdeteksi dan aktif.");
  }

  // Cek 2: Apakah data waktu di dalam RTC valid?
  if (!Rtc.IsDateTimeValid()) {
    Serial.println("[PERINGATAN] Data waktu RTC tidak valid (mungkin baru ganti baterai).");
    Serial.println("[INFO] Sinkronisasi waktu otomatis dengan laptop saat compile...");
    
    RtcDateTime compiled = RtcDateTime(__DATE__, __TIME__);
    Rtc.SetDateTime(compiled);
  } else {
    Serial.println("[OK] Data waktu RTC aman dan sinkron.");
  }
  Serial.println("=========================================\n");
}

void loop() {
  // Proteksi jika di tengah jalan komunikasi RTC terputus atau datanya rusak
  if (!Rtc.IsDateTimeValid()) {
    Serial.println("[ERROR] Gagal membaca data valid dari RTC! Periksa kabel jumper.");
    // Blink semua lampu sebagai indikator hardware error
    digitalWrite(PIN_MERAH, HIGH); digitalWrite(PIN_KUNING, HIGH); digitalWrite(PIN_HIJAU, HIGH);
    delay(500);
    digitalWrite(PIN_MERAH, LOW); digitalWrite(PIN_KUNING, LOW); digitalWrite(PIN_HIJAU, LOW);
    delay(500);
    return; // Lewati sisa kode loop dan ulangi cek dari atas
  }

  // 1. Ambil data waktu dari RTC setelah dipastikan valid
  RtcDateTime now = Rtc.GetDateTime();

  int jam = now.Hour();
  int menit = now.Minute();
  int detik = now.Second();

  // 2. Membaca Nilai Intensitas Cahaya dari AO LDR
  int nilaiLDR = analogRead(PIN_LDR);

  // 3. Tampilkan Data Sensor ke Serial Monitor
  Serial.print("Jam RTC: ");
  if (jam < 10) Serial.print("0"); Serial.print(jam); Serial.print(":");
  if (menit < 10) Serial.print("0"); Serial.print(menit); Serial.print(":");
  if (detik < 10) Serial.print("0"); Serial.print(detik);
  
  Serial.print(" | Nilai Analog LDR (AO): ");
  Serial.print(nilaiLDR);

  // 4. Logika Penentuan Kondisi
  bool sudahMalam = (jam >= 18 || jam < 6); // Definisi malam: Jam 18:00 sore - 05:59 pagi
  bool kondisiGelap = (nilaiLDR > AMBANG_GELAP);

  // 5. Eksekusi Status Lampu Lalu Lintas
  if (sudahMalam && kondisiGelap) {
    Serial.println(" -> [STATUS] MALAM & GELAP: Lampu Merah (Utama) MENYALA.");
    digitalWrite(PIN_MERAH, HIGH);
    digitalWrite(PIN_KUNING, LOW);
    digitalWrite(PIN_HIJAU, LOW);
  } 
  else if (sudahMalam || kondisiGelap) {
    Serial.println(" -> [STATUS] TRANSISI/SIAGA: Lampu Kuning MENYALA.");
    digitalWrite(PIN_MERAH, LOW);
    digitalWrite(PIN_KUNING, HIGH);
    digitalWrite(PIN_HIJAU, LOW);
  } 
  else {
    Serial.println(" -> [STATUS] SIANG & TERANG: Lampu Hijau (Standby) MENYALA.");
    digitalWrite(PIN_MERAH, LOW);
    digitalWrite(PIN_KUNING, LOW);
    digitalWrite(PIN_HIJAU, HIGH);
  }

  delay(1000); 
}