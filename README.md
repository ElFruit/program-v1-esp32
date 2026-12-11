# Program_v1 — Robot Line Follower ESP32

`Program_v1` adalah sketch Arduino untuk robot line follower berbasis ESP32: robot membaca tujuh sensor garis, menghitung kesalahan posisi, mengendalikan dua motor dengan kendali PID, dan menyediakan mode perekaman/pemutaran trek yang dipilih lewat tombol. Repository ini berisi source sketch beserta catatan analisis reverse engineering atas binary hasil compile-nya sendiri.

## Isi repository

- `Program_v1.ino` — source sketch utama.
- `docs/analisis-reverse-engineering.md` — metodologi dan temuan analisis binary (assembly via REA + objdump), termasuk alamat dan call sites fungsi-fungsi sketch.
- File binary hasil compile (`.elf`, `.bin`, `.map`) sengaja **tidak** disertakan; folder keluarannya diabaikan oleh `.gitignore`.

## Prasyarat

- Arduino IDE 2.x **atau** `arduino-cli` yang sudah terpasang.
- Core ESP32 dari paket `esp32:esp32` (board target: ESP32 Dev Module).
- Board ESP32 dan perangkat pendukung robot (sensor garis, driver motor, tombol mode) sesuai skematik proyek.

## Cara compile

Dari folder root repository ini, jalankan:

```bash
arduino-cli compile --fqbn esp32:esp32:esp32 --output-dir rea-out Program_v1.ino
```

Hasil compile akan ditulis ke folder `rea-out/` (folder ini masuk `.gitignore`).

Statistik hasil compile tercatat dari build yang menjadi dasar analisis di `docs/` (bukan klaim untuk setiap mesin):

```text
Sketch uses 280991 bytes (21%) of program storage space. Maximum is 1310720 bytes.
Global variables use 28744 bytes (8%) of dynamic memory, leaving 298936 bytes for local variables. Maximum is 327680 bytes.
```

## Struktur folder

```text
.
├── .gitignore
├── Program_v1.ino
└── docs/
    └── analisis-reverse-engineering.md
```

## Dokumentasi analisis

Metodologi, tabel fungsi hasil disassembly, ringkasan call sites, dan keterbatasannya ditulis di [docs/analisis-reverse-engineering.md](docs/analisis-reverse-engineering.md). Seluruh temuan di dokumen itu adalah assembly (bukan pseudocode/decompile), dan terjemahan nama simbol C++-nya berlabel inferensi.

## Lisensi

Repository ini saat ini **belum memiliki file LICENSE**. Seluruh hak cipta atas source sketch berada pada pemilik proyek sampai pemiliknya menambahkan lisensi secara eksplisit.
