/**
 * @file oscar_esp32_final_deploy.ino
 * @brief OSCAR ESP32 - FINAL DEPLOYMENT CODE (Pure Sensor Reader)
 * @version 13.0
 * 
 * @description
 *   Firmware final untuk purwarupa OSCAR. ESP32 membaca 3 sensor LMP91000
 *   dan mengirimkan data mV mentah ke Raspberry Pi secara terus-menerus.
 *   Semua logika baseline, kalibrasi, dan AI dikelola oleh Raspberry Pi.
 * 
 * Pin Mapping:
 *   - EN LMP1 (miRNA-31)   : GPIO23
 *   - EN LMP2 (IL-8)       : GPIO14
 *   - EN LMP3 (Laktat)     : GPIO25
 *   - ADC LMP1             : GPIO34
 *   - ADC LMP2             : GPIO35
 *   - ADC LMP3             : GPIO32
 *   - I2C SDA              : GPIO21
 *   - I2C SCL              : GPIO22
 * 
 * Output Serial:
 *   "mV_mirna,mV_lactate,mV_il8,timestamp"
 *   Contoh: 920.50,3100.20,25.80,12345678
 */

#include <Wire.h>

// ============================
//  KONFIGURASI SISTEM
// ============================
#define SAMPLING_INTERVAL_MS  500      // 0.5 detik
#define ADC_BIT_RESOLUTION    12
#define ADC_MAX_VALUE         4095
#define VREF_MV               3300.0f
#define ADC_SAMPLES           10       // Averaging
#define STABILIZE_DELAY_MS    15       // Stabilisasi LMP
#define UART_BAUD_RATE        115200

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
//  LMP91000 REGISTERS
// ============================
constexpr uint8_t LMP_I2C_ADDR = 0x28;
constexpr uint8_t LMP_REG_TIACN  = 0x10;
constexpr uint8_t LMP_REG_REFCN  = 0x11;
constexpr uint8_t LMP_REG_MODECN = 0x12;

// Konfigurasi optimal untuk SPCE (Gain 10kΩ, Bias 40% Vref)
constexpr uint8_t LMP_TIACN_VAL  = 0x01;
constexpr uint8_t LMP_REFCN_VAL  = 0x10;
constexpr uint8_t LMP_MODECN_VAL = 0x03;

// ============================
//  FUNGSI LMP91000
// ============================
inline void enableLMP(uint8_t pin) { digitalWrite(pin, LOW); }
inline void disableLMP(uint8_t pin) { digitalWrite(pin, HIGH); }

void disableAllLMP() {
    disableLMP(EN_LMP1);
    disableLMP(EN_LMP2);
    disableLMP(EN_LMP3);
}

bool configureLMP(uint8_t en_pin) {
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
    return (e1 == 0 && e2 == 0 && e3 == 0);
}

float readVoltage(uint8_t adc_pin, uint8_t en_pin) {
    enableLMP(en_pin);
    delay(STABILIZE_DELAY_MS);
    
    long sum = 0;
    for (int i = 0; i < ADC_SAMPLES; i++) {
        sum += analogRead(adc_pin);
        delay(1);
    }
    disableLMP(en_pin);
    
    float avgRaw = sum / (float)ADC_SAMPLES;
    return (avgRaw / ADC_MAX_VALUE) * VREF_MV;
}

// ============================
//  SETUP
// ============================
void setup() {
    Serial.begin(UART_BAUD_RATE);
    delay(500);

    pinMode(EN_LMP1, OUTPUT);
    pinMode(EN_LMP2, OUTPUT);
    pinMode(EN_LMP3, OUTPUT);
    disableAllLMP();

    analogReadResolution(ADC_BIT_RESOLUTION);
    Wire.begin();
    Wire.setClock(100000);
    delay(100);

    // Konfigurasi LMP (abaikan hasil error, tetap jalan)
    configureLMP(EN_LMP1);
    configureLMP(EN_LMP2);
    configureLMP(EN_LMP3);

    // Kirim sinyal "siap" ke Raspberry Pi (hanya sekali di awal)
    Serial.println("OSCAR_READY");
}

// ============================
//  LOOP UTAMA
// ============================
void loop() {
    static uint32_t lastSend = 0;
    uint32_t now = millis();

    if ((now - lastSend) >= SAMPLING_INTERVAL_MS) {
        // Baca tegangan 3 sensor (dalam mV)
        float mV_mirna   = readVoltage(ADC_LMP1, EN_LMP1);
        float mV_lactate = readVoltage(ADC_LMP2, EN_LMP2);
        float mV_il8     = readVoltage(ADC_LMP3, EN_LMP3);

        // Kirim data mentah ke Raspberry Pi
        // Format: mV_mirna,mV_lactate,mV_il8,timestamp
        Serial.printf("%.2f,%.2f,%.2f,%lu\n",
                      mV_mirna, mV_lactate, mV_il8, now);
        lastSend = now;
    }

    delay(1); // Anti watchdog
}