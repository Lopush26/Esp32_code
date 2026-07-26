/**
 * @file oscar_esp32_lcd.ino
 * @brief OSCAR ESP32 Firmware - 3 LMP91000 + LCD I2C + UART Dua Arah ke Laptop
 * @version 4.1
 * 
 * Pin Mapping (ESP32 38-pin):
 *   - Enable LMP1 (miRNA-31)   : GPIO23
 *   - Enable LMP2 (IL-8)       : GPIO14
 *   - Enable LMP3 (Asam Laktat): GPIO25
 *   - ADC VOUT LMP1            : GPIO34
 *   - ADC VOUT LMP2            : GPIO35
 *   - ADC VOUT LMP3            : GPIO32
 *   - I2C SDA (LCD & LMP)      : GPIO21
 *   - I2C SCL (LCD & LMP)      : GPIO22
 *   - UART TX (ke Laptop)      : GPIO1 (Serial)
 *   - UART RX (dari Laptop)    : GPIO3 (Serial)
 * 
 * Komunikasi:
 *   ESP32 → Laptop: CSV data sensor (setiap 100ms)
 *   Laptop → ESP32: RESULT:pred_class,prob (setelah inferensi)
 * 
 * LCD I2C Address: 0x27 (atau 0x3F)
 * LMP91000 I2C Address: 0x28
 */

#include <Wire.h>
#include <LiquidCrystal_I2C.h>
#include <stdarg.h>

// ============================
//  KONFIGURASI SISTEM
// ============================
#define SAMPLING_INTERVAL_MS  100   // 10 Hz
#define ADC_BIT_RESOLUTION    12
#define ADC_MAX_VALUE         4095
#define VREF_MV               3300.0f

// UART ke Laptop (menggunakan Serial/UART0)
#define RPI_BAUD_RATE         115200
#define RPI_SERIAL            Serial

// ============================
//  KONFIGURASI LCD I2C
// ============================
#define LCD_ADDRESS           0x27   // Coba 0x27 atau 0x3F
#define LCD_COLS              16
#define LCD_ROWS              2

// ============================
//  PIN DEFINITIONS
// ============================
// Enable pins (aktif LOW)
constexpr uint8_t EN_LMP1 = 23;
constexpr uint8_t EN_LMP2 = 14;
constexpr uint8_t EN_LMP3 = 25;

// ADC pins untuk VOUT
constexpr uint8_t ADC_LMP1 = 34;
constexpr uint8_t ADC_LMP2 = 35;
constexpr uint8_t ADC_LMP3 = 32;

// ============================
//  LMP91000 REGISTER & ADDRESS
// ============================
constexpr uint8_t LMP_I2C_ADDR = 0x28;
constexpr uint8_t LMP_REG_TIACN  = 0x10;
constexpr uint8_t LMP_REG_REFCN  = 0x11;
constexpr uint8_t LMP_REG_MODECN = 0x12;

constexpr uint8_t LMP_TIACN_VAL  = 0x00;
constexpr uint8_t LMP_REFCN_VAL  = 0x00;
constexpr uint8_t LMP_MODECN_VAL = 0x03;

// ============================
//  OBJEK GLOBAL
// ============================
LiquidCrystal_I2C lcd(LCD_ADDRESS, LCD_COLS, LCD_ROWS);
uint32_t dataCounter = 0;
uint32_t lastStatusTime = 0;
bool resultReceived = false;
String lastResult = "";

// ============================
//  FUNGSI DEBUG
// ============================
void debugPrint(const char* msg) {
    RPI_SERIAL.print("DBG: ");
    RPI_SERIAL.println(msg);
}

void debugPrintf(const char* fmt, ...) {
    char buffer[128];
    va_list args;
    va_start(args, fmt);
    vsnprintf(buffer, sizeof(buffer), fmt, args);
    va_end(args);
    RPI_SERIAL.print("DBG: ");
    RPI_SERIAL.println(buffer);
}

