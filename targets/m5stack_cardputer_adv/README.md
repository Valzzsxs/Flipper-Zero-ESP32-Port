# Flipper UI untuk M5Stack Cardputer ADV

Profil ini menjalankan desktop lokal pada **Cardputer ADV (ESP32-S3FN8, flash 8 MB)**. Gunakan board ADV dengan pengontrol keyboard TCA8418. Cardputer generasi pertama memakai rangkaian keyboard berbeda.

Build ini memakai Canvas, View, Submenu, ikon, dan font dari repo. R3 memakai profil Cardputer ADV dari [M5GFX 0.3.1](https://github.com/m5stack/M5GFX/tree/504242a08f9f0518455596316cd83e92c66aeb10) untuk panel ST7789V2. Desktop memakai RAM internal dan dapat dibuka tanpa microSD. Aplikasi yang tersedia meliputi penjelajah berkas, catatan sementara, stopwatch, pengaturan kecerahan, dan informasi perangkat. Profil ini tidak memuat seluruh aplikasi firmware utama, FAP, jaringan, radio eksternal, audio, atau OTA.

## Pemeriksaan layar R3

Lepaskan microSD selama pemeriksaan awal. Setelah reset, cari tulisan **CARDPUTER ADV  R3** dan empat bidang merah, hijau, biru dan putih selama sekitar 1,8 detik. Sesudah itu muncul beranda oranye. Tekan Enter untuk membuka menu. Layar diuji sebelum keyboard dihubungkan.

Buka monitor serial USB pada 115200 baud. Tekan RST tanpa menahan G0, lalu buka kembali port jika USB tersambung ulang. Baris `ADV3: running` muncul setiap lima detik dan menyimpan hasil tes saat boot.

| Bagian log | Arti |
|---|---|
| `LCD` | Tiga byte mentah hasil perintah baca ID 0x04. Ini bukan kode galat. |
| `bars=4/4` | Keempat sampel warna yang dibaca dari memori LCD cocok dengan pola uji. |
| `home=2/2` | Dua sampel pada beranda cocok dengan warna latar dan tinta. |
| `SPI=10MHz` | Firmware mengulang tes pada frekuensi lebih rendah karena satu atau beberapa sampel awal tidak cocok. |
| `screen=0` atau `screen=1` | Beranda atau menu saat ini. Tekan Enter pada beranda dan periksa perubahan pada baris berikutnya. |
| `GPIO38=HIGH` atau `PWM` | Pin terbaca tinggi atau pengguna pernah mengubah tingkat kecerahan. |

Baca balik tidak mengukur cahaya dari layar. Jika seluruh sampel berwarna sama atau nilainya tidak cocok, jalur baca juga bisa menjadi penyebabnya. Firmware tetap mengirim beranda. Jika layar kosong, catat satu baris lengkap `ADV3: running` dan sebutkan apakah pola warna sempat terlihat. Jika lampu berkedip dua kali berulang, cari pesan galat LCD. Bila perlu, bandingkan dengan firmware bawaan Cardputer ADV yang sebelumnya berfungsi setelah membuat cadangan. Tidak perlu menghapus seluruh flash untuk tes R3.

## Pilih satu cara pemasangan

Buka [riwayat build Cardputer ADV](https://github.com/Valzzsxs/Flipper-Zero-ESP32-Port/actions?query=branch%3Acardputer-adv-ui-test). Pilih proses **Cardputer ADV UI** yang berhasil. Unduh artefak **Cardputer-ADV-R3** dan ekstrak ZIP.

| Berkas | Tujuan |
|---|---|
| `Cardputer-ADV-R3-App.bin` | Instal dari menu SD pada M5Launcher yang sudah ada |
| `Cardputer-ADV-R3-USB.bin` | Flash penuh melalui USB pada offset `0x0` |

### Jika sudah menggunakan M5Launcher

Salin berkas **App** ke microSD FAT32. Pilih **SD → Cardputer-ADV-R3-App.bin → Install** di Launcher. Ikuti konfirmasi untuk partisi aplikasi di perangkat. Jangan tulis BIN App ke offset 0x0 karena berkas ini hanya berisi aplikasi. Lihat [panduan Launcher](https://github.com/bmorcelli/Launcher/wiki/Obtaining-binaries-to-launch).

### Flash penuh melalui USB

1. Cadangkan firmware dan data internal yang ingin dipertahankan. BIN gabungan akan menimpa bootloader, tabel partisi, dan aplikasi yang sedang terpasang.
2. Matikan sakelar daya, tahan tombol **G0**, sambungkan kabel USB-C data ke PC, lalu lepas G0. Lihat [panduan download mode M5Stack](https://docs.m5stack.com/en/core/Cardputer-Adv).
3. Pada alat flash ESP32-S3, pilih **Cardputer-ADV-R3-USB.bin** sebagai satu berkas di offset **0x0**. Gunakan 460800 baud atau turunkan ke 115200 jika koneksi tidak stabil. Tunggu sampai verifikasi selesai, lalu tekan Reset atau nyalakan ulang perangkat.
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

Build pertama memerlukan akses GitHub agar IDF Component Manager dapat mengambil revisi M5GFX yang dikunci di `main/idf_component.yml`. Gunakan terminal ESP-IDF **v5.4.1** yang sudah diaktifkan dan jalankan dari root repo pada branch ini. Proyek ESP-IDF ada di direktori target khusus dan memakai konfigurasi sendiri.

```sh
cd targets/m5stack_cardputer_adv
idf.py build
idf.py merge-bin
python verify_image.py
```

Kedua BIN berada di direktori `build/`. Verifikator memeriksa chip, kapasitas, posisi partisi, dan isi segmen terhadap keluaran build. SHA-256 tersedia di `build/SHA256SUMS`. Untuk memasang langsung dari terminal ESP-IDF di Windows, sesuaikan COM5 dengan port perangkat dan jalankan `idf.py -p COM5 flash monitor` dari direktori yang sama.

## Detail pengujian

- Jalankan `bash tests/run.sh` dari direktori ini di Linux dengan GCC. Pengujian mencakup 56 posisi tombol, kombinasi tombol, penekanan berulang, perpindahan mode, pembatalan input, dan penelusuran direktori pada data contoh.
- M5GFX mengatur LCD di SPI3 dengan satu jalur data dua arah (GPIO35). microSD memakai SPI2 dengan CS 12, MOSI 14, SCK 40 dan MISO 39. Keyboard memakai I²C GPIO8/GPIO9, alamat 0x34 dan matriks listrik 7 × 8. Rujukan perangkat ada di [M5Stack](https://docs.m5stack.com/en/core/Cardputer-Adv), [driver keyboard M5Cardputer](https://github.com/m5stack/M5Cardputer/blob/master/src/utility/Keyboard/KeyboardReader/TCA8418.cpp), dan [datasheet TI](https://www.ti.com/lit/ds/symlink/tca8418.pdf).
- Uji fisik perlu memastikan posisi gambar, respons Enter/Esc dan 4 arah, pembacaan FAT32, serta kestabilan setelah reset. Jika keyboard gagal merespons, firmware mencoba inisialisasi ulang dan menampilkan status di layar.
