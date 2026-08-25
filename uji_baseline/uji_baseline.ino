/**
 * @file oscar_baseline_professional_LMP3.ino
 * @brief OSCAR - Uji Baseline 1 SPCE (LMP91000) - VERSI LMP3 (GPIO25 & GPIO32)
 * @version 2.1
 * 
 * Pin Mapping (ESP32):
 *   - Enable LMP3 (Lactate)   : GPIO25
 *   - ADC VOUT LMP3           : GPIO32
 *   - I2C SDA (LMP)           : GPIO21
 *   - I2C SCL (LMP)           : GPIO22
 * 
 * Perintah Serial (kirim 1 huruf + Enter):
 *   B : Ukur Baseline (teteskan buffer kosong dulu)
 *   S : Ukur Sampel (setelah baseline)
 *   R : Reset baseline
 *   L : Logging otomatis (baseline -> 10s -> sample -> ulang)
 *   ? : Bantuan
 */

#include <Wire.h>

// ============================
//  KONFIGURASI SISTEM
// ============================
#define ADC_BIT_RESOLUTION    12
#define ADC_MAX_VALUE         4095
#define VREF_MV               3300.0f
#define SAMPLES_PER_READ      50
#define BASELINE_READINGS     5
#define BAUD_RATE             115200
#define LOG_INTERVAL_MS       10000

// ============================
//  PIN DEFINITIONS (LMP3)
// ============================
constexpr uint8_t EN_LMP3 = 25;      // Enable (aktif LOW)
constexpr uint8_t ADC_LMP3 = 32;     // VOUT

// ============================
//  LMP91000 REGISTER & ADDRESS
// ============================
constexpr uint8_t LMP_I2C_ADDR = 0x28;
constexpr uint8_t LMP_REG_TIACN  = 0x10;
constexpr uint8_t LMP_REG_REFCN  = 0x11;
constexpr uint8_t LMP_REG_MODECN = 0x12;

// --- SESUAIKAN DENGAN KEBUTUHAN BIOMARKER ---
constexpr uint8_t LMP_TIACN_VAL  = 0x00;
constexpr uint8_t LMP_REFCN_VAL  = 0x00;
constexpr uint8_t LMP_MODECN_VAL = 0x03;

// ============================
//  VARIABEL GLOBAL
// ============================
float baselineVoltage = -1.0;
uint32_t measurementNumber = 0;

// ============================
//  FUNGSI LMP
// ============================
inline void enableLMP() { digitalWrite(EN_LMP3, LOW); }
inline void disableLMP() { digitalWrite(EN_LMP3, HIGH); }

bool configureLMP() {
    enableLMP();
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
    disableLMP();
    if (err1==0 && err2==0 && err3==0) {
        Serial.println("[INFO] LMP3 configured successfully.");
        return true;
    } else {
        Serial.printf("[ERROR] LMP3 config failed (err1=%d, err2=%d, err3=%d)\n", err1, err2, err3);
        return false;
    }
}

float readVoltageAverage() {
    enableLMP();
    delay(5);
    long sum = 0;
    for (int i=0; i<SAMPLES_PER_READ; i++) {
        sum += analogRead(ADC_LMP3);
        delay(1);
    }
    disableLMP();
    float avgRaw = sum / (float)SAMPLES_PER_READ;
    return (avgRaw / ADC_MAX_VALUE) * VREF_MV;
}

float measureBaseline() {
    float sum = 0;
    for (int i=0; i<BASELINE_READINGS; i++) {
        sum += readVoltageAverage();
        delay(50);
    }
    return sum / BASELINE_READINGS;
}

// ============================
//  OUTPUT CSV
// ============================
void printCSVHeader() {
    Serial.println("No,Timestamp(s),Type,Value(mV),Baseline(mV),CleanSignal(mV)");
}
void printCSVLine(uint32_t num, uint32_t timeSec, const char* type, float value, float baseline, float clean) {
    Serial.printf("%lu,%lu,%s,%.3f,%.3f,%.3f\n", num, timeSec, type, value, baseline, clean);
}
uint32_t getTimeSeconds() { return millis() / 1000; }