// ============================
//  FUNGSI LCD
// ============================
void lcdDisplay(const char* line1, const char* line2) {
    lcd.clear();
    lcd.setCursor(0, 0);
    lcd.print(line1);
    lcd.setCursor(0, 1);
    lcd.print(line2);
}

void lcdDisplayVoltage(float v1, float v2, float v3) {
    char line1[17], line2[17];
    snprintf(line1, sizeof(line1), "m:%.0f  IL:%.0f", v1, v2);
    snprintf(line2, sizeof(line2), "L:%.0f mV", v3);
    lcdDisplay(line1, line2);
}

void lcdDisplayResult(const char* pred, float prob) {
    char line1[17], line2[17];
    snprintf(line1, sizeof(line1), "%s %.1f%%", pred, prob);
    snprintf(line2, sizeof(line2), "Web Dashboard OK");
    lcdDisplay(line1, line2);
    resultReceived = true;
}

// ============================
//  FUNGSI LMP91000
// ============================
inline void enableLMP(uint8_t en_pin) {
    digitalWrite(en_pin, LOW);
}

inline void disableLMP(uint8_t en_pin) {
    digitalWrite(en_pin, HIGH);
}

void disableAllLMP() {
    disableLMP(EN_LMP1);
    disableLMP(EN_LMP2);
    disableLMP(EN_LMP3);
}

bool configureLMP(uint8_t en_pin, const char* name) {
    enableLMP(en_pin);
    delay(10);
    
    Wire.beginTransmission(LMP_I2C_ADDR);
    Wire.write(LMP_REG_TIACN);
    Wire.write(LMP_TIACN_VAL);
    uint8_t err1 = Wire.endTransmission();
    
    Wire.beginTransmission(LMP_I2C_ADDR);
    Wire.write(LMP_REG_REFCN);
    Wire.write(LMP_REFCN_VAL);
    uint8_t err2 = Wire.endTransmission();
    
    Wire.beginTransmission(LMP_I2C_ADDR);
    Wire.write(LMP_REG_MODECN);
    Wire.write(LMP_MODECN_VAL);
    uint8_t err3 = Wire.endTransmission();
    
    disableLMP(en_pin);
    
    if (err1 == 0 && err2 == 0 && err3 == 0) {
        debugPrintf("LMP %s configured OK", name);
        return true;
    } else {
        debugPrintf("LMP %s config ERR (err1=%d err2=%d err3=%d)", name, err1, err2, err3);
        return false;
    }
}

float readVoltage(uint8_t adc_pin, uint8_t en_pin, const char* name) {
    enableLMP(en_pin);
    delay(5);
    int raw = analogRead(adc_pin);
    disableLMP(en_pin);
    float volt = (raw / (float)ADC_MAX_VALUE) * VREF_MV;
    
    if (volt < 0 || volt > 3300) {
        debugPrintf("WARNING: %s ADC raw=%d volt=%.2f mV", name, raw, volt);
    }
    return volt;
}

// ============================
//  BACA DATA DARI LAPTOP
// ============================
void readFromLaptop() {
    if (RPI_SERIAL.available()) {
        String line = RPI_SERIAL.readStringUntil('\n');
        line.trim();
        
        if (line.length() == 0) return;
        
        debugPrintf("📩 From Laptop: %s", line.c_str());
        
        // Format: "RESULT:OSCC,87.5"
        if (line.startsWith("RESULT:")) {
            int comma = line.indexOf(',');
            if (comma > 0) {
                String pred = line.substring(7, comma);  // "OSCC" atau "Normal"
                float prob = line.substring(comma + 1).toFloat();
                
                // Tampilkan di LCD
                lcdDisplayResult(pred.c_str(), prob);
                debugPrintf("✅ LCD Updated: %s %.1f%%", pred.c_str(), prob);
                
                // Kirim konfirmasi ke laptop
                RPI_SERIAL.println("LCD_OK");
                debugPrint("✅ Sent confirmation to laptop");
            } else {
                debugPrint("❌ Invalid RESULT format");
            }
        }
        // Format: "RESET" (untuk reset LCD ke tampilan sensor)
        else if (line.equals("RESET")) {
            resultReceived = false;
            lcdDisplay("Reading", "Sensors...");
            debugPrint("🔄 LCD reset to sensor mode");
        }
    }
}

