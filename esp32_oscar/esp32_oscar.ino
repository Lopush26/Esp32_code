/**
 * @file oscar_esp32.ino
 * @brief OSCAR Prototype - ESP32 Firmware for 3 LMP91000 Biosensors
 * @author OSCAR Team
 * @version 3.0
 * 
 * @details Membaca 3 biomarker (miRNA-31, IL-8, Asam Laktat) dari 3 SPCE
 *          yang masing-masing terhubung ke LMP91000. Setiap LMP memiliki
 *          pin enable terpisah (aktif LOW) karena alamat I2C sama (0x28).
 *          Data dikirim via UART ke Raspberry Pi dalam format CSV.
 * 
 * Pin Mapping:
 *   - Enable LMP1 (miRNA-31)   : GPIO23
 *   - Enable LMP2 (IL-8)       : GPIO14
 *   - Enable LMP3 (Asam Laktat): GPIO25
 *   - ADC VOUT LMP1            : GPIO34
 *   - ADC VOUT LMP2            : GPIO35
 *   - ADC VOUT LMP3            : GPIO32
 *   - I2C SDA                  : GPIO21 (Wire)
 *   - I2C SCL                  : GPIO22 (Wire)
 *   - UART TX (ke RPi)         : GPIO17 (Serial2)
 *   - UART RX (dari RPi)       : GPIO16 (Serial2)
 */

#include <Wire.h>

// ============================
//  KONFIGURASI SISTEM
// ============================
// Sampling interval (ms) -> 10 Hz
#define SAMPLING_INTERVAL_MS  100

// Konfigurasi ADC
#define ADC_BIT_RESOLUTION    12
#define ADC_MAX_VALUE         4095
#define VREF_MV               3300.0f

// UART ke Raspberry Pi
#define RPI_BAUD_RATE         115200
#define RPI_SERIAL            Serial2   // menggunakan UART2 (GPIO16=RX, GPIO17=TX)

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

// Konfigurasi register (sesuaikan dengan kebutuhan)
constexpr uint8_t LMP_TIACN_VAL  = 0x00;  // Gain=2x, Rload=100Ω
constexpr uint8_t LMP_REFCN_VAL  = 0x00;  // Bias=20% Vref
constexpr uint8_t LMP_MODECN_VAL = 0x03;  // Continuous measurement

// ============================
//  FUNGSI UTILITY
// ============================
/**
 * @brief Mengaktifkan LMP tertentu (set pin enable LOW)
 * @param en_pin Pin enable yang akan diaktifkan
 */
inline void enableLMP(uint8_t en_pin) {
    digitalWrite(en_pin, LOW);
}

/**
 * @brief Menonaktifkan LMP (set pin enable HIGH)
 * @param en_pin Pin enable yang akan dinonaktifkan
 */
inline void disableLMP(uint8_t en_pin) {
    digitalWrite(en_pin, HIGH);
}

/**
 * @brief Menonaktifkan semua LMP (semua pin enable HIGH)
 */
void disableAllLMP() {
    disableLMP(EN_LMP1);
    disableLMP(EN_LMP2);
    disableLMP(EN_LMP3);
}

/**
 * @brief Konfigurasi register LMP91000 melalui I2C.
 * @param en_pin Pin enable LMP yang akan dikonfigurasi (akan diaktifkan sementara)
 * @return true jika sukses, false jika gagal
 */
bool configureLMP(uint8_t en_pin) {
    enableLMP(en_pin);
    delay(10);  // stabilisasi
    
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
    
    return (err1 == 0 && err2 == 0 && err3 == 0);
}

/**
 * @brief Membaca tegangan dari satu LMP (dalam mV)
 * @param adc_pin Pin ADC untuk membaca VOUT
 * @param en_pin Pin enable LMP yang akan diaktifkan
 * @return Tegangan dalam mV, atau -1 jika error
 */
float readVoltage(uint8_t adc_pin, uint8_t en_pin) {
    // Aktifkan LMP
    enableLMP(en_pin);
    delay(5);  // waktu stabilisasi sinyal
    
    // Baca ADC
    int raw = analogRead(adc_pin);
    
    // Nonaktifkan LMP
    disableLMP(en_pin);
    
    // Konversi ke mV
    return (raw / (float)ADC_MAX_VALUE) * VREF_MV;
}

// ============================
//  SETUP
// ============================
void setup() {
    // Inisialisasi Serial Monitor (debugging)
    Serial.begin(115200);
    Serial.println(F("OSCAR ESP32 Firmware v3.0 Starting..."));
    
    // Inisialisasi UART ke Raspberry Pi
    RPI_SERIAL.begin(RPI_BAUD_RATE);
    
    // Konfigurasi pin enable sebagai OUTPUT
    pinMode(EN_LMP1, OUTPUT);
    pinMode(EN_LMP2, OUTPUT);
    pinMode(EN_LMP3, OUTPUT);
    disableAllLMP();  // pastikan semua mati
    
    // Inisialisasi ADC
    analogReadResolution(ADC_BIT_RESOLUTION);
    
    // Inisialisasi I2C
    Wire.begin();
    Wire.setClock(100000);  // 100 kHz, cukup untuk LMP
    
    delay(100);
    
    // Konfigurasi setiap LMP
    bool ok1 = configureLMP(EN_LMP1);
    bool ok2 = configureLMP(EN_LMP2);
    bool ok3 = configureLMP(EN_LMP3);
    
    if (ok1 && ok2 && ok3) {
        Serial.println(F("All LMP91000 configured successfully."));
        RPI_SERIAL.println(F("OSCAR_READY"));  // sinyal ke RPi bahwa ESP32 siap
    } else {
        Serial.println(F("ERROR: LMP configuration failed. Check wiring."));
        
        // --- MODIFIKASI: Deteksi detail error per modul ---
        if (!ok1) Serial.println(F("-> Modul LMP1 (miRNA-31) Error"));
        if (!ok2) Serial.println(F("-> Modul LMP2 (IL-8) Error"));
        if (!ok3) Serial.println(F("-> Modul LMP3 (Asam Laktat) Error"));
        // --------------------------------------------------
        
        // bisa tambahkan LED indikator error
    }
}

// ============================
//  LOOP UTAMA
// ============================
void loop() {
    static uint32_t lastSend = 0;
    uint32_t now = millis();
    
    if ((now - lastSend) >= SAMPLING_INTERVAL_MS) {
        // Baca ketiga biomarker secara berurutan
        float v_mirna = readVoltage(ADC_LMP1, EN_LMP1);
        float v_il8   = readVoltage(ADC_LMP2, EN_LMP2);
        float v_lactate = readVoltage(ADC_LMP3, EN_LMP3);
        
        // Kirim ke Raspberry Pi via UART (format CSV)
        // Format: <mV_miRNA>,<mV_IL8>,<mV_laktat>,<timestamp_ms>
        RPI_SERIAL.printf("%.2f,%.2f,%.2f,%lu\n", 
                          v_mirna, v_il8, v_lactate, now);
        
        // Opsional: echo ke Serial Monitor untuk debug
        // Serial.printf("%.2f,%.2f,%.2f,%lu\n", v_mirna, v_il8, v_lactate, now);
        
        lastSend = now;
    }
}