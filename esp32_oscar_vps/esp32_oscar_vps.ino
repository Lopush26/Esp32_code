/**
 * @file oscar_esp32_vps.ino
 * @brief OSCAR ESP32 - Kirim data ke VPS, tampilkan hasil di LCD
 * @version 6.1
 * 
 * I2C pin baru: SDA=GPIO16, SCL=GPIO17
 */

#include <Wire.h>
#include <LiquidCrystal_I2C.h>
#include <WiFi.h>
#include <HTTPClient.h>
#include <ArduinoJson.h>

// ============================
//  KONFIGURASI WI-FI
// ============================
const char* WIFI_SSID = "Faldi";         
const char* WIFI_PASSWORD = "iloveyou"; 

// ============================
//  KONFIGURASI VPS
// ============================
const char* VPS_URL = "http://172.104.190.35:5000/predict";

// ============================
//  KONFIGURASI I2C (PIN BARU)
// ============================
#define I2C_SDA 16   // Ganti dari 21 ke 16
#define I2C_SCL 17   // Ganti dari 22 ke 17

// ============================
//  KONFIGURASI LCD
// ============================
#define LCD_ADDRESS 0x27   // Coba 0x27 atau 0x3F
#define LCD_COLS 16
#define LCD_ROWS 2

// ============================
//  PIN LMP91000
// ============================
constexpr uint8_t EN_LMP1 = 23;
constexpr uint8_t EN_LMP2 = 14;
constexpr uint8_t EN_LMP3 = 25;
constexpr uint8_t ADC_LMP1 = 34;
constexpr uint8_t ADC_LMP2 = 35;
constexpr uint8_t ADC_LMP3 = 32;

// ============================
//  OBJEK GLOBAL
// ============================
LiquidCrystal_I2C lcd(LCD_ADDRESS, LCD_COLS, LCD_ROWS);
unsigned long lastSendTime = 0;
const unsigned long SEND_INTERVAL = 5000; // Kirim setiap 5 detik

// ============================
//  FUNGSI LMP
// ============================
inline void enableLMP(uint8_t en_pin) { digitalWrite(en_pin, LOW); }
inline void disableLMP(uint8_t en_pin) { digitalWrite(en_pin, HIGH); }

bool configureLMP(uint8_t en_pin) {
    enableLMP(en_pin);
    delay(10);
    Wire.beginTransmission(0x28);
    Wire.write(0x10); Wire.write(0x00);
    uint8_t e1 = Wire.endTransmission();
    Wire.beginTransmission(0x28);
    Wire.write(0x11); Wire.write(0x00);
    uint8_t e2 = Wire.endTransmission();
    Wire.beginTransmission(0x28);
    Wire.write(0x12); Wire.write(0x03);
    uint8_t e3 = Wire.endTransmission();
    disableLMP(en_pin);
    return (e1 == 0 && e2 == 0 && e3 == 0);
}

float readVoltage(uint8_t adc_pin, uint8_t en_pin) {
    enableLMP(en_pin);
    delay(5);
    int raw = analogRead(adc_pin);
    disableLMP(en_pin);
    return (raw / 4095.0) * 3300.0;
}

// ============================
//  LCD FUNCTIONS
// ============================
void lcdDisplay(const char* line1, const char* line2) {
    lcd.clear();
    lcd.setCursor(0, 0);
    lcd.print(line1);
    lcd.setCursor(0, 1);
    lcd.print(line2);
}

