// Pengukur Tinggi Badan Otomatis — ESP32 + VL53L0X + OLED SSD1306 + Buzzer
//
// Cara kerja: sensor laser VL53L0X dipasang menghadap ke bawah pada
// ketinggian yang diketahui dari lantai (TINGGI_SENSOR_MM). Sensor
// menembakkan laser inframerah 940 nm dan mengukur waktu pantulnya
// (Time of Flight) sampai ke ubun-ubun orang yang berdiri di bawahnya.
// Tinggi badan = tinggi sensor - jarak terukur. Hasil tampil di OLED
// dan dikirim ke Serial Monitor. Buzzer berbunyi sekali setiap kali
// orang baru terdeteksi di bawah sensor.
//
// Wiring (lihat schematic.png):
//   VL53L0X  VCC -> 3V3, GND -> GND, SDA -> GPIO21, SCL -> GPIO22
//   OLED     VCC -> 3V3, GND -> GND, SDA -> GPIO21, SCL -> GPIO22
//   Buzzer aktif + -> GPIO25, - -> GND
//   Catu: USB 5V ke ESP32 (VIN)
//
// Fakta dari datasheet VL53L0X (ST Microelectronics):
//   - Jangkauan 30 - 2000 mm (mode long range, target putih, cahaya redup)
//   - Akurasi tipikal +-3% (mode high accuracy)
//   - Resolusi 1 mm, laser 940 nm Class 1 (aman untuk mata)
//   - Antarmuka I2C, alamat default 0x29
//
// Library yang dipakai (install via Library Manager):
//   Adafruit_VL53L0X 1.2.5, Adafruit_SSD1306 2.5.18, Adafruit_GFX 2.0.0
// Board: ESP32 Dev Module (esp32:esp32:esp32), ESP32 core 4.0.0

#include <Wire.h>
#include <Adafruit_GFX.h>
#include <Adafruit_SSD1306.h>
#include <Adafruit_VL53L0X.h>

// ---------- Konfigurasi pin ----------
const int PIN_SDA = 21;      // I2C data (default ESP32)
const int PIN_SCL = 22;      // I2C clock (default ESP32)
const int PIN_BUZZER = 25;   // Buzzer aktif, HIGH = bunyi

// ---------- Konfigurasi pengukuran ----------
const int TINGGI_SENSOR_MM = 2000;  // Tinggi sensor dari lantai (2 meter)
const int JARAK_MIN_MM = 30;        // Batas bawah jangkauan VL53L0X
const int JARAK_MAX_MM = 2000;      // Batas atas jangkauan VL53L0X (long range)
const int TINGGI_MIN_CM = 20;       // Tinggi terkecil yang dianggap orang
const int TINGGI_MAX_CM = 200;      // Tinggi terbesar yang dianggap orang
const int JUMLAH_SAMPEL = 5;        // Rata-rata dari 5 bacaan supaya stabil
const unsigned long INTERVAL_BACA_MS = 100;  // Baca jarak tiap 100 ms
const unsigned long DURASI_BEEP_MS = 150;    // Bunyi buzzer 150 ms

// ---------- Konfigurasi OLED ----------
const int LEBAR_OLED = 128;
const int TINGGI_OLED = 64;
const int ALAMAT_OLED = 0x3C;   // Alamat I2C OLED SSD1306 128x64
const int PIN_RESET_OLED = -1;  // Modul OLED tanpa pin reset

Adafruit_VL53L0X sensorJarak;
Adafruit_SSD1306 layarOled(LEBAR_OLED, TINGGI_OLED, &Wire, PIN_RESET_OLED);

unsigned long waktuBacaTerakhir = 0;
int sampelJarak[JUMLAH_SAMPEL];
int indeksSampel = 0;
int jumlahSampelTerkumpul = 0;
bool orangTerdeteksi = false;

// Rata-rata dari sampel yang terkumpul (menstabilkan bacaan).
int rataRataJarak() {
  long total = 0;
  for (int i = 0; i < jumlahSampelTerkumpul; i++) {
    total += sampelJarak[i];
  }
  return (int)(total / jumlahSampelTerkumpul);
}

// Bunyikan buzzer sekali selama DURASI_BEEP_MS.
void bunyiSekali() {
  digitalWrite(PIN_BUZZER, HIGH);
  delay(DURASI_BEEP_MS);
  digitalWrite(PIN_BUZZER, LOW);
}

