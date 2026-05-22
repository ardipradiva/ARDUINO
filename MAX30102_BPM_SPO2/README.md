# 🩺 MAX30102 — BPM & SpO2 Monitor (ESP32-S3)

Sketch Arduino untuk membaca **detak jantung (BPM)** dan **saturasi oksigen darah (SpO2)** menggunakan sensor **MAX30102** pada board **ESP32-S3**.

---

## 📦 Kebutuhan Hardware

| Komponen | Keterangan |
|----------|------------|
| **ESP32-S3 Dev Module** | Board utama (contoh: ESP32-S3-DevKitC-1, ESP32-S3-WROOM-1) |
| **MAX30102 (GY-MAX30102)** | Sensor Pulse Oximeter & Heart Rate |
| **Kabel jumper** | 5 buah (VIN, GND, SDA, SCL, INT) |
| **Kabel USB-C** | Untuk upload dan Serial Monitor |

---

## 🔌 Wiring Diagram

```
  ┌──────────────┐          ┌──────────────┐
  │   MAX30102   │          │   ESP32-S3   │
  │              │          │              │
  │    VIN ──────┼──────────┤► 3V3         │
  │    GND ──────┼──────────┤► GND         │
  │    SDA ──────┼──────────┤► GPIO 5      │
  │    SCL ──────┼──────────┤► GPIO 6      │
  │    INT ──────┼──────────┤► GPIO 42     │
  │              │          │              │
  └──────────────┘          └──────────────┘
```

> ⚠️ **Penting:** MAX30102 beroperasi di **1.8V secara internal**, tetapi modul breakout GY-MAX30102 sudah memiliki **regulator** dan **level shifter** sehingga aman menggunakan **3V3** dari ESP32-S3. **Jangan hubungkan ke 5V** — ESP32-S3 tidak 5V-tolerant pada GPIO-nya.

---

## 🛠️ Setup Arduino IDE

### 1. Install Arduino IDE

Download dan install **Arduino IDE 2.x** dari:
- https://www.arduino.cc/en/software

---

### 2. Install Board ESP32-S3

1. Buka **File → Preferences**
2. Pada field **"Additional Board Manager URLs"**, tambahkan:
   ```
   https://raw.githubusercontent.com/espressif/arduino-esp32/gh-pages/package_esp32_index.json
   ```
3. Buka **Tools → Board → Boards Manager**
4. Cari **"esp32"** oleh **Espressif Systems**
5. Klik **Install** (versi terbaru, minimal **v2.0.11** atau **v3.x**)

---

### 3. Install Library

Buka **Sketch → Include Library → Manage Libraries**, lalu cari dan install:

| Library | Author | Versi | Keterangan |
|---------|--------|-------|------------|
| **SparkFun MAX3010x Pulse and Proximity Sensor Library** | SparkFun Electronics | ≥ 1.1.2 | Library utama untuk MAX30102. Sudah termasuk algoritma `spo2_algorithm.h` dan `heartRate.h` |

> 💡 Library ini kompatibel dengan MAX30102, MAX30105, dan MAX30101.

---

### 4. Konfigurasi Board & Tools ⚙️

Pilih **Tools → Board → esp32 → ESP32S3 Dev Module**, lalu atur **Tools** menu sebagai berikut:

| Setting | Nilai | Keterangan |
|---------|-------|------------|
| **Board** | `ESP32S3 Dev Module` | Board utama |
| **USB CDC On Boot** | `Enabled` | Agar Serial Monitor bekerja via USB langsung |
| **CPU Frequency** | `240MHz (WiFi)` | Performa maksimal |
| **Core Debug Level** | `None` | Set ke `Verbose` jika ingin debug |
| **USB DFU On Boot** | `Disabled` | Tidak perlu DFU mode |
| **Erase All Flash Before Sketch Upload** | `Disabled` | Enable jika ada masalah boot |
| **Events Run On** | `Core 1` | Default |
| **Flash Mode** | `QIO 80MHz` | Mode standar, performa optimal |
| **Flash Size** | `16MB (128Mb)` | Sesuaikan dengan board Anda (cek datasheet). Umumnya **4MB**, **8MB**, atau **16MB** |
| **JTAG Adapter** | `Disabled` | Tidak digunakan |
| **Arduino Runs On** | `Core 1` | Default |
| **USB Firmware MSC On Boot** | `Disabled` | Tidak digunakan |
| **Partition Scheme** | `Default 4MB with spiffs (1.2MB APP/1.5MB SPIFFS)` | Sesuaikan dengan Flash Size. Untuk 16MB gunakan `16MB Flash (3MB APP/9.9MB FATFS)` |
| **PSRAM** | `OPI PSRAM` | **Penting!** Pilih sesuai board Anda (lihat tabel di bawah) |
| **Upload Mode** | `UART0 / Hardware CDC` | Untuk upload via USB |
| **Upload Speed** | `921600` | Kecepatan upload. Turunkan ke `460800` atau `115200` jika gagal upload |
| **USB Mode** | `Hardware CDC and JTAG` | Agar Serial Monitor via USB berfungsi |
| **Port** | `COMxx` | Pilih port USB yang sesuai (cek Device Manager) |