// ============================
//  PROSES PERINTAH
// ============================
void processCommand(char cmd) {
    switch (cmd) {
        case 'B':
        case 'b': {
            Serial.println("\n--- MEASURE BASELINE (BUFFER) ---");
            float v = measureBaseline();
            baselineVoltage = v;
            measurementNumber++;
            uint32_t t = getTimeSeconds();
            printCSVLine(measurementNumber, t, "BASELINE", v, 0.0, 0.0);
            Serial.printf("[RESULT] Baseline = %.3f mV (stored)\n", v);
            Serial.println("----------------------------------------\n");
            break;
        }
        case 'S':
        case 's': {
            if (baselineVoltage < 0) {
                Serial.println("[ERROR] Baseline not set! Send 'B' first.");
                break;
            }
            Serial.println("\n--- MEASURE SAMPLE ---");
            float sample = readVoltageAverage();
            float clean = sample - baselineVoltage;
            measurementNumber++;
            uint32_t t = getTimeSeconds();
            printCSVLine(measurementNumber, t, "SAMPLE", sample, baselineVoltage, clean);
            Serial.printf("[RESULT] Sample = %.3f mV | Clean = %.3f mV\n", sample, clean);
            Serial.println("----------------------------------------\n");
            break;
        }
        case 'R':
        case 'r': {
            baselineVoltage = -1.0;
            Serial.println("[ACTION] Baseline has been reset.");
            Serial.println("[STATUS] Send 'B' to set new baseline.\n");
            break;
        }
        case 'L':
        case 'l': {
            Serial.println("\n=== START AUTOMATIC LOGGING (Ctrl+C to stop) ===");
            while (true) {
                Serial.println("[LOG] Measuring baseline...");
                float base = measureBaseline();
                baselineVoltage = base;
                measurementNumber++;
                uint32_t t = getTimeSeconds();
                printCSVLine(measurementNumber, t, "BASELINE", base, 0.0, 0.0);
                Serial.printf("[LOG] Baseline = %.3f mV\n", base);
                Serial.printf("[LOG] Waiting %d seconds...\n", LOG_INTERVAL_MS/1000);
                delay(LOG_INTERVAL_MS);
                Serial.println("[LOG] Measuring sample...");
                float sample = readVoltageAverage();
                float clean = sample - baselineVoltage;
                measurementNumber++;
                t = getTimeSeconds();
                printCSVLine(measurementNumber, t, "SAMPLE", sample, baselineVoltage, clean);
                Serial.printf("[LOG] Sample = %.3f mV | Clean = %.3f mV\n", sample, clean);
                delay(3000);
            }
            break;
        }
        case '?':
        case 'h':
        case 'H': {
            Serial.println("\n=== OSCAR BASELINE TEST (LMP3) - PROFESSIONAL MODE ===");
            Serial.println(" B  : Measure BASELINE (buffer solution)");
            Serial.println(" S  : Measure SAMPLE (subtract baseline)");
            Serial.println(" R  : Reset baseline");
            Serial.println(" L  : Auto-logging (baseline -> sample loop)");
            Serial.println(" ?  : Show this help");
            Serial.println("==========================================================\n");
            break;
        }
        default:
            Serial.printf("[WARNING] Unknown command '%c'. Send '?' for help.\n", cmd);
            break;
    }
}

// ============================
//  SETUP
// ============================
void setup() {
    Serial.begin(BAUD_RATE);
    delay(1000);
    
    Serial.println("\n=================================================");
    Serial.println("   OSCAR Baseline Test - LMP3 (Lactate)");
    Serial.println("   Data output in CSV format (copy to Excel)");
    Serial.println("=================================================");
    
    pinMode(EN_LMP3, OUTPUT);
    disableLMP();
    analogReadResolution(ADC_BIT_RESOLUTION);
    Wire.begin();
    Wire.setClock(100000);
    
    Serial.printf("[INFO] VREF = %.2f mV\n", VREF_MV);
    Serial.printf("[INFO] ADC samples/read = %d, baseline readings = %d\n", SAMPLES_PER_READ, BASELINE_READINGS);
    Serial.printf("[INFO] Using GPIO25 (EN) and GPIO32 (ADC)\n");
    
    if (configureLMP()) {
        Serial.println("[INFO] LMP3 ready.");
    } else {
        Serial.println("[ERROR] LMP3 configuration failed. Check wiring.");
    }
    
    printCSVHeader();
    Serial.println("\nCommands: B=Baseline  S=Sample  R=Reset  L=AutoLog  ?=Help");
    Serial.println("=================================================\n");
}

void loop() {
    if (Serial.available()) {
        char cmd = Serial.read();
        if (cmd != '\n' && cmd != '\r') {
            processCommand(cmd);
        }
    }
    static uint32_t lastStatus = 0;
    if (millis() - lastStatus > 10000) {
        lastStatus = millis();
        if (baselineVoltage >= 0) {
            Serial.printf("[STATUS] Baseline = %.3f mV | Send 'S' for sample\n", baselineVoltage);
        } else {
            Serial.println("[STATUS] No baseline set. Send 'B'.");
        }
    }
}