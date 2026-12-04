# Pengukur Tinggi Badan Otomatis — ESP32 + VL53L0X + OLED

Badanmu tumbuh berapa senti tahun ini? Alat kecil ini mengukur tinggi
badanmu sendiri tanpa penggaris dan tanpa bantuan orang lain. Sensor
laser VL53L0X dipasang 200 cm dari lantai menghadap ke bawah; begitu
kamu berdiri di bawahnya, laser menembak ke ubun-ubunmu, ESP32
menghitung selisihnya, dan angka tinggimu langsung muncul di layar
OLED — lengkap dengan bunyi buzzer sekali sebagai tanda pengukuran
selesai.

Video penjelasan (60 detik):
https://youtube.com/shorts/asiW-l3cTD0

## Komponen

| Bagian | Keterangan |
|---|---|
| ESP32 DevKit | Otak alat, membaca sensor dan menggerakkan OLED + buzzer |
| VL53L0X (GY-530) | Sensor laser Time of Flight, I2C alamat 0x29 |
| OLED SSD1306 128x64 | Tampil tinggi badan, I2C alamat 0x3C |
| Buzzer aktif 5V | Bunyi sekali saat orang terdeteksi |
| Kabel jumper | Secukupnya |
| USB 5V | Catu daya ESP32 |

## Wiring

| Dari | Ke |
|---|---|
| VL53L0X VCC | ESP32 3V3 |
| VL53L0X GND | ESP32 GND |
| VL53L0X SDA | ESP32 GPIO21 |
| VL53L0X SCL | ESP32 GPIO22 |
| OLED VCC | ESP32 3V3 |
| OLED GND | ESP32 GND |
| OLED SDA | ESP32 GPIO21 |
| OLED SCL | ESP32 GPIO22 |
| Buzzer + | ESP32 GPIO25 |
| Buzzer - | ESP32 GND |
| USB 5V | ESP32 (port USB) |
| Semua GND | Digabung |

Skema lengkap: [schematic.png](schematic.png)

## Cara kerja

VL53L0X menembakkan pulsa laser inframerah 940 nm (Class 1, aman
untuk mata) dan mengukur waktu yang dibutuhkan pantulannya untuk
kembali dari ubun-ubun — prinsip Time of Flight. Karena sensor
dipasang pada ketinggian yang diketahui dari lantai, tinggi badan
tinggal dikurangi:

```
Tinggi badan = tinggi sensor - jarak terukur
             = 200 cm - jarak (cm)
```

ESP32 membaca jarak tiap 100 milidetik, merata-ratakan 5 bacaan
terakhir supaya angkanya stabil, lalu menampilkan tinggi dalam
sentimeter dengan satu angka desimal di OLED dan di Serial Monitor.
Begitu orang baru muncul di bawah sensor, buzzer berbunyi sekali.
Kalau tidak ada orang di bawah sensor, layar kembali ke tampilan
siaga.

## Konfigurasi

Ubah konstanta ini di `PengukurTinggiBadanVL53L0X.ino` bila pemasanganmu
berbeda:

| Konstanta | Nilai | Keterangan |
|---|---|---|
| `TINGGI_SENSOR_MM` | 2000 | Tinggi sensor dari lantai (mm) |
| `JUMLAH_SAMPEL` | 5 | Jumlah bacaan yang dirata-rata |
| `INTERVAL_BACA_MS` | 100 | Jeda antar bacaan (ms) |
| `PIN_BUZZER` | 25 | Pin buzzer aktif |

Sensor dipakai dalam mode long range (`VL53L0X_SENSE_LONG_RANGE`)
supaya jangkauan penuh 2 meter tercapai.

## Fakta sensor (datasheet ST VL53L0X)

| Parameter | Nilai |
|---|---|
| Jangkauan | 30 - 2000 mm (mode long range, target putih, cahaya redup) |
| Akurasi | ±3% tipikal (mode high accuracy) |
| Resolusi | 1 mm |
| Laser | 940 nm VCSEL, Class 1 (aman untuk mata) |
| Antarmuka | I2C sampai 400 kHz, alamat default 0x29 |
| Sudut pandang | 25 derajat |

Catatan: dalam mode default jangkauan efektif sekitar 1,2 meter;
mode long range yang dipakai sketch ini mencapai 2 meter. Akurasi
bergantung pada warna dan pantulan target serta cahaya sekitar.

## Hasil compile (terverifikasi)

- Board: ESP32 Dev Module (`esp32:esp32:esp32`), ESP32 core 4.0.0
- Arduino CLI 1.6.0
- Sketch: 345.281 byte (26%) dari 1.310.720 byte flash
- Variabel global: 25.984 byte (7%) dari 327.680 byte RAM
- Library: Adafruit_VL53L0X 1.2.5, Adafruit_SSD1306 2.5.18,
  Adafruit_GFX 2.0.0, Adafruit_BusIO 1.17.4 (lihat folder `libraries/`)

## Cara pakai

1. Pasang VL53L0X 200 cm dari lantai, menghadap ke bawah.
2. Rangkai sesuai tabel wiring dan skema.
3. Install library dari folder `libraries/` (atau via Library Manager).
4. Pilih board ESP32 Dev Module, lalu upload sketch.
5. Berdiri di bawah sensor — tinggi badanmu tampil di OLED.

## Lisensi

MIT — lihat [LICENSE](LICENSE).
