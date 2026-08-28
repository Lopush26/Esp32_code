/**
 * @file oscar_esp32_real_baseline.ino
 * @brief OSCAR ESP32 - Pembacaan Riil dengan Baseline & Delta
 * @version 10.0
 * 
 * Menggunakan pembacaan ADC riil (tanpa simulasi).
 * Nilai mV yang tinggi (1000+) dianggap normal dan tidak diberi peringatan.
 * Konsentrasi dihitung dari delta terhadap baseline yang disimpan.
 * 
 * Perintah:
 *   SET_BASELINE  : Simpan rata-rata 5 pembacaan sebagai baseline
 *   RESET_BASELINE: Hapus baseline
 *   STATUS        : Tampilkan status
 *   HELP          : Bantuan
 */

#include <Wire.h>
#include <stdarg.h>

// ============================
//  KONFIGURASI
// ============================
#define SAMPLING_INTERVAL_MS  100
#define ADC_BIT_RESOLUTION    12
#define ADC_MAX_VALUE         4095
#define VREF_MV               3300.0f
#define ADC_SAMPLES           10
#define STABILIZE_DELAY_MS    15
#define UART_BAUD_RATE        115200

// ============================
//  PARAMETER KALIBRASI (BERDASARKAN DELTA)
// ============================
// Delta diukur dalam mV. Faktor ini harus disesuaikan dengan pengamatan Anda.
// Contoh: jika delta 50 mV menghasilkan konsentrasi ~200 µM, maka SLOPE = 200/50 = 4.0
#define SLOPE_MIRNA     0.05f   // 1 mV delta → 0.05 RQ (misal delta 20 mV → 1.0 RQ)
#define SLOPE_LACTATE   3.0f    // 1 mV delta → 3 µM (misal delta 50 mV → 150 µM)
#define SLOPE_IL8       1.5f    // 1 mV delta → 1.5 pg/mg

// ============================
//  PIN DEFINITIONS
// ============================
constexpr uint8_t EN_LMP1 = 23;
constexpr uint8_t EN_LMP2 = 14;
constexpr uint8_t EN_LMP3 = 25;
constexpr uint8_t ADC_LMP1 = 34;
constexpr uint8_t ADC_LMP2 = 35;
constexpr uint8_t ADC_LMP3 = 32;

// ============================
//  LMP91000 REGISTERS (SAMA SEPERTI SEBELUMNYA)
// ============================
constexpr uint8_t LMP_I2C_ADDR = 0x28;
constexpr uint8_t LMP_REG_TIACN  = 0x10;
constexpr uint8_t LMP_REG_REFCN  = 0x11;
constexpr uint8_t LMP_REG_MODECN = 0x12;
constexpr uint8_t LMP_TIACN_VAL  = 0x01;  // gain 10kΩ
constexpr uint8_t LMP_REFCN_VAL  = 0x10;  // bias 40%
constexpr uint8_t LMP_MODECN_VAL = 0x03;  // continuous

// ============================
//  GLOBAL VARIABLES
// ============================
float baseline_mV[3] = {-1.0, -1.0, -1.0};
bool baselineSet = false;
uint32_t dataCounter = 0;
uint32_t lastSendTime = 0;

// ============================
//  LOGGING
// ============================
void logInfo(const char* msg) { Serial.print("INFO: "); Serial.println(msg); }
void logInfof(const char* fmt, ...) {
    char buffer[128]; va_list args;
    va_start(args, fmt); vsnprintf(buffer, sizeof(buffer), fmt, args); va_end(args);
    Serial.print("INFO: "); Serial.println(buffer);
}

// ============================
//  LMP CONTROL
// ============================
inline void enableLMP(uint8_t pin) { digitalWrite(pin, LOW); }
inline void disableLMP(uint8_t pin) { digitalWrite(pin, HIGH); }
void disableAllLMP() { disableLMP(EN_LMP1); disableLMP(EN_LMP2); disableLMP(EN_LMP3); }

bool configureLMP(uint8_t en_pin, const char* name) {
    enableLMP(en_pin);
    delay(10);
    Wire.beginTransmission(LMP_I2C_ADDR);
    Wire.write(LMP_REG_TIACN); Wire.write(LMP_TIACN_VAL);
    uint8_t e1 = Wire.endTransmission();
    Wire.beginTransmission(LMP_I2C_ADDR);
    Wire.write(LMP_REG_REFCN); Wire.write(LMP_REFCN_VAL);
    uint8_t e2 = Wire.endTransmission();
    Wire.beginTransmission(LMP_I2C_ADDR);
    Wire.write(LMP_REG_MODECN); Wire.write(LMP_MODECN_VAL);
    uint8_t e3 = Wire.endTransmission();
    disableLMP(en_pin);
    if (e1==0 && e2==0 && e3==0) {
        logInfof("LMP %s OK", name);
        return true;
    } else {
        logInfof("LMP %s ERR (e1=%d,e2=%d,e3=%d)", name, e1, e2, e3);
        return false;
    }
}

