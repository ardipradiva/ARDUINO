/*
 * ============================================================
 *  MAX30102 — Deteksi BPM & SpO2
 *  Board  : ESP32-S3
 *  Sensor : MAX30102 (GY-MAX30102 breakout)
 * ============================================================
 *  Wiring:
 *    MAX30102  →  ESP32-S3
 *    ─────────────────────
 *    VIN       →  3V3
 *    GND       →  GND
 *    SDA       →  GPIO 5
 *    SCL       →  GPIO 6
 *    INT       →  GPIO 42
 * ============================================================
 *  Library yang dibutuhkan (install via Arduino Library Manager):
 *    1. SparkFun MAX3010x Pulse and Proximity Sensor Library
 *       (by SparkFun Electronics)
 * ============================================================
 *  Cara Pakai:
 *    1. Install library di atas
 *    2. Pilih board "ESP32S3 Dev Module" di Arduino IDE
 *    3. Upload sketch ini
 *    4. Buka Serial Monitor (115200 baud)
 *    5. Letakkan jari di atas sensor MAX30102
 *    6. Tunggu beberapa detik sampai pembacaan stabil
 * ============================================================
 */

#include <Wire.h>
#include "MAX30105.h"           // Library SparkFun (mendukung MAX30102)
#include "spo2_algorithm.h"     // Algoritma SpO2 bawaan library SparkFun
#include "heartRate.h"          // Algoritma Heart Rate bawaan library SparkFun

// ──────────────────────────────────────────────
//  KONFIGURASI PIN (sesuai wiring Anda)
// ──────────────────────────────────────────────
#define SDA_PIN     5
#define SCL_PIN     6
#define INT_PIN     42

// ──────────────────────────────────────────────
//  KONSTANTA
// ──────────────────────────────────────────────
#define BUFFER_LENGTH   100     // Jumlah sampel untuk algoritma SpO2
#define FINGER_THRESHOLD 50000  // Ambang batas IR untuk deteksi jari (sesuaikan jika perlu)

// ──────────────────────────────────────────────
//  OBJEK SENSOR
// ──────────────────────────────────────────────
MAX30105 particleSensor;

// ──────────────────────────────────────────────
//  VARIABEL GLOBAL — Buffer SpO2
// ──────────────────────────────────────────────
uint32_t irBuffer[BUFFER_LENGTH];   // Data LED inframerah
uint32_t redBuffer[BUFFER_LENGTH];  // Data LED merah

int32_t  spo2Value;                 // Nilai SpO2 hasil kalkulasi
int8_t   spo2Valid;                 // Flag validitas SpO2
int32_t  heartRateValue;            // Nilai Heart Rate hasil kalkulasi
int8_t   heartRateValid;            // Flag validitas Heart Rate

// ──────────────────────────────────────────────
//  VARIABEL — Real-time BPM (rata-rata bergerak)
// ──────────────────────────────────────────────
const byte RATE_SIZE = 4;           // Jumlah sampel untuk rata-rata BPM
byte rates[RATE_SIZE];
byte rateSpot = 0;
long lastBeat = 0;
float beatsPerMinute;
int   beatAvg;

