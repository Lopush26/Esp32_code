/**
 * @file oscar_auto_10_readings.ino
 * @brief OSCAR - Auto 10 readings after baseline (tekan B sekali)
 * @version 3.0
 * 
 * Pin: LMP3 (EN=GPIO25, ADC=GPIO32)
 * Perintah:
 *   B : Baseline + 10 auto sample readings (jeda 10 detik)
 *   S : Sample manual (1x)
 *   R : Reset baseline
 *   L : Auto-logging loop (tak terbatas)
 *   ? : Help
 */

#include <Wire.h>

// ============================
//  KONFIGURASI
// ============================
#define ADC_BIT_RESOLUTION    12
#define ADC_MAX_VALUE         4095
#define VREF_MV               3300.0f
#define SAMPLES_PER_READ      50
#define BASELINE_READINGS     5
#define BAUD_RATE             115200
#define AUTO_INTERVAL_MS      10000   // jeda antar sample (10 detik)
#define AUTO_READINGS         10      // jumlah pengukuran otomatis

// ============================
//  PIN (LMP3)
// ============================
constexpr uint8_t EN_LMP3 = 25;
constexpr uint8_t ADC_LMP3 = 32;

// ============================
//  LMP91000 REGISTER
// ============================
constexpr uint8_t LMP_I2C_ADDR = 0x28;
constexpr uint8_t LMP_REG_TIACN  = 0x10;
constexpr uint8_t LMP_REG_REFCN  = 0x11;
constexpr uint8_t LMP_REG_MODECN = 0x12;
constexpr uint8_t LMP_TIACN_VAL  = 0x00;
constexpr uint8_t LMP_REFCN_VAL  = 0x00;
constexpr uint8_t LMP_MODECN_VAL = 0x03;

// ============================
//  VARIABEL
// ============================
float baselineVoltage = -1.0;
uint32_t measurementNumber = 0;
bool autoRunning = false;   // untuk mencegah tumpang tindih

// ============================
//  FUNGSI LMP
// ============================
inline void enableLMP() { digitalWrite(EN_LMP3, LOW); }
inline void disableLMP() { digitalWrite(EN_LMP3, HIGH); }

bool configureLMP() {
    enableLMP(); delay(10);
    Wire.beginTransmission(LMP_I2C_ADDR);
    Wire.write(LMP_REG_TIACN); Wire.write(LMP_TIACN_VAL);
    uint8_t e1 = Wire.endTransmission();
    Wire.beginTransmission(LMP_I2C_ADDR);
    Wire.write(LMP_REG_REFCN); Wire.write(LMP_REFCN_VAL);
    uint8_t e2 = Wire.endTransmission();
    Wire.beginTransmission(LMP_I2C_ADDR);
    Wire.write(LMP_REG_MODECN); Wire.write(LMP_MODECN_VAL);
    uint8_t e3 = Wire.endTransmission();
    disableLMP();
    if (e1==0 && e2==0 && e3==0) {
        Serial.println("[INFO] LMP3 OK.");
        return true;
    } else {
        Serial.printf("[ERROR] LMP3 config fail (%d,%d,%d)\n", e1,e2,e3);
        return false;
    }
}