float readVoltageAverage(uint8_t adc_pin, uint8_t en_pin) {
    enableLMP(en_pin);
    delay(STABILIZE_DELAY_MS);
    long sum = 0;
    for (int i=0; i<ADC_SAMPLES; i++) {
        sum += analogRead(adc_pin);
        delay(2);
    }
    disableLMP(en_pin);
    float avgRaw = sum / (float)ADC_SAMPLES;
    return (avgRaw / ADC_MAX_VALUE) * VREF_MV;
}

// ============================
//  PERINTAH DARI SERIAL
// ============================
void processCommand(const String& cmd) {
    if (cmd == "SET_BASELINE") {
        logInfo("Mengukur baseline...");
        float sum1=0, sum2=0, sum3=0;
        for (int i=0; i<5; i++) {
            sum1 += readVoltageAverage(ADC_LMP1, EN_LMP1);
            sum2 += readVoltageAverage(ADC_LMP2, EN_LMP2);
            sum3 += readVoltageAverage(ADC_LMP3, EN_LMP3);
            delay(200);
        }
        baseline_mV[0] = sum1 / 5.0;
        baseline_mV[1] = sum2 / 5.0;
        baseline_mV[2] = sum3 / 5.0;
        baselineSet = true;
        logInfof("Baseline: %.2f, %.2f, %.2f mV", baseline_mV[0], baseline_mV[1], baseline_mV[2]);
        Serial.println("BASELINE_OK");
    }
    else if (cmd == "RESET_BASELINE") {
        baselineSet = false;
        baseline_mV[0] = -1; baseline_mV[1] = -1; baseline_mV[2] = -1;
        logInfo("Baseline reset");
        Serial.println("BASELINE_RESET_OK");
    }
    else if (cmd == "STATUS") {
        Serial.printf("STATUS: counter=%lu, baseline=%d\n", dataCounter, baselineSet);
    }
    else if (cmd == "HELP") {
        Serial.println("Commands: SET_BASELINE, RESET_BASELINE, STATUS, HELP");
    }
    else {
        Serial.println("UNKNOWN_CMD");
    }
}

void readSerialCommand() {
    if (Serial.available()) {
        String cmd = Serial.readStringUntil('\n');
        cmd.trim();
        if (cmd.length() > 0) processCommand(cmd);
    }
}

// ============================
//  KALIBRASI DARI DELTA
// ============================
void calculateConcentration(float mV_mirna, float mV_lactate, float mV_il8,
                            float &conc_mirna, float &conc_lactate, float &conc_il8) {
    float d_m = baselineSet ? (mV_mirna - baseline_mV[0]) : 0;
    float d_l = baselineSet ? (mV_lactate - baseline_mV[1]) : 0;
    float d_i = baselineSet ? (mV_il8 - baseline_mV[2]) : 0;

    conc_mirna = SLOPE_MIRNA * d_m;
    conc_lactate = SLOPE_LACTATE * d_l;
    conc_il8 = SLOPE_IL8 * d_i;

    if (conc_mirna < 0) conc_mirna = 0;
    if (conc_lactate < 0) conc_lactate = 0;
    if (conc_il8 < 0) conc_il8 = 0;
}

// ============================
//  SETUP
// ============================
void setup() {
    Serial.begin(UART_BAUD_RATE);
    delay(500);
    pinMode(EN_LMP1, OUTPUT); pinMode(EN_LMP2, OUTPUT); pinMode(EN_LMP3, OUTPUT);
    disableAllLMP();
    analogReadResolution(ADC_BIT_RESOLUTION);
    Wire.begin();
    Wire.setClock(100000);
    delay(100);

    logInfo("=== OSCAR v10.0 (Real ADC + Baseline) ===");
    logInfo("Teteskan PBS, tunggu stabil, kirim SET_BASELINE.");
    logInfo("Commands: SET_BASELINE, RESET_BASELINE, STATUS, HELP");

    bool ok1 = configureLMP(EN_LMP1, "miRNA");
    bool ok2 = configureLMP(EN_LMP2, "IL-8");
    bool ok3 = configureLMP(EN_LMP3, "Lactate");
    if (ok1 && ok2 && ok3) logInfo("All LMP ready.");
    else logInfo("Some LMP error.");
    Serial.println("OSCAR_READY");
    lastSendTime = millis();
}

// ============================
//  LOOP
// ============================
void loop() {
    uint32_t now = millis();
    readSerialCommand();

    if ((now - lastSendTime) >= SAMPLING_INTERVAL_MS) {
        // Baca mV riil
        float mV_mirna = readVoltageAverage(ADC_LMP1, EN_LMP1);
        float mV_lactate = readVoltageAverage(ADC_LMP2, EN_LMP2);
        float mV_il8 = readVoltageAverage(ADC_LMP3, EN_LMP3);

        // Hitung konsentrasi dari delta
        float c_m, c_l, c_i;
        calculateConcentration(mV_mirna, mV_lactate, mV_il8, c_m, c_l, c_i);

        // Kirim: mV mentah, delta (opsional), konsentrasi, timestamp
        // Format: mV_mirna,mV_lactate,mV_il8,conc_mirna,conc_lactate,conc_il8,ts
        Serial.printf("%.2f,%.2f,%.2f,%.4f,%.2f,%.2f,%lu\n",
                      mV_mirna, mV_lactate, mV_il8,
                      c_m, c_l, c_i,
                      now);
        dataCounter++;
        lastSendTime = now;
    }
    delay(5);
}