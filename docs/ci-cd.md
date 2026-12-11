# CI/CD

## CI
`.github/workflows/ci.yml` berjalan pada setiap push ke `main` dan pull request. Isinya lint, tes, dan build tiap bagian repo. Tes yang butuh perangkat keras tidak dijalankan di CI.

## CD berbasis tag
`.github/workflows/release.yml` berjalan saat tag `v*` didorong, atau manual lewat `workflow_dispatch` dengan input `dry_run` (bawaan `true`).

- Job `detect` memeriksa berkas manifest yang ada (`pubspec.yaml`, `platformio.ini`, `package.json`, `pyproject.toml`, `go.mod`, `build.gradle.kts`). Job build hanya jalan bila manifestnya ada; bila tidak ada satu pun, workflow tetap hijau.
- Hasil build repo ini: aplikasi Flutter (APK debug), firmware ESP32 PlatformIO (.bin/.elf), dan gateway Python (arsip tar.gz).
- Job `release` hanya jalan untuk tag `v*` dengan `dry_run` bukan `true`, lalu membuat GitHub Release dengan `gh release create --generate-notes`.
- Tidak ada rahasia, kunci penandatanganan, atau akses server di workflow. APK yang dihasilkan adalah APK debug (tidak ditandatangani rilis). Deploy ke VPS dilakukan manual oleh pemilik.

## Membuat rilis
1. Pastikan CI di `main` hijau.
2. Uji dulu tanpa rilis: `gh workflow run release.yml -f dry_run=true`.
3. Buat tag dan dorong: `git tag v0.1.0 && git push origin v0.1.0`.
4. Periksa halaman Releases di GitHub untuk artefaknya.
