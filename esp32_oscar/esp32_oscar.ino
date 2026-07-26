/**
 * @file oscar_esp32.ino
 * @brief OSCAR ESP32 Firmware - 3 LMP91000, UART ke RPi, Debugging
 * @version 3.3
 * 
 * Pin Mapping (ESP32 38-pin):
 *   - Enable LMP1 (miRNA-31)   : GPIO23
 *   - Enable LMP2 (IL-8)       : GPIO14
 *   - Enable LMP3 (Asam Laktat): GPIO25
 *   - ADC VOUT LMP1            : GPIO34
 *   - ADC VOUT LMP2            : GPIO35
 *   - ADC VOUT LMP3            : GPIO32
 *   - I2C SDA                  : GPIO21
 *   - I2C SCL                  : GPIO22
 *   - UART TX (ke RPi)         : GPIO1 (Serial)
 *   - UART RX (dari RPi)       : GPIO3 (Serial)
 *   - Step-up converter        : (tidak dikendalikan oleh kode)
 * 
 * ⚠️ PERINGATAN: Menggunakan Serial (UART0) berarti Serial Monitor USB
 *    tidak bisa digunakan untuk debugging. Semua debug dikirim ke RPi.
 */

#include <Wire.h>
#include <stdarg.h>

// ============================
//  KONFIGURASI SISTEM
// ============================
#define SAMPLING_INTERVAL_MS  100   // 10 Hz
#define ADC_BIT_RESOLUTION    12
#define ADC_MAX_VALUE         4095
#define VREF_MV               3300.0f

// UART ke Raspberry Pi (menggunakan Serial/UART0)
#define RPI_BAUD_RATE         115200
#define RPI_SERIAL            Serial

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

constexpr uint8_t LMP_TIACN_VAL  = 0x00;  // Gain=2x, Rload=100Ω
constexpr uint8_t LMP_REFCN_VAL  = 0x00;  // Bias=20% Vref
constexpr uint8_t LMP_MODECN_VAL = 0x03;  // Continuous measurement

// ============================
//  VARIABEL GLOBAL
// ============================
uint32_t dataCounter = 0;
uint32_t lastStatusTime = 0;

// ============================
//  FUNGSI DEBUG (via UART ke RPi)
// ============================
/**
 * @brief Kirim pesan debug ke RPi dengan prefix "DBG: "
 */
void debugPrint(const char* msg) {
    RPI_SERIAL.print("DBG: ");
    RPI_SERIAL.println(msg);
}

/**
 * @brief Kirim pesan debug dengan format printf ke RPi
 */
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

/**
 * @brief Konfigurasi LMP91000 melalui I2C
 * @param en_pin Pin enable LMP yang akan dikonfigurasi
 * @param name Nama LMP untuk debug
 * @return true jika sukses, false jika gagal
 */
bool configureLMP(uint8_t en_pin, const char* name) {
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
    
    if (err1 == 0 && err2 == 0 && err3 == 0) {
        debugPrintf("LMP %s configured OK", name);
        return true;
    } else {
        debugPrintf("LMP %s config ERR (err1=%d err2=%d err3=%d)", name, err1, err2, err3);
        return false;
    }
}

/**
 * @brief Membaca tegangan dari satu LMP (dalam mV)
 * @param adc_pin Pin ADC untuk membaca VOUT
 * @param en_pin Pin enable LMP yang akan diaktifkan
 * @param name Nama untuk debug warning
 * @return Tegangan dalam mV, atau -1 jika error
 */
float readVoltage(uint8_t adc_pin, uint8_t en_pin, const char* name) {
    enableLMP(en_pin);
    delay(5);  // waktu stabilisasi sinyal
    int raw = analogRead(adc_pin);
    disableLMP(en_pin);
    float volt = (raw / (float)ADC_MAX_VALUE) * VREF_MV;
    
    // Debug: jika nilai di luar range wajar (0-3300 mV) tampilkan warning
    if (volt < 0 || volt > 3300) {
        debugPrintf("WARNING: %s ADC raw=%d volt=%.2f mV", name, raw, volt);
    }
    return volt;
}

// ============================
//  SETUP
// ============================
void setup() {
    // Inisialisasi Serial ke RPi
    RPI_SERIAL.begin(RPI_BAUD_RATE);
    delay(500);
    
    // Inisialisasi pin
    pinMode(EN_LMP1, OUTPUT);
    pinMode(EN_LMP2, OUTPUT);
    pinMode(EN_LMP3, OUTPUT);
    disableAllLMP();
    
    analogReadResolution(ADC_BIT_RESOLUTION);
    Wire.begin();
    Wire.setClock(100000);  // 100 kHz
    
    delay(100);
    
    debugPrint("=== OSCAR ESP32 v3.3 Starting ===");
    debugPrintf("Sampling interval: %d ms", SAMPLING_INTERVAL_MS);
    debugPrintf("VREF: %.2f mV", VREF_MV);
    
    // Konfigurasi setiap LMP
    bool ok1 = configureLMP(EN_LMP1, "miRNA-31");
    bool ok2 = configureLMP(EN_LMP2, "IL-8");
    bool ok3 = configureLMP(EN_LMP3, "Lactate");
    
    if (ok1 && ok2 && ok3) {
        debugPrint("All LMP configured successfully.");
        RPI_SERIAL.println("OSCAR_READY");
    } else {
        debugPrint("ERROR: Some LMP failed to configure.");
        if (!ok1) debugPrint("-> LMP1 (miRNA-31) FAILED");
        if (!ok2) debugPrint("-> LMP2 (IL-8) FAILED");
        if (!ok3) debugPrint("-> LMP3 (Lactate) FAILED");
        // Tetap kirim OSCAR_READY agar RPi tahu ESP32 hidup (meskipun error)
        RPI_SERIAL.println("OSCAR_READY");
    }
    
    lastStatusTime = millis();
}

// ============================
//  LOOP UTAMA
// ============================
void loop() {
    static uint32_t lastSend = 0;
    uint32_t now = millis();
    
    // Kirim data setiap interval
    if ((now - lastSend) >= SAMPLING_INTERVAL_MS) {
        float v_mirna   = readVoltage(ADC_LMP1, EN_LMP1, "miRNA-31");
        float v_il8     = readVoltage(ADC_LMP2, EN_LMP2, "IL-8");
        float v_lactate = readVoltage(ADC_LMP3, EN_LMP3, "Lactate");
        
        // Kirim data CSV ke RPi
        RPI_SERIAL.printf("%.2f,%.2f,%.2f,%lu\n", 
                          v_mirna, v_il8, v_lactate, now);
        dataCounter++;
        
        lastSend = now;
    }
    
    // Status periodik (setiap 5 detik)
    if ((now - lastStatusTime) >= 5000) {
        lastStatusTime = now;
        debugPrintf("Status: counter=%lu", dataCounter);
    }
}