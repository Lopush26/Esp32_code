// oscar_esp32_dummy_debug.ino
// ESP32 - Kirim Data Dummy Biomarker ke Raspberry Pi via UART
// Format: mirna,lactate,il8,timestamp
// Frekuensi: 10 Hz (setiap 100 ms)
// Fitur Debug: LED status, Serial Monitor log, error handling.

#include <Arduino.h>

// ============================================
// KONFIGURASI UART
// ============================================
#define SERIAL_BAUD 115200
#define SEND_INTERVAL_MS 1000   // 10 Hz

// Pin UART2 (ESP32)
#define RPI_TX 17
#define RPI_RX 16

// Pin LED built-in (biasanya GPIO2 pada banyak board ESP32)
#define LED_BUILTIN 2

// ============================================
// VARIABEL GLOBAL
// ============================================
unsigned long lastSendTime = 0;
unsigned long lastStatusTime = 0;
unsigned long counter = 0;
bool uartReady = false;

// ============================================
// SETUP
// ============================================
void setup() {
  // Serial monitor untuk debugging (USB)
  Serial.begin(SERIAL_BAUD);
  
  // Serial2 untuk komunikasi ke Raspberry Pi
  Serial2.begin(SERIAL_BAUD, SERIAL_8N1, RPI_RX, RPI_TX);
  
  // LED built-in sebagai indikator
  pinMode(LED_BUILTIN, OUTPUT);
  digitalWrite(LED_BUILTIN, LOW); // matikan dulu

  Serial.println("=================================");
  Serial.println("OSCAR ESP32 - Dummy Data Sender");
  Serial.println("Debug version with LED indicator");
  Serial.println("=================================");
  Serial.print("UART2 configured: TX=GPIO17, RX=GPIO16, Baud=");
  Serial.println(SERIAL_BAUD);
  
  // Kirim sinyal siap ke Raspberry Pi
  Serial.println("Sending OSCAR_READY...");
  Serial2.println("OSCAR_READY");
  delay(1000);
  
  // Cek apakah Serial2 siap
  if (Serial2) {
    uartReady = true;
    Serial.println("✅ UART2 is ready.");
    digitalWrite(LED_BUILTIN, HIGH); // LED menyala (indikasi siap)
    delay(500);
    digitalWrite(LED_BUILTIN, LOW);
  } else {
    Serial.println("❌ UART2 not ready!");
    uartReady = false;
  }
  
  Serial.println("Starting main loop...");
}

// ============================================
// LOOP UTAMA
// ============================================
void loop() {
  unsigned long currentMillis = millis();
  
  // ============================================
  // KIRIM DATA DUMMY SETIAP 100 ms
  // ============================================
  if (currentMillis - lastSendTime >= SEND_INTERVAL_MS) {
    lastSendTime = currentMillis;
    counter++;
    
    // Generate data dummy
    float mirna = 0.5 + 8.0 * sin(counter * 0.01) + random(0, 100) / 1000.0;
    float lactate = 0.5 + 2.5 * sin(counter * 0.015 + 1.0) + random(0, 100) / 1000.0;
    float il8 = 10.0 + 90.0 * sin(counter * 0.02 + 2.0) + random(0, 100) / 10.0;
    
    if (mirna < 0) mirna = 0;
    if (lactate < 0) lactate = 0;
    if (il8 < 0) il8 = 0;
    
    unsigned long timestamp = millis() / 1000;
    
    // Format CSV
    String dataString = String(mirna, 2) + "," + 
                        String(lactate, 2) + "," + 
                        String(il8, 2) + "," + 
                        String(timestamp);
    
    // Kirim ke Raspberry Pi via Serial2
    if (uartReady && Serial2) {
      size_t sent = Serial2.println(dataString);
      if (sent == 0) {
        Serial.println("❌ Failed to send data over UART2");
      } else {
        // LED blink cepat saat kirim data
        digitalWrite(LED_BUILTIN, HIGH);
        delayMicroseconds(100);
        digitalWrite(LED_BUILTIN, LOW);
      }
    } else {
      Serial.println("❌ UART2 not ready! Skipping send.");
    }
    
    // Debug log setiap 10 kali kirim (1 detik)
    if (counter % 10 == 0) {
      Serial.print("📤 Sent #");
      Serial.print(counter);
      Serial.print(": ");
      Serial.println(dataString);
    }
  }
  
  // ============================================
  // BACA BALASAN DARI RASPBERRY PI
  // ============================================
  if (Serial2.available()) {
    String response = Serial2.readStringUntil('\n');
    if (response.length() > 0) {
      Serial.print("📩 RPi response: ");
      Serial.println(response);
      // Kedip LED saat menerima balasan (2 kali cepat)
      for (int i=0; i<2; i++) {
        digitalWrite(LED_BUILTIN, HIGH);
        delay(50);
        digitalWrite(LED_BUILTIN, LOW);
        delay(50);
      }
    }
  }
  
  // ============================================
  // STATUS PERIODIK (setiap 5 detik)
  // ============================================
  if (currentMillis - lastStatusTime >= 5000) {
    lastStatusTime = currentMillis;
    Serial.print("💡 Status: UART2 ready=");
    Serial.print(uartReady ? "YES" : "NO");
    Serial.print(", Counter=");
    Serial.print(counter);
    Serial.print(", Millis=");
    Serial.println(millis());
  }
}