// ══════════════════════════════════════════════
//  SETUP
// ══════════════════════════════════════════════
void setup() {
  Serial.begin(115200);
  delay(3000);  // Tunggu 3 detik agar USB Serial stabil


  Serial.println();
  Serial.println("════════════════════════════════════════");
  Serial.println("  MAX30102 — BPM & SpO2 Monitor");
  Serial.println("  Board: ESP32-S3");
  Serial.println("════════════════════════════════════════");
  Serial.println();

  // --- Inisialisasi I2C dengan pin kustom ---
  Wire.begin(SDA_PIN, SCL_PIN);
  delay(100);  // Beri waktu I2C stabil
  Serial.printf("[INFO] I2C dimulai — SDA: GPIO%d, SCL: GPIO%d\n", SDA_PIN, SCL_PIN);

  // --- Konfigurasi pin INT sebagai input ---
  pinMode(INT_PIN, INPUT_PULLUP);
  Serial.printf("[INFO] INT Pin: GPIO%d\n", INT_PIN);

  // --- Inisialisasi sensor MAX30102 (dengan retry) ---
  Serial.println("[INFO] Menghubungkan ke MAX30102...");
  bool sensorFound = false;
  for (int attempt = 1; attempt <= 5; attempt++) {
    Serial.printf("        Percobaan %d/5...\n", attempt);
    if (particleSensor.begin(Wire, I2C_SPEED_STANDARD)) {  // Gunakan STANDARD speed (100kHz) agar stabil
      sensorFound = true;
      break;
    }
    delay(500);  // Tunggu sebentar sebelum retry
  }

  if (!sensorFound) {
    Serial.println("[ERROR] MAX30102 tidak terdeteksi setelah 5 percobaan!");
    Serial.println("        Periksa wiring:");
    Serial.println("          VIN → 3V3");
    Serial.println("          GND → GND");
    Serial.println("          SDA → GPIO 5");
    Serial.println("          SCL → GPIO 6");
    Serial.println("        Restart board setelah memperbaiki wiring.");
    while (1) {
      delay(1000);
    }
  }
  Serial.println("[OK]    MAX30102 terdeteksi!");

  // --- Konfigurasi sensor ---
  // Parameter optimal untuk pembacaan BPM & SpO2
  byte ledBrightness  = 60;    // Intensitas LED (0-255). 60 = cukup terang, hemat daya
  byte sampleAverage  = 4;     // Rata-rata sampel: 1, 2, 4, 8, 16, 32
  byte ledMode        = 2;     // Mode LED: 1 = Red only (BPM), 2 = Red + IR (BPM + SpO2)
  byte sampleRate     = 100;   // Sample rate: 50, 100, 200, 400, 800, 1000, 1600, 3200
  int  pulseWidth     = 411;   // Pulse width: 69, 118, 215, 411 (lebar = lebih akurat)
  int  adcRange       = 4096;  // ADC range: 2048, 4096, 8192, 16384

  particleSensor.setup(ledBrightness, sampleAverage, ledMode,
                       sampleRate, pulseWidth, adcRange);

  // Aktifkan pembacaan suhu die (opsional, untuk kalibrasi internal)
  particleSensor.enableDIETEMPRDY();

  Serial.println("[OK]    Sensor dikonfigurasi!");
  Serial.println();
  Serial.println("────────────────────────────────────────");
  Serial.println("  Letakkan jari di atas sensor...");
  Serial.println("  Tekan dengan lembut, jangan terlalu kuat.");
  Serial.println("────────────────────────────────────────");
  Serial.println();

  // --- Kumpulkan data awal untuk algoritma SpO2 ---
  Serial.println("[INIT]  Mengumpulkan sampel awal (tunggu ~4 detik)...");
  collectInitialSamples();
  Serial.println("[OK]    Sampel awal terkumpul!");
  Serial.println();
}