---

### 5. Konfigurasi PSRAM 🧠

PSRAM (Pseudo-Static RAM) adalah memori tambahan pada ESP32-S3 untuk menyimpan data besar. **Untuk sketch ini PSRAM tidak wajib**, tetapi perlu di-set dengan benar agar board tidak crash.

| Kondisi Board Anda | Setting PSRAM |
|---------------------|---------------|
| Board **TANPA PSRAM** (misal: ESP32-S3-WROOM-1 N4) | `Disabled` |
| Board dengan **QSPI PSRAM** (misal: ESP32-S3-WROOM-1 N4R2) | `QSPI PSRAM` |
| Board dengan **OPI PSRAM** (misal: ESP32-S3-WROOM-1 N16R8, N8R8) | `OPI PSRAM` |

> 💡 **Cara cek PSRAM board Anda:**
> - Lihat **marking** pada chip ESP32-S3 di board:
>   - `N4` = 4MB Flash, Tanpa PSRAM
>   - `N4R2` = 4MB Flash, 2MB QSPI PSRAM
>   - `N8R8` = 8MB Flash, 8MB OPI PSRAM
>   - `N16R8` = 16MB Flash, 8MB OPI PSRAM
> - Atau cek spesifikasi dari toko/datasheet board Anda.
>
> ⚠️ **Jika Anda set PSRAM salah** (misal: pilih `OPI PSRAM` pada board tanpa PSRAM), board **akan gagal boot / restart terus-menerus**!

---

### 6. Konfigurasi Flash Size 💾

| Marking Chip | Flash Size | Partition Scheme yang Disarankan |
|--------------|------------|----------------------------------|
| `N4` / `N4R2` | **4MB** | `Default 4MB with spiffs (1.2MB APP/1.5MB SPIFFS)` |
| `N8` / `N8R8` | **8MB** | `8MB with spiffs (3MB APP/1.5MB SPIFFS)` |
| `N16` / `N16R8` | **16MB** | `16MB Flash (3MB APP/9.9MB FATFS)` |

---

## 🚀 Upload & Jalankan

### Langkah Upload

1. Hubungkan ESP32-S3 ke PC via **kabel USB-C**
2. Pilih **port COM** yang muncul di **Tools → Port**
3. Klik tombol **Upload** (→) di Arduino IDE
4. Tunggu hingga proses compile & upload selesai

### Masuk Boot Mode (jika upload gagal)

Beberapa board ESP32-S3 perlu masuk **download mode** secara manual:
1. **Tekan dan tahan** tombol **BOOT** pada board
2. **Tekan sekali** tombol **RESET** (sambil tetap tahan BOOT)
3. **Lepas** tombol BOOT
4. Klik **Upload** di Arduino IDE
5. Setelah upload selesai, tekan **RESET** sekali lagi

---

### Buka Serial Monitor

1. Buka **Tools → Serial Monitor** (atau tekan `Ctrl + Shift + M`)
2. Set baud rate ke **115200**
3. Letakkan jari di atas sensor MAX30102
4. Tunggu ~4 detik untuk sampel awal

### Contoh Output Serial Monitor

```
════════════════════════════════════════
  MAX30102 — BPM & SpO2 Monitor
  Board: ESP32-S3
════════════════════════════════════════

[INFO] I2C dimulai — SDA: GPIO5, SCL: GPIO6
[INFO] INT Pin: GPIO42
[OK]    MAX30102 terdeteksi!
[OK]    Sensor dikonfigurasi!

────────────────────────────────────────
  Letakkan jari di atas sensor...
  Tekan dengan lembut, jangan terlalu kuat.
────────────────────────────────────────

[INIT]  Mengumpulkan sampel awal (tunggu ~4 detik)...
        Sampel: 0 / 100
        Sampel: 25 / 100
        Sampel: 50 / 100
        Sampel: 75 / 100
        Sampel: 100 / 100
[OK]    Sampel awal terkumpul!

────────────────────────────────────────
  ❤️  BPM (Real-time)  : 78 bpm
  💓 Heart Rate (Algo) : 76 bpm
  🫁 SpO2              : 97 %
  ✅ Status            : Normal
  🌡️  Suhu Sensor       : 28.3 °C
────────────────────────────────────────
```

