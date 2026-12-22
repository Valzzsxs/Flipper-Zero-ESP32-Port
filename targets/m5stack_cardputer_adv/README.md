# Flipper UI untuk M5Stack Cardputer ADV

Profil ini menjalankan desktop lokal pada **Cardputer ADV (ESP32-S3FN8, flash 8 MB)**. Gunakan board ADV dengan pengontrol keyboard TCA8418. Cardputer generasi pertama memakai rangkaian keyboard berbeda.

Build ini memakai Canvas, View, Submenu, ikon, dan font dari repo. Revisi R2 menambahkan driver ST7789 khusus ADV dengan transfer SPI sinkron pada 20 MHz. Desktop memakai RAM internal dan dapat dibuka tanpa microSD. Aplikasi yang tersedia meliputi penjelajah berkas, catatan sementara, stopwatch, pengaturan kecerahan, dan informasi perangkat. Profil ini tidak memuat seluruh aplikasi firmware utama, FAP, jaringan, radio eksternal, audio, atau OTA.

## Pemeriksaan layar R2

Saat menyala, GPIO38 langsung mengaktifkan lampu latar. Pengaturan PWM baru dimulai setelah kecerahan diubah dari 100%. Panel menampilkan empat garis lebar merah, hijau, biru dan putih selama sekitar 1,2 detik, lalu beranda Flipper. Pemeriksaan ini tidak memerlukan kartu SD atau keyboard.

| Gejala | Langkah pemeriksaan |
|---|---|
| Gelap total | Cabut USB, matikan sakelar 5 detik, lalu hidupkan tanpa menekan G0. Cek log USB dan pastikan perangkat memulai aplikasi R2. |
| Lampu menyala, pola warna tidak tampak | Lihat tahap terakhir ADV2 di log. Pengiriman SPI yang berhasil tidak memastikan panel menampilkan gambar. |
| Dua kedipan berulang | Driver melaporkan galat LCD. Cari kode kesalahan pada log USB. |
| Pola warna berulang dari awal | Periksa apakah perangkat berulang kali melakukan reset. |
| Pola warna lalu layar oranye polos | Catat apakah log mencapai tahap 4 atau 5 untuk mengetahui status inisialisasi menu. |
| Pesan keyboard tidak siap | Layar berhasil menampilkan antarmuka. Firmware mencoba ulang koneksi ke keyboard. |

Buka monitor serial USB pada 115200 baud. Tekan RST tanpa menahan G0 dan buka kembali port jika perangkat tersambung ulang. Tahap ADV2 menandai lampu latar (1), SPI (2), pengiriman pola warna (3), persiapan Canvas (4), pengiriman beranda (5), dan status keyboard (6). Saat aplikasi berjalan, status dicetak setiap lima detik. Nilai GPIO38=HIGH menandakan pin terbaca tinggi, tetapi tidak mengukur cahaya panel. Setelah kecerahan disetel, nilai berubah menjadi PWM. Salin baris terakhir, termasuk pesan galat atau penyebab reset. Jangan hapus flash untuk pengujian ini.

## Pilih satu cara pemasangan

