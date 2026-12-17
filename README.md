# SunGlintAML - pantulan matahari di aspal (GTA SA mobile, AML)

Ini bukan deferred rendering asli (renderer mobile hanya OpenGL ES 2). Plugin ini menyisipkan
efek "sun glint" per-pixel ke shader peta lewat hook `RQShader::BuildSource`.

## Cara build (tanpa NDK di PC) - GitHub Actions
1. Buat repo baru di GitHub, upload semua isi folder ini (termasuk folder `.github`).
2. Buka tab Actions > "Build SunGlintAML" > tunggu hijau.
3. Unduh artifact `SunGlintAML` -> berisi `libSunGlintAML.so`.

## Cara pasang
Salin `libSunGlintAML.so` ke `Android/data/com.rockstargames.gtasa/files/mods/` (butuh AML terpasang).
Setelan ada di file config AML (`net.kevinducts.sunglint`): Enabled, Strength, Shininess, Sheen.

## Catatan
- Belum diuji di perangkat. Jika game crash/layar hitam, hapus file .so tersebut.
- Efek hanya aktif pada geometri peta tanpa normal (bukan mobil/air), dan aspal dideteksi
  dari warna tekstur (gelap dan abu-abu), jadi trotoar gelap bisa ikut berkilau.
- Log: cari tag "SunGlint" di logcat.
