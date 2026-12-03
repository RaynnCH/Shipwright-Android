[English](README.md) | **Bahasa Indonesia**

# Ship of Harkinian: Android + fitur ReDemake

Port Android dari [Ship of Harkinian](https://github.com/HarbourMasters/Shipwright) (port PC untuk *Ocarina of Time*) dengan kontrol ala remake, sistem Sprint, dan antarmuka yang ramah layar sentuh.

* Package: `com.raynnch.soh` (arm64-v8a)
* Folder data: `/storage/emulated/0/SOHR`
* Berdasarkan [linkzenic/Shipwright-Ports](https://github.com/linkzenic/Shipwright-Ports) `9.3.1-android.4`
* Fitur ala remake mengikuti [BluetufieBugado/Shipwright-ReDemake](https://github.com/BluetufieBugado/Shipwright-ReDemake)
* Tampilan bahasa Inggris secara default

> **Status: eksperimental.** Setiap perubahan dibuild oleh GitHub Actions, tetapi belum ada yang dites di perangkat sungguhan oleh pembuatnya. Bug mungkin ada, mohon dilaporkan.
>
> Gambar di bawah adalah **ilustrasi** yang dibuat untuk README ini, bukan tangkapan layar dari dalam game.

## Fitur

Semuanya ada di tab baru **ReDemake** pada menu (di sebelah Enhancements).

### Modern Item Switching (ReDemake > Controls)
Kontrol item ala remake, menyala secara default.

![Item di pojok](docs/images/hud-corner-item.png)

* Item yang dipilih tampil di pojok kanan atas, dengan tombol pembuka daftar item (di atas) dan tombol pemakai item (di bawah).
* Tahan LB atau RB untuk menjeda game dan membuka daftar item, ketuk LB / RB (atau D-Pad kiri / kanan) untuk memilih, lepas untuk menutup.
* Tekan RT untuk memakai item, X untuk melompat, Y untuk menyerang.
* Nama tombol mengikuti controller: RB/RT (Xbox), R1/R2 (PlayStation), R/ZR (Nintendo).
* Panduan lengkap beserta tabel tombol ada di dalam game, di **ReDemake > Controls**.

![Layout gamepad](docs/images/controls-xbox.png)

### Sprint (ReDemake > Sprint)
Sprint yang bisa diatur lengkap, dengan menunya sendiri.

* Tiga mode: toggle, tahan tombol, atau tahan A setelah berguling.
* Kecepatan maksimum, waktu mempercepat dan memperlambat, sensitivitas awal, dan tanjakan yang mengubah kecepatan.
* Stamina opsional dengan tiga tampilan: bar asli di bawah magic meter, cincin ala Breath of the Wild di samping kepala Link, atau roda ala Skyward Sword di kakinya.
* Animasi: badan condong ke depan (lebih dalam saat mempercepat dan menanjak), napas berat setelah sprint panjang, dan animasi lelah dengan perlambatan saat stamina habis.
* Efek: debu yang mengikuti jenis tanah, sudut pandang yang melebar, intensitas langkah kaki.
* Bisa diblokir saat target, saat perisai terangkat, atau saat membawa benda. Berjalan bersama Bunny Hood dan Speed Modifier.

![Gaya stamina](docs/images/stamina-styles.png)

### Lainnya di tab ReDemake
* **Menu pause bertab** bergaya remake (mati secara default; pratinjau Link bisa hitam di OpenGL saat game baru dibuka).
* **Third Person Aim** untuk ketapel dan busur, dengan reticle, bantuan bidik, dan opsi kamera.
* **Ocarina Mikrofon**: mainkan nada dengan bersenandung atau bernyanyi, serta **Ocarina Song Menu** (D-Pad Bawah saat ocarina dipegang).
* **Graphics > Color Grading** (eksperimental, OpenGL ES): kontras, saturasi, dan kehangatan warna. Ada di build branch `build/color-grading`.

![Menu](docs/images/menu-redemake-tab.png)

### Kontrol layar sentuh (Settings > Touch Controls)
* Bagian: Look, Buttons, Sticks, Presets, Camera Gestures, Other.
* Gaya sentuh terintegrasi dengan ikon item langsung, editor layout, stick mengambang, dan geser untuk melihat.
* **Modern-Xbox Preset** memasang layout yang sama dengan gamepad ke tombol sentuh.
* Manual Jump, slot item D-Pad tambahan, dan tombol **Reset Touch Controls To Defaults**.

## Instalasi

1. Unduh APK dari run **Android Build** terbaru yang sukses (tab Actions, artifact `soh-android-armv64-apk`) lalu pasang.
2. Kamu harus menyediakan salinan *Ocarina of Time* milik sendiri yang diperoleh secara legal. Game ini tidak menyertakan aset berhak cipta. Ikuti petunjuk di aplikasi, dan simpan filenya di `/storage/emulated/0/SOHR`.
3. Buka menu dan lihat tab **ReDemake**. Tekan **Gamepad Layout Preset** (Controls) jika memakai gamepad, atau **Modern-Xbox Preset** (Settings > Touch Controls) untuk layar sentuh.

## Masalah yang diketahui
* Belum dites di perangkat.
* Pada menu pause bertab di OpenGL, pratinjau Link di tab Equipment bisa hitam saat game baru dimulai.
* Hanya renderer OpenGL ES yang tersedia. Belum ada backend Vulkan.
* Color grading masih eksperimental dan bisa menampilkan gambar hitam atau rusak di sebagian GPU. Matikan jika itu terjadi.
* Pada layout gamepad ReDemake, tombol Back / View adalah perisai, jadi Open Map tidak punya tombol sampai kamu memasangnya sendiri.

## Branch
* `main`: port Android dasar.
* `build/gameplay-overhaul`: tab ReDemake, Sprint, Modern Item Switching, perbaikan menu sentuh.
* `build/color-grading`: patch color grading eksperimental.
* Branch `build/**` dibuild otomatis oleh CI.

## Build
Lihat [petunjuk build](docs/BUILDING.md). Build CI didefinisikan di `.github/workflows/android-build.yml`.

## Kredit
* [Harbour Masters](https://github.com/HarbourMasters/Shipwright) dan semua kontributor Ship of Harkinian dan [libultraship](https://github.com/Kenix3/libultraship)
* [linkzenic](https://github.com/linkzenic/Shipwright-Ports) untuk port Android yang menjadi dasar proyek ini
* [BluetufieBugado](https://github.com/BluetufieBugado/Shipwright-ReDemake) untuk ReDemake, ide dan desain fitur ala remake
* Daftar lengkap: [docs/CREDITS.md](docs/CREDITS.md)

Proyek ini tidak berafiliasi dengan Nintendo. Mohon jangan dipakai untuk pembajakan.

<a href="https://github.com/Kenix3/libultraship/">
  <picture>
    <source media="(prefers-color-scheme: dark)" srcset="./docs/poweredbylus.darkmode.png">
    <img alt="Powered by libultraship" src="./docs/poweredbylus.lightmode.png">
  </picture>
</a>