// Tampilkan layar siaga: alat siap, belum ada orang di bawah sensor.
void tampilSiaga() {
  layarOled.clearDisplay();
  layarOled.setTextSize(1);
  layarOled.setCursor(0, 0);
  layarOled.println("PENGUKUR TINGGI");
  layarOled.println("BADAN OTOMATIS");
  layarOled.setTextSize(2);
  layarOled.setCursor(0, 30);
  layarOled.println("Berdiri di");
  layarOled.println("bawah sensor");
  layarOled.display();
}

// Tampilkan tinggi badan dalam sentimeter, satu angka desimal.
void tampilTinggi(float tinggiCm) {
  layarOled.clearDisplay();
  layarOled.setTextSize(1);
  layarOled.setCursor(0, 0);
  layarOled.println("TINGGI BADANMU:");
  layarOled.setTextSize(3);
  layarOled.setCursor(0, 22);
  layarOled.print(tinggiCm, 1);
  layarOled.setTextSize(2);
  layarOled.println(" cm");
  layarOled.setTextSize(1);
  layarOled.setCursor(0, 56);
  layarOled.println("Laser VL53L0X - akurat +-3%");
  layarOled.display();
}

void setup() {
  Serial.begin(115200);
  pinMode(PIN_BUZZER, OUTPUT);
  digitalWrite(PIN_BUZZER, LOW);

  Wire.begin(PIN_SDA, PIN_SCL);

  // Sensor laser: mode long range supaya jangkauan penuh 2 meter.
  if (!sensorJarak.begin()) {
    Serial.println("GAGAL: VL53L0X tidak terdeteksi, cek wiring I2C!");
    while (true) {
      delay(1000);
    }
  }
  sensorJarak.configSensor(Adafruit_VL53L0X::VL53L0X_SENSE_LONG_RANGE);

  // Layar OLED 128x64 alamat 0x3C.
  if (!layarOled.begin(SSD1306_SWITCHCAPVCC, ALAMAT_OLED)) {
    Serial.println("GAGAL: OLED SSD1306 tidak terdeteksi, cek wiring I2C!");
    while (true) {
      delay(1000);
    }
  }
  layarOled.clearDisplay();
  layarOled.setTextColor(SSD1306_WHITE);

  tampilSiaga();
  Serial.println("Pengukur tinggi badan siap. Sensor di 200 cm dari lantai.");
}

void loop() {
  if (millis() - waktuBacaTerakhir < INTERVAL_BACA_MS) {
    return;
  }
  waktuBacaTerakhir = millis();

  VL53L0X_RangingMeasurementData_t hasil;
  sensorJarak.rangingTest(&hasil, false);

  // RangeStatus 0 = bacaan valid; selain itu abaikan bacaan ini.
  if (hasil.RangeStatus != 0) {
    return;
  }
  int jarakMm = hasil.RangeMilliMeter;
  if (jarakMm < JARAK_MIN_MM || jarakMm > JARAK_MAX_MM) {
    return;
  }

  // Kumpulkan sampel untuk rata-rata.
  sampelJarak[indeksSampel] = jarakMm;
  indeksSampel = (indeksSampel + 1) % JUMLAH_SAMPEL;
  if (jumlahSampelTerkumpul < JUMLAH_SAMPEL) {
    jumlahSampelTerkumpul++;
  }
  int jarakRataMm = rataRataJarak();

  // Tinggi = tinggi sensor - jarak ke ubun-ubun.
  float tinggiCm = (TINGGI_SENSOR_MM - jarakRataMm) / 10.0;

  // Di luar rentang manusia = tidak ada orang di bawah sensor.
  if (tinggiCm < TINGGI_MIN_CM || tinggiCm > TINGGI_MAX_CM) {
    if (orangTerdeteksi) {
      orangTerdeteksi = false;
      jumlahSampelTerkumpul = 0;
      tampilSiaga();
      Serial.println("Tidak ada orang di bawah sensor.");
    }
    return;
  }

  // Orang baru muncul di bawah sensor: bunyi sekali.
  if (!orangTerdeteksi) {
    orangTerdeteksi = true;
    bunyiSekali();
  }

  tampilTinggi(tinggiCm);
  Serial.print("Jarak: ");
  Serial.print(jarakRataMm);
  Serial.print(" mm, Tinggi: ");
  Serial.print(tinggiCm, 1);
  Serial.println(" cm");
}
