[English](README.md) | **Bahasa Indonesia**

<p align="center">
  <picture>
    <source media="(prefers-color-scheme: dark)" srcset="./docs/shiptitle.darkmode.png">
    <img alt="Ship of Harkinian" src="./docs/shiptitle.lightmode.png">
  </picture>
</p>

# Ship of Harkinian: Android + fitur ReDemake

Port Android dari [Ship of Harkinian](https://github.com/HarbourMasters/Shipwright) (port PC untuk *The Legend of Zelda: Ocarina of Time*) dengan kontrol ala remake, sistem Sprint, ocarina mikrofon, Jurnal misi, dan antarmuka yang ramah layar sentuh.

| | |
| - | - |
| Package | `com.raynnch.soh` (arm64-v8a) |
| Folder data | `/storage/emulated/0/SOHR` |
| Basis Android | [linkzenic/Shipwright-Ports](https://github.com/linkzenic/Shipwright-Ports) |
| Game upstream | [HarbourMasters/Shipwright](https://github.com/HarbourMasters/Shipwright) + [Kenix3/libultraship](https://github.com/Kenix3/libultraship) |
| Desain ala remake | mengikuti [BluetufieBugado/Shipwright-ReDemake](https://github.com/BluetufieBugado/Shipwright-ReDemake) |
| Renderer | OpenGL ES (belum ada backend Vulkan) |

> **Status: beta.** Build dibuat oleh GitHub Actions dan dicek pembuatnya di satu perangkat Android. Bug mungkin ada; mohon laporkan beserta model perangkat, versi Android, branch/build yang dipakai, dan apa yang sedang kamu lakukan saat masalah terjadi.
>


## Branch mana yang dipakai?

| Branch | Isinya | Untuk siapa |
| - | - | - |
| `main` | Basis Android linkzenic 9.3.3 (`ports-9.3.3-release.1`) dengan identitas package/data RaynnCH | Tes basis |
| `build/gameplay-overhaul-933` | Gameplay-overhaul (HUD Remake, Auto HUD, Mic Ocarina, pause tab, Sprint) digabung ke basis 9.3.3; branch tes, belum merge | Penguji |
| `update/linkzenic-9.3.3` | Basis 9.3.3 yang sama, dipromosikan ke `main` pada 21 Desember 2026 | Penguji |
| `build/gameplay-overhaul` | Pekerjaan gameplay dan bahasa yang disiapkan untuk `main` | Penguji |
| `build/native-touch-pause` | **Eksperimental**: pause sentuh native, layout pause ReDemake Glass mandiri, model assignment item tunggal, dan panel ocarina baru | Penguji yang ingin pause/sentuh terbaru dan bisa melaporkan masalah |
| `build/**` | Branch pekerjaan lain; dibuild otomatis oleh CI | Pengembang/penguji |

Branch eksperimental bisa berubah atau rusak antar-build. Cadangkan save file kamu sebelum mengujinya.

## Tangkapan layar

<!-- TODO: tambahkan tangkapan layar final di sini (HUD gameplay, layout sentuh, menu pause, ocarina) setelah poles antarmuka saat ini selesai. Simpan filenya di docs/images/ dan referensikan relatif terhadap README ini. -->

Tangkapan layar akan ditambahkan di sini setelah poles antarmuka saat ini selesai.

## Fitur

> **Catatan merge 9.3.3:** di `build/gameplay-overhaul-933` fitur ReDemake/gameplay di bawah berjalan di basis linkzenic 9.3.3. Cadangkan `/storage/emulated/0/SOHR` sebelum tes; data asset/config lama dari build lain bisa menyebabkan force close.

Kebanyakan fitur kustom ada di tab **ReDemake** pada menu dalam game (di sebelah Enhancements). Opsi sentuh ada di **Settings > Touch Controls**.

### Modern Item Switching (quick switch)

Kontrol item ala remake, menyala secara default (**ReDemake > Controls**).

* Item yang dipilih (focused item) tampil di pojok HUD, beserta tombol pembuka daftar item dan tombol pemakainya.
* Tahan LB/RB untuk membuka daftar item, ketuk LB/RB (atau D-Pad kiri/kanan) untuk berpindah, lepas untuk menutup.
* Tekan RT untuk memakai focused item, Y untuk melompat, X untuk menyerang pada layout ReDemake.
* Slot item tambahan bisa dipasang ke D-Pad, jadi item penting (misalnya ocarina atau botol) tetap di tempatnya.
* Nama tombol mengikuti controller: RB/RT (Xbox), R1/R2 (PlayStation), R/ZR (Nintendo).
* Panduan lengkap beserta tabel tombol ada di dalam game, di **ReDemake > Controls**.

### Kontrol layar sentuh

Dibuat untuk bermain di layar ponsel, bukan sekadar meniru controller (**Settings > Touch Controls**).

* Gaya terintegrasi (N64, GameCube, Modern, dan ReDemake) dengan ikon item langsung di tombolnya.
* Editor layout: pindah dan ubah ukuran tombol, stick mengambang, geser untuk melihat, gesture kamera.
* **Modern-Xbox Preset** memasang layout yang sama dengan preset gamepad ke tombol sentuh.
* Manual Jump, slot item D-Pad tambahan, dan **Reset Touch Controls To Defaults**.
* Gaya Classic tetap disediakan untuk yang lebih suka overlay lama.

### Menu pause dan Jurnal


* **Menu pause bertab** bergaya remake: Collection, Equipment, Items, Map, dan Journal (mati secara default; nyalakan di tab ReDemake).
* **Jurnal / Quest Log** mencatat tujuan saat ini dan misi sampingan, jadi kamu tidak perlu mengingat game menyuruhmu ke mana.
* Save, Load, dan Settings bisa diakses dari menu pause.
* Eksperimental (`build/native-touch-pause`): ketuk langsung item, equipment, tab, dan Save/Load; tombol Back/Confirm kontekstual; dan layout pause **ReDemake Glass** gelap blur dengan chip ring emas yang sinkron dengan tombol sentuh, Link tampil di Equipment, serta daftar lagu ocarina dengan glyph not.

### Ocarina Mikrofon

* Mainkan nada ocarina dengan bersenandung atau bernyanyi ke mikrofon, tanpa menekan tombol nada.
* **Ocarina Song Menu** menampilkan lagu yang sudah dipelajari beserta urutan nadanya (D-Pad Bawah saat ocarina dipegang di `main`; D-Pad Atas di branch eksperimental, di mana Back/B selalu menyimpan ocarina).
* Kalau mikrofon tidak bereaksi, cek izin mikrofon Android untuk aplikasi ini dan coba ruangan yang lebih sepi; senandung dengan nada stabil bekerja lebih baik daripada siulan.

### Sprint

Sprint yang bisa diatur lengkap, dengan menunya sendiri (**ReDemake > Sprint**).

* Tiga mode: toggle, tahan tombol, atau tahan A setelah berguling.
* Kecepatan maksimum, waktu mempercepat/menurunkan kecepatan, sensitivitas awal, dan tanjakan yang mengubah kecepatan.
* Stamina opsional dengan tiga tampilan: bar asli di bawah magic meter, cincin di samping kepala Link, atau roda di kakinya.
* Badan condong ke depan, napas berat setelah sprint panjang, dan animasi lelah saat stamina habis.
* Opsi debu, sudut pandang melebar, dan intensitas langkah kaki.
* Bisa diblokir saat target, perisai terangkat, atau membawa benda. Berjalan bersama Bunny Hood dan Speed Modifier.

### Button Icon Style

Mengubah gambar tombol yang tampil di game (**Settings > Controls**): **Original (N64)**, **Xbox**, **PlayStation**, **Switch**, atau **ReDemake**.

* Berlaku untuk lingkaran serang/aksi di HUD, ikon tombol di dialog, nada ocarina, petunjuk layar pilih file, dan petunjuk pause.
* Xbox menampilkan A/B, PlayStation menampilkan silang/lingkaran, Switch menampilkan B/A sebagai konfirmasi/kembali.
* **ReDemake** memakai tombol terang dengan huruf gelap dan punya **ReDemake Icon Layout** sendiri (Default, Xbox, PlayStation, Switch).

### Lainnya

* **Third Person Aim** untuk ketapel dan busur, dengan reticle, bantuan bidik, dan opsi kamera.
* Opsi teks **Bahasa Indonesia** untuk menu, Jurnal, dan pesan, di samping bahasa aslinya.
* Semua enhancement, cheat, dukungan randomizer, dan pemuatan mod (paket `.o2r`) Ship of Harkinian dari upstream.

## Panduan instalasi

1. Unduh APK dari run **Android Build** terbaru yang sukses (tab **Actions** di GitHub, artifact `sohr-android-<run>_armv64`) lalu pasang. Kamu mungkin perlu mengizinkan pemasangan aplikasi dari browser/file manager.
2. Kamu harus menyediakan salinan *Ocarina of Time* milik sendiri yang diperoleh secara legal. Proyek ini tidak menyertakan aset game berhak cipta, dan tidak akan berjalan tanpa salinan milikmu.
3. Saat pertama dibuka, ikuti petunjuk setup dan pilih salinan game kamu. Data game disimpan di `/storage/emulated/0/SOHR`; berikan izin penyimpanan yang diminta aplikasi agar bisa membaca dan menulis di sana.

   Izin itu adalah **Akses semua file** Android (`MANAGE_EXTERNAL_STORAGE`). Izin ini dibutuhkan karena folder data berada di penyimpanan bersama, di luar sandbox privat aplikasi: berkat itu save, settings, mod (paket `.o2r`), texture pack, dan log tetap ada setelah APK di-uninstall/dipasang ulang, dan kamu bisa menyalin file masuk/keluar lewat file manager atau USB. Aturan scoped storage Android tidak memberi aplikasi akses path langsung ke folder bersama seperti `/storage/emulated/0/SOHR` tanpa izin ini. Kalau ditolak, setup tidak bisa mengekstrak data game dan save/settings tidak bisa ditulis. Aplikasi hanya memakainya untuk folder datanya sendiri; lihat juga komentar di samping izinnya di `Android/app/src/main/AndroidManifest.xml`.
4. Jalankan game sekali sampai aset selesai diekstrak, lalu buka menu:
   * Pemain gamepad: **ReDemake > Controls > Gamepad Layout Preset**.
   * Pemain layar sentuh: **Settings > Touch Controls > Modern-Xbox Preset**, lalu sesuaikan layout dengan tanganmu.
5. Opsional: nyalakan menu pause bertab dan Jurnal di tab **ReDemake**, dan atur bahasa di Settings.

### Memperbarui

Pasang APK baru menimpa yang lama; folder data dan save tetap di tempatnya. Kalau update mengubah settings atau kontrol, cek lagi tab ReDemake dan preset Touch Controls. Cadangkan `/storage/emulated/0/SOHR` sebelum menguji branch eksperimental.

## Kontrol sekilas

| Aksi | Gamepad (layout ReDemake) | Layar sentuh |
| - | - | - |
| Bergerak / kamera | Stick kiri / stick kanan | Stick kiri / geser atau stick kanan |
| Serang | X | Tombol serang |
| Lompat | Y | Tombol lompat |
| Pakai focused item | RT | Tombol item |
| Daftar item (quick switch) | Tahan LB/RB, ketuk untuk berpindah, lepas | Tombol item / slot D-Pad |
| Target / perisai | Z / R (tergantung layout) | Tombol target / perisai |
| Pause | Start | Tombol pause |
| Kembali / konfirmasi | B / A (mengikuti gaya ikon) | Back / Confirm di menu |

Binding persisnya bisa diubah di Settings; panduan di dalam game pada **ReDemake > Controls** selalu menampilkan tabel terkini untuk controller kamu.

## Pemecahan masalah

* **Game meminta file setiap dibuka** — pastikan folder data `/storage/emulated/0/SOHR` ada, aplikasi punya izin penyimpanan, dan setup selesai mengekstrak sebelum aplikasi ditutup.
* **Pratinjau Link hitam di tab Equipment pause bertab** — masalah OpenGL yang diketahui saat game baru dimulai; membuka ulang menu pause biasanya memperbaikinya.
* **Sangat berat dengan texture pack HD, terutama di luar ruangan** — hanya OpenGL ES yang tersedia (belum ada Vulkan), dan sebagian driver GPU menangani upload tekstur besar dengan buruk. Turunkan resolusi texture pack atau matikan pack di area itu.
* **Ocarina mikrofon tidak mendengar saya** — berikan izin mikrofon, dekatkan ponsel, dan senandungkan nada yang stabil. Suara speaker bisa mengganggu deteksi; headphone membantu.
* **Tombol sentuh menutupi menu pause / popup tidak bisa diketuk** — perbarui ke build terbaru dulu; kalau masih terjadi, catat gaya sentuh yang kamu pakai dan laporkan.
* **Force close** — catat branch/build, layar tempat kamu berada, dan lampirkan file log/crash terbaru dari folder data bila ada. Rekaman layar singkat sangat membantu.
* **Open Map tidak punya tombol di layout gamepad ReDemake** — Back/View adalah perisai di sana; pasang Open Map ke tombol yang bebas di Settings.

- **Save Format** (Enhancements > Quality of Life > Saving): *Original* hanya menulis save inti agar bisa dimuat SoH ori; *Custom Mod* juga menulis pendamping `fileN.custom.sav` berisi data tracker/stats.

## Masalah yang diketahui

* Dites di satu perangkat Android saja; rasio layar dan driver GPU lain bisa berperilaku berbeda.
* Hanya renderer OpenGL ES yang tersedia. Belum ada backend Vulkan.
* Lampu titik, bayangan, dan color grading dari upstream masih perlu dikerjakan untuk OpenGL ES dan belum tersedia di port ini.
* Pause Glass eksperimental dan pause sentuh native masih dipoles (layout, map, dan ketajaman ikon); pakai `main` kalau ingin build paling stabil.

## Build

Lihat [petunjuk build](docs/BUILDING.md). Build CI didefinisikan di `.github/workflows/android-build.yml`; branch `build/**` dibuild otomatis.

## Sumber dan kredit

Proyek ini terdiri dari tiga bagian:

| Bagian | Sumber |
| - | - |
| Game | [HarbourMasters/Shipwright](https://github.com/HarbourMasters/Shipwright) (Ship of Harkinian) dan [Kenix3/libultraship](https://github.com/Kenix3/libultraship) |
| Port Android (dasar) | [linkzenic/Shipwright-Ports](https://github.com/linkzenic/Shipwright-Ports) |
| Addon kustom oleh Raynn | Repositori ini, [RaynnCH/Shipwright-Android](https://github.com/RaynnCH/Shipwright-Android): tab ReDemake, Modern Item Switching, Sprint, Button Icon Style, kontrol sentuh, Jurnal, ocarina mikrofon, dan pekerjaan pause |

* [Harbour Masters](https://github.com/HarbourMasters/Shipwright) dan semua kontributor Ship of Harkinian dan [libultraship](https://github.com/Kenix3/libultraship)
* [linkzenic](https://github.com/linkzenic/Shipwright-Ports) untuk port Android yang menjadi dasar proyek ini
* [BluetufieBugado](https://github.com/BluetufieBugado/Shipwright-ReDemake) untuk ReDemake, ide dan desain fitur ala remake
* Daftar lengkap: [docs/CREDITS.md](docs/CREDITS.md)

Tidak ada file `LICENSE` di root repositori ini, dan tidak ditambahkan di sini: proyek upstream juga tidak menyediakannya, jadi memberi label lisensi sendiri (misalnya MIT) pada repositori ini akan menyesatkan untuk kode yang sebagian besar milik mereka. Setiap bagian tetap tunduk pada ketentuan penulis aslinya — lihat [NOTICE.md](NOTICE.md) untuk asal setiap bagian, dan repositori upstream untuk ketentuannya. Proyek ini tidak berafiliasi dengan Nintendo. Mohon jangan dipakai untuk pembajakan — bawa salinan game milikmu yang diperoleh secara legal.

<a href="https://github.com/Kenix3/libultraship/">
  <picture>
    <source media="(prefers-color-scheme: dark)" srcset="./docs/poweredbylus.darkmode.png">
    <img alt="Powered by libultraship" src="./docs/poweredbylus.lightmode.png">
  </picture>
</a>