// ============================
//  SETUP
// ============================
void setup() {
    // Inisialisasi Serial ke Laptop
    RPI_SERIAL.begin(RPI_BAUD_RATE);
    delay(500);
    
    // Inisialisasi LCD
    lcd.init();
    lcd.backlight();
    lcdDisplay("OSCAR v4.1", "Booting...");
    
    // Inisialisasi pin LMP
    pinMode(EN_LMP1, OUTPUT);
    pinMode(EN_LMP2, OUTPUT);
    pinMode(EN_LMP3, OUTPUT);
    disableAllLMP();
    
    analogReadResolution(ADC_BIT_RESOLUTION);
    Wire.begin();
    Wire.setClock(100000);
    
    delay(100);
    
    debugPrint("=== OSCAR ESP32 v4.1 (LCD + 2-way UART) Starting ===");
    debugPrintf("Sampling interval: %d ms", SAMPLING_INTERVAL_MS);
    debugPrintf("VREF: %.2f mV", VREF_MV);
    
    lcdDisplay("Configuring", "LMP91000...");
    
    // Konfigurasi LMP
    bool ok1 = configureLMP(EN_LMP1, "miRNA-31");
    bool ok2 = configureLMP(EN_LMP2, "IL-8");
    bool ok3 = configureLMP(EN_LMP3, "Lactate");
    
    if (ok1 && ok2 && ok3) {
        debugPrint("All LMP configured successfully.");
        lcdDisplay("LMP OK", "Ready");
        RPI_SERIAL.println("OSCAR_READY");
    } else {
        debugPrint("ERROR: Some LMP failed to configure.");
        lcdDisplay("LMP ERROR", "Check wiring");
        if (!ok1) debugPrint("-> LMP1 (miRNA-31) FAILED");
        if (!ok2) debugPrint("-> LMP2 (IL-8) FAILED");
        if (!ok3) debugPrint("-> LMP3 (Lactate) FAILED");
        RPI_SERIAL.println("OSCAR_READY");
    }
    
    delay(1000);
    lcdDisplay("Reading", "Sensors...");
    lastStatusTime = millis();
}

// ============================
//  LOOP UTAMA
// ============================
void loop() {
    static uint32_t lastSend = 0;
    static uint32_t lastLCDUpdate = 0;
    uint32_t now = millis();
    
    // ============================================
    // 1. BACA DATA DARI LAPTOP (HASIL AI)
    // ============================================
    readFromLaptop();
    
    // ============================================
    // 2. KIRIM DATA KE LAPTOP (SENSOR)
    // ============================================
    if ((now - lastSend) >= SAMPLING_INTERVAL_MS) {
        float v_mirna   = readVoltage(ADC_LMP1, EN_LMP1, "miRNA-31");
        float v_il8     = readVoltage(ADC_LMP2, EN_LMP2, "IL-8");
        float v_lactate = readVoltage(ADC_LMP3, EN_LMP3, "Lactate");
        
        // Kirim data CSV ke Laptop
        RPI_SERIAL.printf("%.2f,%.2f,%.2f,%lu\n", 
                          v_mirna, v_il8, v_lactate, now);
        dataCounter++;
        
        // Update LCD setiap 200ms (tampilkan nilai sensor)
        if ((now - lastLCDUpdate) >= 200) {
            lastLCDUpdate = now;
            // Jika belum ada hasil dari laptop, tampilkan nilai sensor
            if (!resultReceived) {
                lcdDisplayVoltage(v_mirna, v_il8, v_lactate);
            }
        }
        
        lastSend = now;
    }
    
    // ============================================
    // 3. STATUS PERIODIK
    // ============================================
    if ((now - lastStatusTime) >= 5000) {
        lastStatusTime = now;
        debugPrintf("Status: counter=%lu, resultReceived=%d", dataCounter, resultReceived);
    }
}