// ============================
//  SETUP
// ============================
void setup() {
    Serial.begin(115200);
    Serial.println("\n=== OSCAR ESP32 VPS v6.1 ===");

    // ============================================
    // INISIALISASI I2C DENGAN PIN BARU
    // ============================================
    Wire.begin(I2C_SDA, I2C_SCL);
    Wire.setClock(100000);
    Serial.printf("✅ I2C initialized on SDA=%d, SCL=%d\n", I2C_SDA, I2C_SCL);

    // ============================================
    // LCD
    // ============================================
    lcd.init();
    lcd.backlight();
    lcdDisplay("OSCAR v6.1", "I2C OK");
    delay(1000);

    // ============================================
    // WiFi
    // ============================================
    lcdDisplay("WiFi", "Connecting...");
    WiFi.begin(WIFI_SSID, WIFI_PASSWORD);
    int attempts = 0;
    while (WiFi.status() != WL_CONNECTED && attempts < 30) {
        delay(500);
        Serial.print(".");
        attempts++;
    }
    if (WiFi.status() == WL_CONNECTED) {
        Serial.println("\n✅ WiFi OK");
        lcdDisplay("WiFi OK", WiFi.localIP().toString().c_str());
    } else {
        Serial.println("\n❌ WiFi failed");
        lcdDisplay("WiFi Error", "Check SSID/PW");
    }

    // ============================================
    // LMP91000
    // ============================================
    pinMode(EN_LMP1, OUTPUT);
    pinMode(EN_LMP2, OUTPUT);
    pinMode(EN_LMP3, OUTPUT);
    digitalWrite(EN_LMP1, HIGH);
    digitalWrite(EN_LMP2, HIGH);
    digitalWrite(EN_LMP3, HIGH);

    analogReadResolution(12);

    bool ok = configureLMP(EN_LMP1) && configureLMP(EN_LMP2) && configureLMP(EN_LMP3);
    if (ok) {
        Serial.println("✅ LMP OK");
        lcdDisplay("LMP OK", "Ready");
    } else {
        Serial.println("❌ LMP error");
        lcdDisplay("LMP Error", "Check wiring");
    }
    delay(1000);
    lcdDisplay("Reading", "Sensors...");
}

// ============================
//  LOOP
// ============================
void loop() {
    unsigned long now = millis();

    // Baca sensor
    float v_mirna = readVoltage(ADC_LMP1, EN_LMP1);
    float v_il8 = readVoltage(ADC_LMP2, EN_LMP2);
    float v_lactate = readVoltage(ADC_LMP3, EN_LMP3);

    // Kirim ke VPS setiap interval
    if (now - lastSendTime >= SEND_INTERVAL) {
        lastSendTime = now;

        if (WiFi.status() != WL_CONNECTED) {
            Serial.println("❌ WiFi not connected");
            lcdDisplay("WiFi Error", "Reconnecting...");
            WiFi.reconnect();
            return;
        }

        HTTPClient http;
        http.begin(VPS_URL);
        http.addHeader("Content-Type", "application/json");

        StaticJsonDocument<128> doc;
        doc["mirna"] = v_mirna;
        doc["lactate"] = v_lactate;
        doc["il8"] = v_il8;

        String payload;
        serializeJson(doc, payload);
        Serial.print("📤 Sending: ");
        Serial.println(payload);

        int httpCode = http.POST(payload);
        if (httpCode > 0) {
            String response = http.getString();
            Serial.print("📩 Response: ");
            Serial.println(response);

            if (httpCode == 200) {
                StaticJsonDocument<256> respDoc;
                DeserializationError error = deserializeJson(respDoc, response);
                if (!error) {
                    const char* pred = respDoc["pred_class"];
                    float prob = respDoc["probability"];
                    Serial.printf("✅ Prediksi: %s (%.1f%%)\n", pred, prob);
                    // Tampilkan di LCD
                    char line1[17], line2[17];
                    snprintf(line1, sizeof(line1), "%s %.1f%%", pred, prob);
                    snprintf(line2, sizeof(line2), "VPS OK");
                    lcdDisplay(line1, line2);
                } else {
                    Serial.println("❌ JSON parse error");
                }
            } else {
                Serial.printf("❌ HTTP error: %d\n", httpCode);
                lcdDisplay("VPS Error", String(httpCode).c_str());
            }
        } else {
            Serial.printf("❌ Request failed: %s\n", http.errorToString(httpCode).c_str());
            lcdDisplay("VPS Error", "No connection");
        }
        http.end();
    }

    delay(100);
}