float readVoltageAverage() {
    enableLMP(); delay(5);
    long sum = 0;
    for (int i=0; i<SAMPLES_PER_READ; i++) {
        sum += analogRead(ADC_LMP3);
        delay(1);
    }
    disableLMP();
    return (sum / (float)SAMPLES_PER_READ) / ADC_MAX_VALUE * VREF_MV;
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
void printHeader() {
    Serial.println("No,Timestamp(s),Type,Value(mV),Baseline(mV),Clean(mV)");
}

void printLine(uint32_t num, uint32_t ts, const char* type, float val, float base, float clean) {
    Serial.printf("%lu,%lu,%s,%.3f,%.3f,%.3f\n", num, ts, type, val, base, clean);
}

uint32_t getSec() { return millis()/1000; }

// ============================
//  AUTO 10 READINGS
// ============================
void doAutoReadings() {
    if (baselineVoltage < 0) {
        Serial.println("[ERROR] Baseline not set! Press B first.");
        return;
    }
    if (autoRunning) {
        Serial.println("[WARN] Auto already running.");
        return;
    }
    autoRunning = true;
    Serial.println("\n=== AUTO 10 READINGS START ===");
    for (int i = 1; i <= AUTO_READINGS; i++) {
        float sample = readVoltageAverage();
        float clean = sample - baselineVoltage;
        measurementNumber++;
        uint32_t ts = getSec();
        printLine(measurementNumber, ts, "AUTO", sample, baselineVoltage, clean);
        Serial.printf("[%d/%d] Clean = %.3f mV\n", i, AUTO_READINGS, clean);
        if (i < AUTO_READINGS) {
            Serial.printf("  Waiting %d seconds...\n", AUTO_INTERVAL_MS/1000);
            delay(AUTO_INTERVAL_MS);
        }
    }
    Serial.println("=== AUTO 10 READINGS FINISHED ===");
    Serial.println("You can press S for extra manual reading, or R to reset.\n");
    autoRunning = false;
}

// ============================
//  PROSES PERINTAH
// ============================
void processCommand(char cmd) {
    switch (cmd) {
        case 'B':
        case 'b': {
            Serial.println("\n--- MEASURE BASELINE & AUTO 10 READINGS ---");
            float base = measureBaseline();
            baselineVoltage = base;
            measurementNumber++;
            uint32_t ts = getSec();
            printLine(measurementNumber, ts, "BASELINE", base, 0.0, 0.0);
            Serial.printf("[RESULT] Baseline = %.3f mV (stored)\n", base);
            // langsung jalankan auto 10 readings
            doAutoReadings();
            break;
        }
        case 'S':
        case 's': {
            if (baselineVoltage < 0) {
                Serial.println("[ERROR] Baseline not set! Press B first.");
                break;
            }
            if (autoRunning) { Serial.println("[WARN] Auto running, please wait."); break; }
            Serial.println("\n--- MANUAL SAMPLE ---");
            float sample = readVoltageAverage();
            float clean = sample - baselineVoltage;
            measurementNumber++;
            uint32_t ts = getSec();
            printLine(measurementNumber, ts, "SAMPLE", sample, baselineVoltage, clean);
            Serial.printf("[RESULT] Sample=%.3f mV | Clean=%.3f mV\n", sample, clean);
            break;
        }
        case 'R':
        case 'r': {
            if (autoRunning) { Serial.println("[WARN] Auto running, cannot reset now."); break; }
            baselineVoltage = -1.0;
            Serial.println("[ACTION] Baseline reset.");
            break;
        }
        case 'L':
        case 'l': {
            // loop tak terbatas (seperti sebelumnya)
            Serial.println("\n=== START UNLIMITED LOGGING (press reset to stop) ===");
            while (true) {
                if (baselineVoltage < 0) {
                    Serial.println("[LOG] No baseline, measuring new one...");
                    float base = measureBaseline();
                    baselineVoltage = base;
                    measurementNumber++;
                    uint32_t ts = getSec();
                    printLine(measurementNumber, ts, "BASELINE", base, 0.0, 0.0);
                    Serial.printf("[LOG] Baseline = %.3f mV\n", base);
                }
                Serial.printf("[LOG] Waiting %d sec...\n", AUTO_INTERVAL_MS/1000);
                delay(AUTO_INTERVAL_MS);
                Serial.println("[LOG] Measuring sample...");
                float sample = readVoltageAverage();
                float clean = sample - baselineVoltage;
                measurementNumber++;
                uint32_t ts = getSec();
                printLine(measurementNumber, ts, "LOOP", sample, baselineVoltage, clean);
                Serial.printf("[LOG] Sample=%.3f | Clean=%.3f\n", sample, clean);
                delay(3000);
            }
            break;
        }
        case '?':
        case 'h': {
            Serial.println("\n=== OSCAR AUTO 10 READINGS ===");
            Serial.println(" B : Baseline + 10 auto readings (10s interval)");
            Serial.println(" S : Manual sample (single)");
            Serial.println(" R : Reset baseline");
            Serial.println(" L : Unlimited logging loop");
            Serial.println(" ? : Help");
            break;
        }
        default:
            Serial.printf("Unknown '%c'. Send ?\n", cmd);
            break;
    }
}

// ============================
//  SETUP & LOOP
// ============================
void setup() {
    Serial.begin(BAUD_RATE);
    delay(1000);
    Serial.println("\n=================================================");
    Serial.println("   OSCAR AUTO 10 READINGS (LMP3)");
    Serial.println("   Press B to start baseline + 10 samples");
    Serial.println("=================================================");
    pinMode(EN_LMP3, OUTPUT); disableLMP();
    analogReadResolution(ADC_BIT_RESOLUTION);
    Wire.begin(); Wire.setClock(100000);
    if (configureLMP()) Serial.println("[INFO] Ready.");
    else Serial.println("[ERROR] Check wiring.");
    printHeader();
    Serial.println("\nCommands: B=Auto10  S=Manual  R=Reset  L=Loop  ?=Help");
    Serial.println("=================================================\n");
}

void loop() {
    if (Serial.available()) {
        char c = Serial.read();
        if (c != '\n' && c != '\r') processCommand(c);
    }
    // status periodik (hanya jika tidak auto running)
    static uint32_t lastStatus = 0;
    if (!autoRunning && (millis() - lastStatus > 10000)) {
        lastStatus = millis();
        if (baselineVoltage >= 0) {
            Serial.printf("[STATUS] Baseline = %.3f mV | Press S for manual, or B for new auto\n", baselineVoltage);
        } else {
            Serial.println("[STATUS] No baseline. Press B to start.");
        }
    }
}