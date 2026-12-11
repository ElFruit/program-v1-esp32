#include <Arduino.h>

// ==========================================
// 1. DEKLARASI PIN (Sesuai Skematik KiCad Anda)
// ==========================================
const int pinSensor[7] = {6, 7, 8, 9, 10, 18, 19}; // SENS1 sampai SENS7
const int pinPWMA = 4;
const int pinPWMB = 5;
const int pinAIN1 = 0;
const int pinAIN2 = 1;
const int pinBIN1 = 2;
const int pinBIN2 = 3;
const int pinButton = 21; // Tombol Mode AI

// ==========================================
// 2. STRUKTUR DATA AI / PENGALAMAN MEMORI
// ==========================================
struct MemoriTrek {
  long posisiJarak;
  int tipeTrek; // 0 = Lurus (Bisa Ngebut), 1 = Tikungan (Harus Rem)
};

const int MAX_MEMORI = 800; // Kapasitas titik perekaman jalan
MemoriTrek pengalamanRobot[MAX_MEMORI];
int indeksAI = 0;
int totalDataTrek = 0;

// ==========================================
// 3. VARIABEL FISIKA & KONTROL
// ==========================================
int modeRobot = 0;         // 0 = Lap 1 (Belajar), 1 = Lap 2 (Ngebut Pakai AI)
long estimasiJarak = 0;    // Pengganti jarak berbasis simulasi waktu/putaran roda
int errorTerakhir = 0;

// Konstanta PID (Silakan disesuaikan nilainya saat uji coba fisik nanti)
const float Kp = 4.0;
const float Kd = 15.0;

// ==========================================
// 4. FUNGSI UTAMA (SETUP & KONTROL)
// ==========================================
void setup() {
  Serial.begin(115200);
  
  // Setup input sensor garis
  for (int i = 0; i < 7; i++) {
    pinMode(pinSensor[i], INPUT);
  }
  
  // Setup output penggerak motor
  pinMode(pinPWMA, OUTPUT); pinMode(pinPWMB, OUTPUT);
  pinMode(pinAIN1, OUTPUT); pinMode(pinAIN2, OUTPUT);
  pinMode(pinBIN1, OUTPUT); pinMode(pinBIN2, OUTPUT);
  
  // Setup tombol pemicu kecerdasan buatan
  pinMode(pinButton, INPUT_PULLUP);
  
  Serial.println("Robot Ready. Memulai Lap 1: Mode Belajar...");
}

// Menghitung posisi koordinat garis (Konsep Fisika: Vektor Posisi Berbobot)
int bacaPosisiGaris() {
  int bobot[7] = {-3, -2, -1, 0, 1, 2, 3};
  int totalBobot = 0;
  int sensorAktif = 0;
  
  for (int i = 0; i < 7; i++) {
    // Asumsi sensor membaca HIGH (1) saat mengenai garis hitam lintasan
    if (digitalRead(pinSensor[i]) == HIGH) {
      totalBobot += bobot[i];
      sensorAktif++;
    }
  }
  
  if (sensorAktif == 0) return errorTerakhir; // Jika keluar garis, gunakan memori terakhir
  return totalBobot / sensorAktif;
}

void jalankanMotor(int speedKiri, int speedKanan) {
  // Set arah motor maju ke depan
  digitalWrite(pinAIN1, HIGH); digitalWrite(pinAIN2, LOW);
  digitalWrite(pinBIN1, HIGH); digitalWrite(pinBIN2, LOW);
  
  // Batasi nilai PWM ke rentang aman 0 - 255
  speedKiri = constrain(speedKiri, 0, 255);
  speedKanan = constrain(speedKanan, 0, 255);
  
  analogWrite(pinPWMA, speedKiri);
  analogWrite(pinPWMB, speedKanan);
}

void algoritmaPID(int speedDasar) {
  int posisi = bacaPosisiGaris();
  int error = posisi - 0; // 0 adalah titik ideal tepat di tengah garis
  
  int P = error;
  int D = error - errorTerakhir;
  int nilaiKoreksi = (Kp * P) + (Kd * D);
  errorTerakhir = error;
  
  int speedKiri = speedDasar + nilaiKoreksi;
  int speedKanan = speedDasar - nilaiKoreksi;
  
  jalankanMotor(speedKiri, speedKanan);
}

// ==========================================
// 5. LOOP UTAMA (LOGIKA MACHINE LEARNING)
// ==========================================
void loop() {
  // Mengukur estimasi jarak berdasarkan waktu berjalan robot
  estimasiJarak++;

  // Cek apakah tombol di sasis PCB ditekan untuk mengaktifkan Lap 2
  if (digitalRead(pinButton) == LOW) {
    delay(400); // Anti-getar tombol (Debounce)
    if (modeRobot == 0) {
      modeRobot = 1;
      totalDataTrek = indeksAI; // Mengunci jumlah memori yang terekam
      indeksAI = 0;             // Reset pembacaan memori dari indeks awal
      estimasiJarak = 0;        // Reset jarak untuk Lap 2
      jalankanMotor(0, 0);      // Berhenti sejenak sebelum ngebut
      delay(1000);
      Serial.println("=== MODE AI DIAKTIFKAN: ROBOT NGEBUT PAKAI PENGALAMAN ===");
    }
  }

  // JALANKAN STRATEGI BERDASARKAN MODE MACHINE LEARNING
  if (modeRobot == 0) {
    // ----------------------------------------------------
    // FASE LAP 1: BELAJAR & MEREKAM LINTASAN
    // ----------------------------------------------------
    int speedBelajar = 100; // Kecepatan lambat agar perekaman akurat
    algoritmaPID(speedBelajar);
    
    // Setiap berkala (misal 50 siklus), catat pengalaman medan jalan
    if (estimasiJarak % 50 == 0 && indeksAI < MAX_MEMORI) {
      int seberapaMelenceng = abs(bacaPosisiGaris());
      
      // Jika posisi dekat dengan 0 = Lurus (0), jika melenceng jauh = Tikungan (1)
      int kondisiJalan = (seberapaMelenceng <= 1) ? 0 : 1; 
      
      pengalamanRobot[indeksAI].posisiJarak = estimasiJarak;
      pengalamanRobot[indeksAI].tipeTrek = kondisiJalan;
      indeksAI++;
    }
  } 
  else if (modeRobot == 1) {
    // ----------------------------------------------------
    // FASE LAP 2: NGEBUT MAKSIMAL PAKAI MEMORI AI
    // ----------------------------------------------------
    int speedNgebut = 150; // Kecepatan standar lap 2
    
    // Robot mengintip ingatannya berdasarkan jarak tempuh saat ini
    if (indeksAI < totalDataTrek) {
      if (pengalamanRobot[indeksAI].tipeTrek == 0) {
        // PENGALAMAN MENGATAKAN: DEPAN LURUS BALAP! Naikkan Energi Kinetik!
        speedNgebut = 255; // Gas pol 100% kecepatan penuh
      } else {
        // PENGALAMAN MENGATAKAN: DEPAN ADA TIKUNGAN! Lakukan Kerja Pengereman!
        speedNgebut = 95;  // Rem dini secara otomatis sebelum sensor fisik mendeteksi
      }
      
      // Majukan indeks ingatan jika jarak robot melewati titik rekaman Lap 1
      if (estimasiJarak > pengalamanRobot[indeksAI].posisiJarak) {
        indeksAI++;
      }
    }
    
    algoritmaPID(speedNgebut);
  }
  
  delay(2); // Penjaga kestabilan siklus pemrosesan ESP32
}