Buka [riwayat build Cardputer ADV](https://github.com/Valzzsxs/Flipper-Zero-ESP32-Port/actions?query=branch%3Acardputer-adv-ui-test). Pilih proses **Cardputer ADV UI** yang berhasil. Unduh artefak **Cardputer-ADV-R2** dan ekstrak ZIP.

| Berkas | Tujuan |
|---|---|
| `Cardputer-ADV-R2-App.bin` | Instal dari menu SD pada M5Launcher yang sudah ada |
| `Cardputer-ADV-R2-USB.bin` | Flash penuh melalui USB pada offset `0x0` |

### Jika sudah menggunakan M5Launcher

Salin berkas **App** ke microSD FAT32. Pilih **SD → Cardputer-ADV-R2-App.bin → Install** di Launcher. Ikuti konfirmasi untuk partisi aplikasi di perangkat. Jangan tulis BIN App ke offset 0x0 karena berkas ini hanya berisi aplikasi. Lihat [panduan Launcher](https://github.com/bmorcelli/Launcher/wiki/Obtaining-binaries-to-launch).

### Flash penuh melalui USB

1. Cadangkan firmware dan data internal yang ingin dipertahankan. BIN gabungan akan menimpa bootloader, tabel partisi, dan aplikasi yang sedang terpasang.
2. Matikan sakelar daya, tahan tombol **G0**, sambungkan kabel USB-C data ke PC, lalu lepas G0. Lihat [panduan download mode M5Stack](https://docs.m5stack.com/en/core/Cardputer-Adv).
3. Pada alat flash ESP32-S3, pilih **Cardputer-ADV-R2-USB.bin** sebagai satu berkas di offset **0x0**. Gunakan 460800 baud atau turunkan ke 115200 jika koneksi tidak stabil. Tunggu sampai verifikasi selesai, lalu tekan Reset atau nyalakan ulang perangkat.
4. Saat logo dan menu tampil, tekan Enter. Coba navigasi dan kembali ke halaman awal sebelum memasukkan microSD FAT32. Kartu tidak memerlukan paket aset tambahan.

## Kontrol

| Tombol | Fungsi |
|---|---|
| Enter | Buka menu, pilih item, atau mulai dan jeda stopwatch |
| Titik koma dan titik | Naik dan turun |
| Koma dan garis miring | Kiri dan kanan |
| Esc di kiri atas | Kembali ke layar sebelumnya |
| Del | Kembali saat navigasi, hapus satu karakter saat menulis |
| Aa + tombol | Huruf kapital atau simbol |
| Kanan di halaman awal | Langsung ke catatan |
| Bawah di halaman awal | Langsung ke microSD |

**Catatan RAM** menyimpan hingga 80 karakter ASCII selama perangkat menyala. Tanda baca dapat diketik langsung. Enter atau Esc kembali ke menu. Isi catatan dan pengaturan kecerahan hilang saat perangkat di-reset.

**Berkas microSD** menampilkan empat nama setiap halaman. Enter membuka folder atau pratinjau 80 byte per halaman. Tombol arah berpindah halaman. Byte nonteks tampil sebagai titik. Aplikasi hanya membaca dan tidak memformat kartu. Kembali sampai menu utama sebelum melepas kartu.

**Stopwatch** tetap menghitung saat membuka menu lain. Jeda dengan Enter, lalu tekan kiri untuk mengatur ulang. **Kecerahan** dapat diatur 10–100% dengan kiri dan kanan.

## Build dari source

Gunakan terminal ESP-IDF **v5.4.1** yang sudah diaktifkan dan jalankan dari root repo pada branch ini. Proyek ESP-IDF ada di direktori target khusus dan memakai konfigurasi sendiri.

```sh
cd targets/m5stack_cardputer_adv
idf.py build
idf.py merge-bin
python verify_image.py
```

Kedua BIN berada di direktori `build/`. Verifikator memeriksa chip, kapasitas, posisi partisi, dan isi segmen terhadap keluaran build. SHA-256 tersedia di `build/SHA256SUMS`. Untuk memasang langsung dari terminal ESP-IDF di Windows, sesuaikan COM5 dengan port perangkat dan jalankan `idf.py -p COM5 flash monitor` dari direktori yang sama.

## Detail pengujian

- Jalankan `bash tests/run.sh` dari direktori ini di Linux dengan GCC. Pengujian mencakup 56 posisi tombol, kombinasi tombol, penekanan berulang, perpindahan mode, pembatalan input, dan penelusuran direktori pada data contoh.
- Layar memakai SPI2 tanpa MISO. microSD memakai SPI3 dengan CS 12, MOSI 14, SCK 40 dan MISO 39. Keyboard memakai I²C GPIO8/GPIO9, alamat 0x34 dan matriks listrik 7 × 8. Rujukan perangkat ada di [M5Stack](https://docs.m5stack.com/en/core/Cardputer-Adv), [driver keyboard M5Cardputer](https://github.com/m5stack/M5Cardputer/blob/master/src/utility/Keyboard/KeyboardReader/TCA8418.cpp), dan [datasheet TI](https://www.ti.com/lit/ds/symlink/tca8418.pdf).
- Uji fisik perlu memastikan posisi gambar, respons Enter/Esc dan 4 arah, pembacaan FAT32, serta kestabilan setelah reset. Jika keyboard gagal merespons, firmware mencoba inisialisasi ulang dan menampilkan status di layar.
