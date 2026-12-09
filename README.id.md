<div align="right">

[English](README.md) · **Bahasa Indonesia**

</div>

# Pintu Pintar: kunci pintu pintar dengan autentikasi berlapis

[![ESP32](https://img.shields.io/badge/ESP32-E7352C?style=flat-square&logo=espressif&logoColor=white)](#tech-stack)
[![PlatformIO](https://img.shields.io/badge/PlatformIO-F5822A?style=flat-square&logo=platformio&logoColor=white)](#tech-stack)
[![MQTT](https://img.shields.io/badge/MQTT-660066?style=flat-square&logo=mqtt&logoColor=white)](#tech-stack)
[![FastAPI](https://img.shields.io/badge/FastAPI-009688?style=flat-square&logo=fastapi&logoColor=white)](#tech-stack)
[![Python](https://img.shields.io/badge/Python-3776AB?style=flat-square&logo=python&logoColor=white)](#tech-stack)
[![SQLite](https://img.shields.io/badge/SQLite-003B57?style=flat-square&logo=sqlite&logoColor=white)](#tech-stack)
[![Flutter](https://img.shields.io/badge/Flutter-02569B?style=flat-square&logo=flutter&logoColor=white)](#tech-stack)

Pintu Pintar membuka pintu dengan kartu RFID, sidik jari, atau aplikasi ponsel, dengan hak akses terjadwal dan catatan setiap kejadian. Panel pintu (ESP32 dengan pembaca RFID dan sensor sidik jari) memeriksa kredensial terhadap daftar akses yang tersimpan di perangkat, lalu menggerakkan solenoid. Keputusan dibuat di perangkat, sehingga pintu tetap bekerja saat jaringan atau internet mati. Perangkat terhubung ke gateway Raspberry Pi lewat MQTT untuk menyinkronkan daftar akses, mengirim log, dan menerima perintah buka dari aplikasi Flutter. Ini proyek skripsi IoT dan keamanan yang mencakup rangkaian, firmware, jaringan, dan aplikasi.

**Bentuk produk:** perangkat IoT (kunci pintu), gateway lokal, dan aplikasi ponsel, dengan paket dokumentasi skripsi lengkap.

## Daftar isi

- [Latar belakang](#latar-belakang)
- [Peran dan hak akses](#peran-dan-hak-akses)
- [Fitur](#fitur)
- [Manfaat](#manfaat)
- [Referensi desain](#referensi-desain)
- [Arsitektur](#arsitektur)
- [Tech stack](#tech-stack)
- [Model data](#model-data)
- [Alur utama](#alur-utama)
- [Keamanan dan keandalan](#keamanan-dan-keandalan)
- [Pengujian](#pengujian)
- [Fase pengembangan](#fase-pengembangan)
- [Penyesuaian](#penyesuaian)
- [Status](#status)
- [Memulai](#memulai)
- [Penulis](#penulis)

## Latar belakang

Kunci biasa tidak meninggalkan jejak siapa yang masuk dan kapan, dan kunci cadangan sulit dicabut dari orang yang tidak berhak lagi. Kos, kantor kecil, dan laboratorium butuh akses hanya pada jam tertentu, dan tamu tidak boleh tetap punya akses setelah pergi. Bagi mahasiswa, proyek "buka pintu dengan RFID" biasanya berhenti di satu relai tanpa pembahasan keamanan.

Kunci pintar menggabungkan elektronika, sistem tertanam, jaringan, kriptografi, dan aplikasi, dan punya pertanyaan penelitian yang jelas: seberapa andal, seberapa aman terhadap replay dan kloning kartu, dan apa yang terjadi saat listrik atau internet mati.

## Peran dan hak akses

Satu pemesan per instalasi, bukan multi-tenant: satu gedung, kos, atau kantor memiliki satu instalasi (yang boleh punya beberapa pintu). Peran adalah kontrol akses di dalam satu pemesan itu, ditegakkan di gateway dan diperiksa ulang oleh perangkat. Menyembunyikan tombol di aplikasi bukan kontrol akses.

| Peran | Siapa | Boleh | Tidak boleh |
| --- | --- | --- | --- |
| **Pemilik** | Pemilik gedung atau lab | Semuanya: pintu dan zona, tingkat autentikasi per zona, semua pengguna, jadwal, kredensial, kunci dan rotasi, mode aman, kebijakan buka jarak jauh, pembaruan firmware, log penuh, cadangan | Mengubah atau menghapus kejadian akses atau log audit; membuka pintu yang dinonaktifkan untuk buka jarak jauh |
| **Pengelola** | Orang tepercaya yang mengurus penghuni | Menambah dan menghapus penghuni dan tamu, mengatur jadwal mereka dalam batas pemilik, mendaftarkan dan mencabut kartu dan sidik jari, melihat log zonanya, menonaktifkan kredensial seketika | Mengubah kunci, mode aman, firmware, atau kebijakan zona, melihat zona yang tidak dikelola, menghapus entri log |
| **Penghuni** | Orang dengan akses tetap | Membuka pintu yang diizinkan dengan kartu, sidik jari, atau aplikasi, melihat log sendiri, melaporkan kartu hilang, mengundang tamu bila pemilik mengizinkan | Melihat log orang lain, mengubah jadwal sendiri, mendaftarkan kredensial untuk orang lain |
| **Tamu** | Pengunjung dengan akses terbatas waktu | Membuka pintu yang diizinkan dalam jendela waktu yang ditetapkan tuan rumah | Melihat log apa pun, mengundang orang lain, mempertahankan akses setelah waktu berakhir |

Perangkat memeriksa ulang setiap kredensial terhadap daftarnya sendiri, sehingga sesi aplikasi yang dicuri tidak dapat memberi lebih dari yang diizinkan peran. Aksi yang memengaruhi keamanan (perubahan kredensial, rotasi kunci, perubahan mode aman, buka jarak jauh, reset pabrik) ditulis ke log audit: siapa, apa, dan kapan.

## Fitur

**Autentikasi berlapis**
- Tiga tingkat: hanya kartu RFID (zona umum), kartu plus sidik jari (zona sensitif), dan aplikasi dengan biometrik ponsel. Tingkat ditetapkan per zona oleh pemilik.
- Kartu diterima hanya bila UID-nya terdaftar, tidak dicabut, dan sesuai jadwal. UID saja bukan rahasia dan dapat dikloning, sehingga challenge-response dipakai pada kartu yang mendukungnya, dan log menandai kartu mana yang hanya UID.
- Sidik jari dicocokkan di dalam sensor; templatnya tidak pernah keluar. Satu jari dapat didaftarkan untuk beberapa orang, tetapi pencocokan harus mengembalikan slot yang didaftarkan, yang dipetakan ke pengguna.
- Tiga kegagalan beruntun mengunci pembaca selama 60 detik, mengirim peringatan, dan dicatat; waktu kunci bertambah bila kegagalan berlanjut. Kredensial sah tidak melewati kunci yang sedang aktif.
- Umpan balik untuk orang di pintu: pola LED dan buzzer per hasil (terbuka, ditolak, di luar jadwal, terkunci, baterai lemah), agar tidak ada yang perlu menebak.

**Hak akses terjadwal**
- Aturan per pengguna: hari dalam seminggu, jam mulai dan akhir, dan tanggal berlaku; akses tamu kedaluwarsa otomatis dan tidak dapat diperpanjang oleh tamu.
- Aturan boleh melewati tengah malam (misalnya jendela shift malam), dan tanggal pengecualian (hari libur) dapat ditambahkan.
- Jadwal dievaluasi di perangkat memakai jam RTC, sehingga tetap berlaku saat jaringan mati. Jam disinkronkan dari gateway bila memungkinkan, dan jam yang melenceng melewati batas memicu peringatan; bila RTC kehilangan daya, aturan berbasis waktu gagal tertutup (ditolak) sementara aturan selalu-boleh tetap bekerja.
- Pencabutan sampai ke perangkat dalam 5 detik saat online. Saat offline berlaku pada sinkronisasi berikutnya, dan batas seberapa lama daftar boleh basi menentukan apa yang dilakukan perangkat setelah batas itu (tetap bekerja dengan peringatan, atau menolak kredensial non-pemilik) sesuai pilihan pemilik.

**Log akses dan pemantauan**
- Setiap kejadian (terbuka, ditolak, pintu terbuka terlalu lama, pintu dipaksa, sabotase, kejadian daya, perintah jarak jauh) dicatat dengan cap waktu, sumber kredensial, dan hasil.
- Log disimpan di perangkat dalam buffer cincin dan disinkronkan ke gateway dengan nomor urut, sehingga celah terdeteksi; tidak dapat diubah dari aplikasi. Gateway menyimpannya per pintu dan menyediakan filter per pengguna, pintu, dan hasil serta ekspor CSV.
- Sensor magnet mendeteksi pintu yang dibiarkan terbuka melebihi batas waktu dan pintu yang terbuka tanpa kredensial sah (dipaksa); keduanya memicu peringatan ke pemilik dan pengelola.
- Tampilan penghuni hanya memuat kejadiannya sendiri; tampilan "siapa yang ada di dalam" tidak disediakan, karena pelacakan kehadiran bukan tujuan produk.

**Buka jarak jauh**
- Perintah buka dari aplikasi memerlukan konfirmasi biometrik ponsel dan dibatasi 15 detik; perangkat menolak perintah yang kedaluwarsa.
- Setiap perintah membawa nomor urut sekali pakai dan ditandatangani, untuk mencegah replay; perangkat mengingat nomor terakhir yang diterima, dan nomor yang mundur ditolak dan dicatat.
- Pemilik dapat menonaktifkan buka jarak jauh per pintu, dan pintu di zona sensitif dapat mewajibkan faktor kedua bahkan untuk aplikasi.
- Perintah jarak jauh dikonfirmasi ke aplikasi hanya setelah perangkat melaporkan solenoid benar-benar bergerak, bukan saat pesan dikirim.

**Keamanan saat gangguan**
- Listrik padam: baterai cadangan menjaga perangkat dan solenoid tetap hidup. Pada baterai kritis, pintu masuk mode aman yang ditetapkan, dapat dipilih per pintu: tetap terkunci (dengan kunci mekanis darurat), atau terbuka bila itu jalur evakuasi. Jalur evakuasi tidak pernah bergantung pada jaringan.
- Jaringan putus: perangkat tetap memverifikasi dari daftar lokal dan terus mencatat; gateway menampilkan pintu sebagai offline setelah detak jantung terlewat.
- Watchdog mengatur ulang perangkat yang hang, dan reset di tengah penulisan daftar akses meninggalkan daftar valid sebelumnya (daftar baru ditulis ke slot kedua dan baru dialihkan setelah checksum lulus).
- Reset pabrik hanya lewat tombol fisik di sisi dalam, dengan waktu tahan, dan dicatat saat perangkat berikutnya terhubung.
- Lama aktif solenoid dibatasi agar tidak terbakar, dan relai diturunkan ke rendah saat boot sebelum hal lain.

**Manajemen kunci**
- Rotasi kunci komunikasi terjadwal dan manual; perangkat menerima kunci baru lewat kanal terenkripsi dan mengonfirmasi sebelum kunci lama dicabut, sehingga rotasi yang gagal tidak mengunci perangkat.
- Tiap perangkat punya sertifikat sendiri; perangkat yang hilang atau dicuri dapat dicabut sertifikatnya di gateway.
- Kartu hilang dicabut sekali di aplikasi, berlaku di semua pintu; pencabutan juga disimpan sebagai daftar di tiap perangkat sampai sinkronisasi berikutnya mengonfirmasinya.
- Pembaruan firmware bertanda tangan; perangkat menolak citra tak bertanda tangan atau lebih lama, dan menyimpan citra sebelumnya untuk dipulihkan setelah boot gagal.

**Gateway dan aplikasi**
- Gateway menjalankan Mosquitto dan layanan FastAPI di Raspberry Pi; menyimpan daftar akses induk, mendorong perubahan ke perangkat, mengumpulkan log, dan membuka API untuk aplikasi.
- Aplikasi Flutter menampilkan daftar pintu dengan status (terkunci, terbuka, offline, baterai lemah), masuk hari ini, peringatan, pengelola pengguna dan kredensial untuk pengelola, dan tombol buka jarak jauh dengan konfirmasi biometrik.
- Notifikasi push (lewat adaptor opsional) untuk pintu dipaksa, pintu terbuka, baterai lemah, dan penguncian; saat adaptor mati, peringatan tetap muncul di aplikasi.

**Paket dokumentasi skripsi:** skema rangkaian dan daftar komponen, model ancaman (replay, kloning kartu, pemaksaan fisik, serangan daya), uji latensi buka dan keberhasilan baca, uji kehilangan daya, dan kasus uji beserta hasilnya.

## Manfaat

**Untuk mahasiswa (penulis skripsi):** proyek IoT lengkap dengan pembahasan keamanan nyata yang dapat didemonstrasikan langsung saat sidang.

**Untuk pengguna akhir:** akses tanpa kunci fisik, dapat dicabut seketika, dengan jejak masuk yang jelas, dan pintu yang tetap berperilaku aman saat listrik atau internet mati.

## Referensi desain

Mengikuti `../../refrensi-design/mobile/mobile-crypto-wallet-faceid-home.png`, dipilih karena alurnya tentang keamanan akun di ponsel. Isi gambar dan yang dipinjam: layar putih monokrom dengan ilustrasi garis hitam; layar "Choose a faster way to log in" dengan tombol pil hitam besar (Face ID) dan tombol abu-abu di bawahnya (buat PIN) untuk alur aktivasi biometrik; layar Home dengan kartu horizontal bergaya "Top movers" berisi grafik mini dan lencana hijau dan merah (di sini dipakai untuk status pintu dan masuk hari ini); baris dengan panah untuk memilih pintu; dan ikon lonceng di kanan atas untuk peringatan. Merah hanya untuk penolakan atau pintu dipaksa.

## Arsitektur

```mermaid
flowchart LR
    A["Kartu / sidik jari"] --> B["ESP32<br/>daftar akses + jadwal + RTC"] --> C["Solenoid"]
    B -- "MQTT / TLS" --> D["Gateway Raspberry Pi<br/>Mosquitto + FastAPI + SQLite"]
    D <--> E["Aplikasi Flutter"]
    D -. "adaptor opsional" .-> F["Push (FCM)"] -.-> E
```

## Tech stack

Perangkat berada di pintu dengan listrik rumah dan baterai cadangan, Wi-Fi lokal yang kadang putus, dan pengguna yang membuka pintu dengan tangan penuh, sehingga latensi harus rendah. Keputusan buka dibuat di perangkat, bukan di cloud.

| Lapisan | Teknologi | Alasan |
| --- | --- | --- |
| Perangkat | ESP32 dengan pembaca RFID RC522 atau PN532, sensor sidik jari optik, solenoid lewat relai/MOSFET, sensor magnet, dan modul RTC | Verifikasi lokal tanpa internet; Wi-Fi bawaan untuk sinkronisasi. |
| Firmware | C++ dengan PlatformIO (framework Arduino di ESP32) dan tugas FreeRTOS | Tugas baca, jaringan, dan aktuator terpisah, penyimpanan terenkripsi, dan logika murni yang dapat diuji unit di komputer. |
| Gateway | Raspberry Pi dengan Mosquitto | Perantara lokal sehingga pintu tetap sinkron bahkan saat internet mati. |
| Protokol | MQTT lewat TLS dengan sertifikat per perangkat | Ringan, dua arah, dan mendukung kredensial per perangkat. |
| Layanan | Python (FastAPI) dengan SQLite, satu database per pemesan | Beban kecil; satu berkas cukup. Bukan multi-tenant. |
| Aplikasi ponsel | Flutter dengan biometrik lokal | Satu basis kode untuk Android dan iOS; akses ke sensor biometrik. |
| Notifikasi | Push FCM lewat adaptor | Peringatan pintu dipaksa; dapat dimatikan lewat konfigurasi. |
| Mutu | Tes Unity (PlatformIO), pytest, ruff, flutter analyze, flutter test | Logika aturan akses diuji tanpa perangkat keras. |

## Model data

Door, Zone, Device, User, Credential (kartu, sidik jari, ponsel), AccessRule, Schedule, ExclusionDate, RemoteCommand, AccessEvent, Alert, CommunicationKey, DeviceCertificate, FirmwareVersion, SyncState, AuditLog.

## Alur utama

- **Buka lokal:** baca kredensial, periksa daftar lokal, periksa pencabutan, periksa jadwal, (faktor kedua untuk zona sensitif), gerakkan solenoid selama waktu yang diizinkan, catat kejadian, sinkronkan.
- **Buka jarak jauh:** `diminta`, biometrik ponsel, perintah bertanda tangan dan berurutan, diverifikasi perangkat (tanda tangan, kedaluwarsa, urutan), `dijalankan` atau `ditolak` (kedaluwarsa, nomor berulang), `terkonfirmasi` setelah solenoid melapor.
- **Kredensial:** `terdaftar`, `aktif`, lalu `kedaluwarsa` atau `dicabut`; kredensial yang dicabut didorong ke setiap pintu dan disimpan sebagai entri tolak sampai terkonfirmasi.
- **Sinkronisasi daftar:** gateway mengirim daftar berversi, perangkat menulisnya ke slot cadangan, memeriksa checksum, mengalihkan slot, dan mengakui; bila gagal, daftar lama tetap.
- **Penguncian:** tiga kegagalan, 60 detik terkunci, peringatan terkirim, kunci lebih lama bila berulang.
- **Daya:** listrik, baterai, baterai kritis, lalu mode aman yang dikonfigurasi; perpindahan dicatat.
- **Rotasi kunci:** gateway mengirim kunci baru lewat kanal saat ini, perangkat mengonfirmasi, kunci lama dicabut, dan konfirmasi yang tidak datang mempertahankan kunci lama.

## Keamanan dan keandalan

- Keselamatan perangkat: lama aktif solenoid dibatasi agar tidak terbakar; mode aman pada baterai kritis, dan jalur evakuasi tidak pernah bergantung pada jaringan.
- Rahasia kredensial disimpan terenkripsi di flash perangkat; sidik jari tidak pernah keluar dari sensor.
- Perintah ditandatangani, berurutan, dan dibatasi waktu; sertifikat per perangkat dapat dicabut.
- Perangkat memeriksa ulang semuanya secara lokal; gateway dan aplikasi hanya dapat menambah atau menghapus entri daftar, tidak pernah melewatinya.
- Log tidak dapat diubah dari aplikasi dan bernomor sehingga celah terlihat; cadangan harian database gateway.
- Pembaruan firmware bertanda tangan, dengan pemulihan bila boot gagal.
- Data pribadi dibatasi pada yang dibutuhkan akses (nama atau alias dan id kredensial); tanpa kamera, lokasi, atau pelacakan kehadiran.

## Pengujian

- Tes perangkat: latensi dari kartu ke pintu terbuka, keberhasilan baca pada 100 percobaan per jenis kredensial, perilaku saat daya turun dan baterai habis, saat Wi-Fi putus, dan saat reset mendadak di tengah penulisan daftar.
- Tes keamanan: replay perintah buka, perintah dengan nomor urut mundur, kartu terdaftar yang dicabut lalu dicoba, jadwal di luar jam, UID kloning terhadap kartu challenge-response, dan pembaca terkunci setelah tiga kegagalan.
- Tes logika yang berjalan di komputer tanpa perangkat keras (jendela melewati tengah malam, tanggal pengecualian, RTC yang kehilangan daya).
- Tes gateway: protokol sinkronisasi, batch log ganda atau tidak berurutan, detak jantung terlewat, dan hak akses per peran.
- Tes aplikasi: perintah kedaluwarsa ditolak, alur offline, dan kegagalan biometrik.
- Tes pemulihan cadangan database gateway.

## Fase pengembangan

1. Satu pembaca RFID membuka solenoid dengan daftar lokal.
2. Jadwal, RTC, sidik jari, dan log akses.
3. Gateway MQTT, aplikasi ponsel, dan buka jarak jauh dengan konfirmasi.
4. Keamanan daya dan jaringan, rotasi kunci, dan pengujian keamanan.

## Penyesuaian

Jumlah pintu dan zona, jadwal akses, tingkat autentikasi per zona, durasi buka, mode aman saat listrik padam, batas kebasian daftar offline, kebijakan buka jarak jauh, dan penerima notifikasi, lewat konfigurasi.

## Status

Kerangka proyek terpasang: proyek firmware PlatformIO (`firmware/`), layanan gateway FastAPI (`gateway/`), dan aplikasi Flutter (`app/`). Gateway dan aplikasi punya tes awal yang lulus dan CI, dan firmware punya fungsi jendela-akses kecil dengan tes unit yang berjalan di komputer. Fitur belum diimplementasikan.

Belum terverifikasi: firmware ESP32 **belum dikompilasi** (toolchain ESP32 tidak terpasang di lingkungan yang menyiapkan kerangka ini), belum ada yang berjalan di perangkat keras nyata, Mosquitto belum dipasang, dan aplikasi Flutter belum dibangun atau dijalankan di ponsel maupun emulator.

## Memulai

### Prasyarat

- Python 3.12+ dan [uv](https://docs.astral.sh/uv/)
- Flutter 3.44+ (Dart 3.12+)
- [PlatformIO Core](https://platformio.org/install/cli) untuk firmware
- Papan ESP32, Raspberry Pi, dan Mosquitto dibutuhkan nanti, bukan untuk kerangka

### 1. Gateway (API)

```bash
cd gateway
uv venv .venv
VIRTUAL_ENV=.venv uv sync --active
cp .env.example .env
.venv/bin/uvicorn pintu_gateway.main:app --reload     # http://127.0.0.1:8000  (cek kesehatan: /health)
```

### 2. Aplikasi

```bash
cd app
flutter pub get
flutter run                                            # butuh emulator atau perangkat
```

### 3. Firmware

```bash
cd firmware
pio test -e native          # tes logika di komputer, tanpa perangkat keras
pio run -e esp32dev         # kompilasi untuk ESP32 (mengunduh toolchain; belum dijalankan)
```

### Tes

```bash
cd gateway && .venv/bin/ruff check . && .venv/bin/pytest
cd app && flutter analyze && flutter test
cd firmware && pio test -e native
```

### Penerapan

Jalankan gateway di Raspberry Pi dengan Mosquitto dan flash firmware dengan PlatformIO. Kontainerisasi, bila diinginkan, dibuat manual di VPS dan bukan bagian repositori ini.

## Penulis

**Rizky Eka Haryadi**  
[GitHub](https://github.com/Rizky28eka) · [LinkedIn](https://www.linkedin.com/in/rizky28eka/) · [Portfolio](https://heyeka.io)