// ══════════════════════════════════════════════
//  LOOP UTAMA
// ══════════════════════════════════════════════
void loop() {
  // --- Geser 25 sampel terakhir ke awal buffer ---
  // Ini membuat kalkulasi lebih efisien (hanya perlu 25 sampel baru per iterasi)
  for (byte i = 25; i < BUFFER_LENGTH; i++) {
    redBuffer[i - 25] = redBuffer[i];
    irBuffer[i - 25]  = irBuffer[i];
  }

  // --- Kumpulkan 25 sampel baru ---
  for (byte i = 75; i < BUFFER_LENGTH; i++) {
    while (particleSensor.available() == false) {
      particleSensor.check();  // Periksa data baru dari sensor
    }

    redBuffer[i] = particleSensor.getRed();
    irBuffer[i]  = particleSensor.getIR();

    // --- Deteksi real-time BPM (bersamaan dengan pengumpulan sampel) ---
    long irValue = irBuffer[i];

    // Cek apakah ada jari di sensor
    if (irValue > FINGER_THRESHOLD) {
      if (checkForBeat(irValue) == true) {
        long delta = millis() - lastBeat;
        lastBeat = millis();

        beatsPerMinute = 60.0 / (delta / 1000.0);

        // Filter nilai BPM yang masuk akal (20 - 255 BPM)
        if (beatsPerMinute > 20 && beatsPerMinute < 255) {
          rates[rateSpot++] = (byte)beatsPerMinute;
          rateSpot %= RATE_SIZE;

          // Hitung rata-rata BPM
          beatAvg = 0;
          for (byte x = 0; x < RATE_SIZE; x++) {
            beatAvg += rates[x];
          }
          beatAvg /= RATE_SIZE;
        }
      }
    }

    particleSensor.nextSample();  // Pindah ke sampel berikutnya
  }

  // --- Kalkulasi SpO2 dan Heart Rate dari buffer ---
  maxim_heart_rate_and_oxygen_saturation(
    irBuffer, BUFFER_LENGTH,
    redBuffer,
    &spo2Value, &spo2Valid,
    &heartRateValue, &heartRateValid
  );

  // --- Cek apakah ada jari di sensor ---
  long currentIR = particleSensor.getIR();
  if (currentIR < FINGER_THRESHOLD) {
    // Tidak ada jari terdeteksi
    Serial.println("⚠️  Jari tidak terdeteksi — Letakkan jari di sensor!");
    Serial.println();
    delay(500);
    return;
  }

  // --- Tampilkan hasil di Serial Monitor ---
  Serial.println("────────────────────────────────────────");

  // BPM (Real-time average)
  Serial.printf("  ❤️  BPM (Real-time)  : %d bpm\n", beatAvg);

  // Heart Rate dari algoritma SpO2
  if (heartRateValid) {
    Serial.printf("  💓 Heart Rate (Algo) : %d bpm\n", heartRateValue);
  } else {
    Serial.println("  💓 Heart Rate (Algo) : -- (belum valid)");
  }

  // SpO2
  if (spo2Valid) {
    Serial.printf("  🫁 SpO2              : %d %%\n", spo2Value);

    // Peringatan level SpO2
    if (spo2Value >= 95) {
      Serial.println("  ✅ Status            : Normal");
    } else if (spo2Value >= 90) {
      Serial.println("  ⚠️  Status            : Rendah — Perlu perhatian!");
    } else {
      Serial.println("  🚨 Status            : Kritis — Segera hubungi dokter!");
    }
  } else {
    Serial.println("  🫁 SpO2              : -- (belum valid)");
  }

  // Suhu sensor (die temperature)
  float temperature = particleSensor.readTemperature();
  Serial.printf("  🌡️  Suhu Sensor       : %.1f °C\n", temperature);

  Serial.println("────────────────────────────────────────");
  Serial.println();

  // === OUTPUT FORMAT JSON (untuk integrasi dengan sistem lain) ===
  // Uncomment baris di bawah jika ingin mengirim data via Serial ke Python/RPM
  /*
  Serial.print("{");
  Serial.printf("\"bpm\":%d,", beatAvg);
  Serial.printf("\"heartRate\":%d,", heartRateValid ? heartRateValue : -1);
  Serial.printf("\"spo2\":%d,", spo2Valid ? spo2Value : -1);
  Serial.printf("\"spo2Valid\":%d,", spo2Valid);
  Serial.printf("\"temperature\":%.1f", temperature);
  Serial.println("}");
  */
}

// ══════════════════════════════════════════════
//  FUNGSI: Kumpulkan Sampel Awal
// ══════════════════════════════════════════════
void collectInitialSamples() {
  for (byte i = 0; i < BUFFER_LENGTH; i++) {
    while (particleSensor.available() == false) {
      particleSensor.check();
    }

    redBuffer[i] = particleSensor.getRed();
    irBuffer[i]  = particleSensor.getIR();

    // Tampilkan progress
    if (i % 25 == 0) {
      Serial.printf("        Sampel: %d / %d\n", i, BUFFER_LENGTH);
    }

    particleSensor.nextSample();
  }
  Serial.printf("        Sampel: %d / %d\n", BUFFER_LENGTH, BUFFER_LENGTH);
}
