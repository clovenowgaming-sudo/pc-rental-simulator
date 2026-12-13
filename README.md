# PC Rental Simulator (Android, C++/OpenGL ES 2.0)

Game simulasi pemilik rental PC. 3D, native C++ murni (NativeActivity, tanpa Java/Kotlin),
semua model digambar procedural dari box primitives langsung di GPU — nggak ada asset
eksternal sama sekali, jadi APK-nya kecil dan ringan.

## Gameplay
- Customer dateng random dari pintu masuk, jalan ke PC yang kosong, pakai PC beberapa detik,
  lalu nunggu di-collect (PC nyala kuning = siap diambil duitnya).
- **Tap unit PC** → kalau lagi nyala kuning (DONE) = collect duit. Kalau nggak, = upgrade level
  PC unit itu (makin tinggi level, makin mahal tapi makin gede bayarannya & makin cepat servis).
- **Tap kotoran coklat di lantai** → bersihin, dapet tip kecil, dan tempat makin bersih bikin
  customer dateng lebih sering.
- **Tombol biru kanan atas** → upgrade tempat (nambah slot PC baru, max 8 unit, max level 6).
- Duit & level tempat ditampilin di HUD atas pakai digit custom 7-segment (bukan font, digambar
  manual dari persegi panjang — biar nggak butuh asset font).

## Struktur
```
app/src/main/cpp/
  main.cpp     -> entry NativeActivity, EGL init, loop, input
  game.h/.cpp  -> semua state & logic game (stations, customer, dirt, economy)
  model.h/.cpp -> generator geometry procedural (box, floor, quad, digit 7-segment)
  shader.h/.cpp-> compile+link shader GLSL ES2
  CMakeLists.txt
app/src/main/AndroidManifest.xml  -> NativeActivity, hasCode=false
.github/workflows/build.yml       -> build APK otomatis di GitHub Actions
```

## Build di GitHub Actions (nggak perlu Android Studio)
1. Push semua isi folder ini ke repo GitHub baru.
2. Buka tab **Actions** di repo itu, workflow "Build APK" jalan otomatis.
3. Setelah selesai (~beberapa menit), download artifact **PCRentalSim-debug-apk** —
   isinya `app-debug.apk`, tinggal install di HP (aktifkan "install dari sumber tidak dikenal").

## Build lokal (kalau punya Android SDK + NDK 26.1.10909125 + CMake 3.22.1)
```
./gradlew assembleDebug   # atau: gradle assembleDebug kalau belum ada wrapper
```

## Tweak cepat (semua di `game.cpp`)
- `money = 500` → modal awal.
- `pendingMoney = 20 + s.level * 15` → payout per customer per level.
- `StationUpgradeCost` / `PlaceUpgradeCost` → kurva harga upgrade.
- `MaxStations()` → batas slot PC (sekarang 8).
- Warna per level PC ada di array `LEVEL_COLOR` (abu→biru→hijau→ungu→emas).

## Catatan jujur
Belum di-compile beneran di sini (sandbox ini nggak punya Android SDK/NDK/network ke
dl.google.com) — logiknya udah diaudit manual (matrix math, world-to-screen hit test,
state machine customer, format file Gradle/CMake/Manifest) tapi build pertama di Actions
tetap kemungkinan ada 1-2 typo kecil yang kelihatan dari log error-nya. Kalau gagal,
paste log Actions-nya, langsung gue fix baris itu.
