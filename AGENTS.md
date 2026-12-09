# AGENTS.md: Pintu Pintar

Ikuti aturan di `../../AGENTS.md`. Berkas ini hanya memuat yang khusus untuk produk ini dan tidak boleh bertentangan dengan aturan root.

## Model

Satu pemesan per instalasi, bukan multi-tenant. Penyesuaian oleh pemesan lewat konfigurasi (nama, logo, warna, isi).

## Aturan khusus produk

Belum ada. Tambahkan hanya setelah lingkup produk ditetapkan pemilik; jangan mengarang lingkup atau fitur.

## Struktur kode

- `firmware/`: proyek PlatformIO untuk ESP32. Logika murni diuji di komputer dengan `pio test -e native`. Firmware belum dikompilasi untuk ESP32.
- `gateway/`: layanan FastAPI (paket `pintu_gateway`), dependensi lewat `uv`, tes `pytest`, lint `ruff`.
- `app/`: aplikasi Flutter.

Keputusan membuka pintu dibuat di perangkat, bukan di gateway atau aplikasi. Jalur evakuasi tidak boleh bergantung pada jaringan.

## Pertanyaan terbuka

(Kosong. Tulis di sini bila ada keputusan produk atau keamanan yang tidak bisa dipastikan.)
