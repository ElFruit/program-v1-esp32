# Analisis Reverse Engineering Program_v1 (ESP32)

Dokumen ini mencatat cara binary `Program_v1` dianalisis dan fungsi-fungsi sketch apa saja yang berhasil dibaca dari assembly-nya. Semua temuan berasal dari satu artefak hasil compile sketch sendiri; file binary-nya tidak disertakan di repository ini.

## Artefak yang dianalisis

- Format ELF: `elf32-xtensa-le` (ESP32 Dev Module, FQBN `esp32:esp32:esp32`, core `esp32:esp32` 3.3.12).
- SHA256 ELF: `77704DE8D5BE42B902FA4F1143C2892B2333FD8F80B6763A6423D2A9BC63D2BF`
- Nilai hash di atas adalah identitas artefak yang dianalisis. Apabila sketch di-compile ulang, alamat fungsi dapat bergeser dan tabel di dokumen ini tidak lagi berlaku persis.

## Metodologi

Analisis dilakukan dengan REA (versi 7.1.0, dijalankan sebagai `rea-agents@latest` via `npx`) pada jalur `inspect-with-objdump`, dengan executable objdump dari toolchain ESP32 yang sudah terpasang dipilih lewat environment variable `REA_OBJDUMP_COMMAND` yang menunjuk ke `xtensa-esp32-elf-objdump.exe`.

Operasi objdump yang dipakai lewat REA:

- `symbols` — membaca symbol table untuk menemukan alamat dan ukuran tiap fungsi sketch.
- `section_headers` — memetakan section ELF (`.flash.text` mulai di `400d0020`).
- `file_headers` — memastikan format `elf32-xtensa-le`, arsitektur `xtensa`, dan status unstripped.
- `disassemble --symbol <simbol>` — disassemble terarah satu fungsi per invokasi.

Jalur decompiler dalam (provider native seperti Ghidra) tidak dipakai: pada host Windows, batas Windows Ghidra P0 menolak ELF, sehingga analisis berhenti sampai level assembly objdump. Tidak ada fungsi core yang dibuka isinya; nama dan alamat target call-nya saja yang dicatat.

## Tabel fungsi sketch

Terjemahan nama mangled C++ (mis. `_Z13jalankanMotorii` menjadi `jalankanMotor(int,int)`) adalah inferensi dari pola nama-mangling C++ standar, bukan klaim yang tertulis di binary.

| Fungsi (terjemahan inferensi) | Simbol persis di binary | Alamat | Ukuran | Peran (inferensi berlabel) |
|---|---|---|---:|---|
| `setup()` | `_Z5setupv` | `400d17c0` | 125 byte (`0x7d`) | Inisialisasi saat start: serial, arah pin sensor dan motor, lalu satu pesan `println`. |
| `loop()` | `_Z4loopv` | `400d190c` | 214 byte (`0xd6`) | Loop utama: membaca tombol mode, menjalankan cabang perekaman atau cabang PID, dan berakhir dengan `delay` singkat. |
| `jalankanMotor(int,int)` | `_Z13jalankanMotorii` | `400d1888` | 62 byte (`0x3e`) | Menyetir pin motor: empat `digitalWrite` pola tetap, lalu dua `analogWrite` dengan nilai yang di-clamp ke rentang 0–255. |
| `algoritmaPID(int)` | `_Z12algoritmaPIDi` | `400d18c8` | 65 byte (`0x41`) | Menghitung koreksi PID dari posisi garis dan meneruskannya ke `jalankanMotor` sebagai pasangan base+output dan base−output. |
| `bacaPosisiGaris()` | `_Z15bacaPosisiGarisv` | `400d1840` | 71 byte (`0x47`) | Membaca tujuh sensor garis dan mengembalikan rata-rata terbobot posisi sensor yang aktif; bila tidak ada yang aktif, mengembalikan nilai `<errorTerakhir>`. |

## Ringkasan call sites per fungsi

### `setup` (`_Z5setupv`, `400d17c0`, 125 byte)

- Memanggil `HardwareSerial::begin` (simbol `_ZN14HardwareSerial5beginEmmaabmh` di `400d1c20`).
- Memanggil `__pinMode` (`400d2280`) di dalam loop atas array `<_ZL9pinSensor>` sampai penghitung mencapai 7, lalu dilanjutkan pinMode untuk pin-pin motor dan pin 21.
- Diakhiri satu panggilan `Print::println` (simbol `_ZN5Print7printlnEPKc` di `400d1f74`).

