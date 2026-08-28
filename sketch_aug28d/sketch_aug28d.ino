/**
 * @file oscar_3sensor_no_negative.ino
 * @brief OSCAR - 3 LMP91000, baseline manual, clamp delta negatif ke 0
 * @version 14.0
 * 
 * Perintah Serial:
 *   B : Set baseline (rata-rata 5 pembacaan)
 *   S : Baca sampel, hitung delta, clamp negatif ke 0, kirim konsentrasi
 * 
 * Output: mV1,mV2,mV3,conc1,conc2,conc3,timestamp
 */

#include <Wire.h>

// ============================
// KONFIGURASI
// ============================
#define SAMPLING_INTERVAL_MS  100
#define ADC_BIT_RESOLUTION    12
#define ADC_MAX_VALUE         4095
#define VREF_MV               3300.0f
#define ADC_SAMPLES           10
#define STABILIZE_DELAY_MS    15
#define UART_BAUD_RATE        115200

// SLOPE untuk konversi delta ke konsentrasi (contoh)
#define SLOPE_MIRNA   0.05f   // 1 mV delta → 0.05 RQ
#define SLOPE_LACTATE 3.0f    // 1 mV delta → 3.0 µM
#define SLOPE_IL8     1.5f    // 1 mV delta → 1.5 pg/mg

// ============================
// PIN DEFINITIONS
// ============================
constexpr uint8_t EN_LMP1 = 23;
constexpr uint8_t EN_LMP2 = 14;
constexpr uint8_t EN_LMP3 = 25;
constexpr uint8_t ADC_LMP1 = 34;
constexpr uint8_t ADC_LMP2 = 35;
constexpr uint8_t ADC_LMP3 = 32;

// ============================
// LMP91000 REGISTERS
// ============================
constexpr uint8_t LMP_I2C_ADDR = 0x28;
constexpr uint8_t LMP_REG_TIACN  = 0x10;
constexpr uint8_t LMP_REG_REFCN  = 0x11;
constexpr uint8_t LMP_REG_MODECN = 0x12;
constexpr uint8_t LMP_TIACN_VAL  = 0x01;  // gain 10kΩ
constexpr uint8_t LMP_REFCN_VAL  = 0x10;  // bias 40%
constexpr uint8_t LMP_MODECN_VAL = 0x03;  // continuous

// ============================
// GLOBAL VARIABLES
// ============================
float baseline_mV[3] = {0, 0, 0};
bool baselineSet = false;
uint32_t dataCounter = 0;
uint32_t lastSendTime = 0;

// ============================
// LMP FUNCTIONS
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
  for (int i=0; i<ADC_SAMPLES; i++) {
    sum += analogRead(adc_pin);
    delay(1);
  }
  disableLMP(en_pin);
  float avg = sum / (float)ADC_SAMPLES;
  return (avg / ADC_MAX_VALUE) * VREF_MV;
}

// ============================
// SETUP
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

  configureLMP(EN_LMP1);
  configureLMP(EN_LMP2);
  configureLMP(EN_LMP3);

  Serial.println("OSCAR_READY");
  Serial.println("Commands: B=Set Baseline, S=Read Sample (clamp negatif ke 0)");
  lastSendTime = millis();
}

// ============================
// LOOP
// ============================
void loop() {
  uint32_t now = millis();

  // Baca perintah dari Serial
  if (Serial.available()) {
    char cmd = Serial.read();
    if (cmd == 'B' || cmd == 'b') {
      // Set baseline: rata-rata 5 pembacaan
      float sum1=0, sum2=0, sum3=0;
      for (int i=0; i<5; i++) {
        sum1 += readVoltage(ADC_LMP1, EN_LMP1);
        sum2 += readVoltage(ADC_LMP2, EN_LMP2);
        sum3 += readVoltage(ADC_LMP3, EN_LMP3);
        delay(200);
      }
      baseline_mV[0] = sum1 / 5.0;
      baseline_mV[1] = sum2 / 5.0;
      baseline_mV[2] = sum3 / 5.0;
      baselineSet = true;
      Serial.printf("BASELINE SET: %.2f, %.2f, %.2f mV\n", 
                    baseline_mV[0], baseline_mV[1], baseline_mV[2]);
    }
    else if (cmd == 'S' || cmd == 's') {
      if (!baselineSet) {
        Serial.println("ERROR: Baseline belum di-set. Kirim B dulu.");
        return;
      }
      // Baca mV sampel
      float mV1 = readVoltage(ADC_LMP1, EN_LMP1);
      float mV2 = readVoltage(ADC_LMP2, EN_LMP2);
      float mV3 = readVoltage(ADC_LMP3, EN_LMP3);

      // Hitung delta, clamp negatif ke 0
      float d1 = mV1 - baseline_mV[0];
      float d2 = mV2 - baseline_mV[1];
      float d3 = mV3 - baseline_mV[2];
      if (d1 < 0) d1 = 0;
      if (d2 < 0) d2 = 0;
      if (d3 < 0) d3 = 0;

      // Hitung konsentrasi
      float c1 = SLOPE_MIRNA * d1;
      float c2 = SLOPE_LACTATE * d2;
      float c3 = SLOPE_IL8 * d3;

      // Kirim data: mV1,mV2,mV3,conc1,conc2,conc3,timestamp
      Serial.printf("%.2f,%.2f,%.2f,%.4f,%.2f,%.2f,%lu\n",
                    mV1, mV2, mV3, c1, c2, c3, millis());
      dataCounter++;
    }
  }

  // Kirim data otomatis setiap 500ms (opsional, jika ingin tanpa perintah S)
  // jika Anda ingin otomatis, aktifkan blok ini, tapi hati-hati baseline harus sudah diset
  /*
  if (baselineSet && (now - lastSendTime) >= 500) {
    float mV1 = readVoltage(ADC_LMP1, EN_LMP1);
    float mV2 = readVoltage(ADC_LMP2, EN_LMP2);
    float mV3 = readVoltage(ADC_LMP3, EN_LMP3);
    float d1 = mV1 - baseline_mV[0]; if (d1 < 0) d1 = 0;
    float d2 = mV2 - baseline_mV[1]; if (d2 < 0) d2 = 0;
    float d3 = mV3 - baseline_mV[2]; if (d3 < 0) d3 = 0;
    float c1 = SLOPE_MIRNA * d1;
    float c2 = SLOPE_LACTATE * d2;
    float c3 = SLOPE_IL8 * d3;
    Serial.printf("%.2f,%.2f,%.2f,%.4f,%.2f,%.2f,%lu\n",
                  mV1, mV2, mV3, c1, c2, c3, millis());
    lastSendTime = now;
  }
  */

  delay(1);
}