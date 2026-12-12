# Program_v1 — Robot Line Follower ESP32

`Program_v1` adalah sketch Arduino untuk robot line follower berbasis ESP32: robot membaca tujuh sensor garis, menghitung kesalahan posisi, mengendalikan dua motor dengan kendali PID, dan menyediakan mode perekaman/pemutaran trek yang dipilih lewat tombol. Repository ini berisi source sketch, catatan analisis reverse engineering atas binary hasil compile-nya sendiri, dan binary hasil compile untuk keperluan flashing serta verifikasi.

## Isi rilis lengkap

| File | Keterangan |
|---|---|
| `Program_v1.ino` | Source sketch utama. |
| `docs/analisis-reverse-engineering.md` | Metodologi dan temuan analisis binary (assembly via REA + objdump), termasuk alamat dan call sites fungsi-fungsi sketch. |
| `firmware/app.bin` | Binary aplikasi hasil compile (untuk flashing, lihat bagian Flashing). |
| `firmware/bootloader.bin` | Binary bootloader hasil compile. |
| `firmware/partitions.bin` | Binary tabel partisi hasil compile. |
| `firmware/SHA256SUMS.txt` | Checksum SHA256 ketiga file binary rilis. |

Yang **sengaja tidak disertakan** dalam rilis lengkap ini:

- File `.elf` dan `.map` hasil compile — tidak disertakan karena ukurannya besar dan di dalamnya dapat terdapat path lokal dari mesin yang melakukan compile.
- File `merged.bin` — tidak disertakan karena redundan; ketiga file `.bin` terpisah (`app.bin`, `bootloader.bin`, `partitions.bin`) sudah cukup untuk flashing.

## Tujuan & batasan penggunaan

- Repository ini dibuat untuk **edukasi dan pembelajaran**: memahami cara kerja robot line follower berbasis ESP32 serta cara membaca dan mendokumentasikan binary hasil compile sendiri.
- Gunakan hanya untuk perangkat, firmware, dan hardware **milik sendiri** atau yang secara eksplisit pemiliknya memberi izin.
- Hormati hukum yang berlaku serta hak cipta dan lisensi pihak lain.
- **Tidak** untuk membobol atau melangkahi proteksi, lisensi, DRM, atau mekanisme akses lain, dan tidak untuk akses tanpa izin dalam bentuk apa pun.
- Analisis reverse engineering yang mendokumentasikan repository ini dibatasi pada binary hasil compile sendiri dari sketch ini.
- Repository ini disediakan **tanpa jaminan** dalam bentuk apa pun; penggunaan atas risiko sendiri.

## Keselamatan listrik & hardware

- Pin GPIO ESP32 bekerja pada logika **3.3V** dan **tidak tahan 5V**: jangan hubungkan sinyal 5V langsung ke GPIO.
- Gunakan catu daya motor yang terpisah dengan ground yang bersama, dan pastikan arus driver motor mencukupi untuk motor yang dipakai.
- Lepas USB dan sumber daya lain setiap kali mengubah wiring.
- Uji motor pertama kali dengan roda terangkat dari tanah.
- Selalu rujuk datasheet modul dan driver yang benar-benar dipakai. Bagian ini adalah panduan umum dan bukan pengganti datasheet.

## Prasyarat

- Arduino IDE 2.x **atau** `arduino-cli` yang sudah terpasang.
- Core ESP32 dari paket `esp32:esp32` (board target: ESP32 Dev Module).
- Board ESP32 dan perangkat pendukung robot (sensor garis, driver motor, tombol mode) sesuai skematik proyek.
- Untuk flashing dari binary rilis: `esptool` (`esptool.py`) yang sudah terpasang.

## Cara compile

Dari folder root repository ini, jalankan:

```bash
arduino-cli compile --fqbn esp32:esp32:esp32 --output-dir rea-out Program_v1.ino
```

Hasil compile akan ditulis ke folder `rea-out/` (folder ini masuk `.gitignore`).

Statistik hasil compile tercatat untuk binary rilis yang disertakan di repository ini (bukan klaim untuk setiap mesin):

```text
Sketch uses 280959 bytes (21%) of program storage space. Maximum is 1310720 bytes.
Global variables use 28744 bytes (8%) of dynamic memory, leaving 298936 bytes for local variables. Maximum is 327680 bytes.
```

## Flashing dari binary rilis

Rilis ini menyediakan ketiga file `.bin` secara terpisah (bukan `merged.bin`). Flashing dilakukan dengan esptool, misalnya:

```bash
esptool.py --chip esp32 --port <PORT> write_flash 0x1000 firmware/bootloader.bin 0x8000 firmware/partitions.bin 0x10000 firmware/app.bin
```

Ganti `<PORT>` dengan port perangkat milik sendiri yang benar (contoh: `COM3` di Windows atau `/dev/ttyUSB0` di Linux). Offset ketiga file adalah `0x1000` untuk bootloader, `0x8000` untuk tabel partisi, dan `0x10000` untuk aplikasi.

Peringatan:

- Hanya untuk board ESP32 Dev Module **milik sendiri** (atau atas izin pemiliknya).
- Pastikan port yang dipilih benar-benar board tujuan sebelum menjalankan perintah flashing.
- Jangan mencabut USB/kabel atau mematikan daya selama proses flashing berlangsung.

## Verifikasi checksum

Sebelum flashing, verifikasi integritas ketiga file binary terhadap daftar di `firmware/SHA256SUMS.txt`. Sebagai contoh, SHA256 `app.bin` pada rilis ini adalah:

```text
E58283148239E3E6E56CF2F148BDA6D3783352DE972F907EBCEB718B8FF71B31
```

Bandingkan nilai tersebut dengan baris `app.bin` di `firmware/SHA256SUMS.txt` (huruf besar/kecil tidak membedakan nilai hash). Lanjutkan hanya bila semua checksum cocok.

## Dokumentasi analisis

[docs/analisis-reverse-engineering.md](docs/analisis-reverse-engineering.md) — metodologi reverse engineering binary ini lewat REA + objdump, tabel fungsi sketch hasil disassembly, ringkasan call sites per fungsi, dan keterbatasan analisisnya.

## Struktur folder

```text
.
├── .gitignore
├── Program_v1.ino
├── README.md
├── docs/
│   └── analisis-reverse-engineering.md
└── firmware/
    ├── SHA256SUMS.txt
    ├── app.bin
    ├── bootloader.bin
    └── partitions.bin
```

## Lisensi

Repository ini saat ini **belum memiliki file LICENSE** dan belum ada lisensi yang dipilih oleh pemilik proyek. Seluruh hak cipta atas source sketch berada pada pemilik proyek sampai pemiliknya menambahkan lisensi secara eksplisit.