### `loop` (`_Z4loopv`, `400d190c`, 214 byte, ukuran `0xd6`)

- Memanggil `__digitalRead` untuk pin 21 (teranotasi di assembly; interpretasi tombol mode berasal dari sketch, berlabel inferensi di catatan analisis asalnya).
- Satu cabang berisi `delay` 400 (`0x190`), penulisan ke variabel `<modeRobot>`, penyimpanan entri ke `<pengalamanRobot>` melalui `<indeksAI>`/`<totalDataTrek>`, panggilan `jalankanMotor(0,0)`, `delay` 1000 (`0x3e8`), lalu `println`.
- Cabang lainnya memanggil `algoritmaPID` dan `bacaPosisiGaris`.
- Variabel global yang teranotasi objdump di fungsi ini: `<estimasiJarak>`, `<modeRobot>`, `<indeksAI>`, `<totalDataTrek>`, `<pengalamanRobot>`, `<Serial0>`.

### `jalankanMotor` (`_Z13jalankanMotorii`, `400d1888`, 62 byte, ukuran `0x3e`)

- Empat panggilan `__digitalWrite` (`400d2330`) dengan pola pin/nilai tetap: pin 0=nilai 1, pin 1=nilai 0, pin 2=nilai 1, pin 3=nilai 0.
- Kedua argumen di-clamp (minimum dengan 255, maksimum dengan 0) lalu diteruskan ke `analogWrite` (`400d2724`) untuk pin 4 dan pin 5.
- Tidak ada anotasi variabel global (`l32r`) di fungsi ini.

### `algoritmaPID` (`_Z12algoritmaPIDi`, `400d18c8`, 65 byte, ukuran `0x41`)

- Memanggil `bacaPosisiGaris` (`400d1840`) terlebih dahulu, lalu `jalankanMotor` (`400d1888`) di akhir.
- Memakai variabel `<errorTerakhir>` sebagai error sebelumnya dan menyimpannya kembali.
- Dua konstanta float dibangun dari bit-pattern `movi 0x417; slli 20` dan `movi 129; slli 23`, yang diinferensi sebagai 15.0 dan 4.0 — konsisten dengan konstanta PID yang tercatat pada tahap analisis sebelumnya (inferensi decoding IEEE-754).
- Perhitungan memakai `madd.s` dan `trunc.s`; keluaran motor dibentuk sebagai base+output dan base−output, dengan argumen base dari dua call site di `loop()` bernilai 100 dan 150.

### `bacaPosisiGaris` (`_Z15bacaPosisiGarisv`, `400d1840`, 71 byte, ukuran `0x47`)

- Memanggil `memcpy` (`40084d50`) untuk menyalin 28 byte bobot ke buffer stack.
- Loop tujuh sensor dari `<_ZL9pinSensor>` memakai `__digitalRead` (`400d2354`); hanya sensor bernilai == 1 yang bobotnya dijumlahkan.
- Bila penghitung sensor aktif nol, fungsi mengembalikan `<errorTerakhir>`; selain itu pengembalian adalah hasil bagi (`quos`) jumlah bobot terhadap hitungan, yaitu rata-rata terbobot.

## Keterbatasan

- Hasil analisis adalah assembly Xtensa dari objdump, **bukan** pseudocode dan bukan hasil decompile.
- Nama variabel (mis. `<errorTerakhir>`, `<_ZL9pinSensor>`) hanya terbaca karena ELF tidak di-strip; pada binary stripped anotasi nama tersebut tidak tersedia.
- ELF membawa informasi debug DWARF, tetapi dump DWARF lewat REA terpotong oleh batas output REA, sehingga line program per-fungsi tidak diekstrak pada analisis ini.
- Isi fungsi core yang dipanggil sketch (`__digitalWrite`, `analogWrite`, `__digitalRead`, `memcpy`, `delay`, `Serial.begin`, `Print::println`) tidak dibuka; hanya nama dan alamat call site-nya yang dicatat.
- URI/alamat simbol dan offset berlaku untuk satu artefak ELF dengan SHA256 di atas; build ulang dapat menggesernya.
- Node.js yang terpasang di mesin analisis memenuhi syarat REA yang tercatat pada tahap sebelumnya, tetapi analisis ini tidak bergantung pada Node selain untuk menjalankan CLI REA.