---

## ❗ Troubleshooting

### Sensor tidak terdeteksi (`MAX30102 tidak terdeteksi!`)

| Penyebab | Solusi |
|----------|--------|
| Wiring salah | Cek ulang SDA → GPIO5, SCL → GPIO6, VIN → 3V3, GND → GND |
| Kabel jumper longgar | Ganti kabel atau solder langsung |
| Modul MAX30102 rusak | Coba I2C Scanner sketch untuk cek address `0x57` |
| I2C pin salah | Pastikan `Wire.begin(5, 6)` sesuai kode |

**I2C Scanner** — Salin sketch di bawah untuk cek apakah sensor terdeteksi:
```cpp
#include <Wire.h>
void setup() {
  Serial.begin(115200);
  Wire.begin(5, 6);  // SDA=GPIO5, SCL=GPIO6
  Serial.println("Scanning I2C...");
  for (byte addr = 1; addr < 127; addr++) {
    Wire.beginTransmission(addr);
    if (Wire.endTransmission() == 0) {
      Serial.printf("Device ditemukan di address 0x%02X\n", addr);
    }
  }
  Serial.println("Scan selesai.");
}
void loop() {}
```
> MAX30102 seharusnya muncul di address **0x57**.

---

### Board restart terus-menerus (boot loop)

| Penyebab | Solusi |
|----------|--------|
| PSRAM salah | Ubah **Tools → PSRAM** ke `Disabled`, lalu upload ulang |
| Flash Size salah | Sesuaikan dengan chip marking board Anda |
| Brownout | Gunakan kabel USB yang lebih baik atau power supply terpisah |

---

### Upload gagal / Port COM tidak muncul

| Penyebab | Solusi |
|----------|--------|
| Driver belum terinstall | Install driver **CP2102** atau **CH340** sesuai chip USB-to-UART pada board |
| Kabel USB rusak / data-only | Gunakan kabel USB yang support **data transfer** (bukan charging-only) |
| Perlu masuk Boot Mode | Ikuti langkah "Masuk Boot Mode" di atas |
| USB CDC belum aktif | Set **Tools → USB CDC On Boot** ke `Enabled` |

---

### Pembacaan BPM / SpO2 tidak stabil

| Penyebab | Solusi |
|----------|--------|
| Jari terlalu kuat ditekan | Tekan **lembut** saja, jangan sampai memutus aliran darah |
| Jari tidak menutup sensor | Pastikan jari **menutupi seluruh** permukaan sensor |
| Cahaya ambient terlalu terang | Tutup sensor dari cahaya luar (gelap = lebih akurat) |
| Jari bergerak | Tahan **diam** selama pembacaan |
| Threshold terlalu tinggi/rendah | Ubah `FINGER_THRESHOLD` di kode (default: `50000`). Turunkan jika jari sulit terdeteksi |

---

## 📐 Referensi SpO2

| SpO2 (%) | Kategori | Keterangan |
|----------|----------|------------|
| 95 – 100 | ✅ **Normal** | Saturasi oksigen sehat |
| 90 – 94 | ⚠️ **Rendah** | Perlu perhatian medis, monitor intensif |
| < 90 | 🚨 **Kritis** | Hipoksemia — segera hubungi dokter |

---

## 📐 Referensi BPM (Heart Rate)

| BPM | Kategori |
|-----|----------|
| < 60 | Bradikardia (lambat) |
| 60 – 100 | ✅ Normal |
| > 100 | Takikardia (cepat) |

---

## 📂 Struktur File

```
ARDUINO/
└── MAX30102_BPM_SPO2/
    ├── MAX30102_BPM_SPO2.ino   ← Sketch utama
    └── README.md               ← File ini
```

---

## 🔗 Referensi

- [SparkFun MAX3010x Library (GitHub)](https://github.com/sparkfun/SparkFun_MAX3010x_Sensor_Library)
- [MAX30102 Datasheet (Maxim Integrated)](https://datasheets.maximintegrated.com/en/ds/MAX30102.pdf)
- [ESP32-S3 Datasheet (Espressif)](https://www.espressif.com/sites/default/files/documentation/esp32-s3_datasheet_en.pdf)
- [Arduino-ESP32 Board Package](https://github.com/espressif/arduino-esp32)
