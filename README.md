# Challenge: Sistem Kontrol Jarak Jauh dengan Node-RED + EMQX + Wokwi

| | |
|---|---|
| **NIM** | 2410010128 |
| **Nama** | Nuriatun Syalma |
| **Mata Kuliah** | Internet Of Thing |
| **Broker** | `broker.emqx.io:1883` (publik, tanpa TLS) |
| **Simulator** | [Wokwi](https://wokwi.com) (ESP32) |
| **Dashboard** | Node-RED + `node-red-dashboard` |

Proyek ini mengintegrasikan dashboard Node-RED sebagai antarmuka kontrol jarak jauh untuk perangkat IoT simulasi (ESP32 di Wokwi) melalui broker MQTT EMQX, dengan komunikasi dua arah: **uplink** (monitoring sensor) dan **downlink** (kontrol aktuator) beserta **feedback status**.

Level yang dikerjakan: **Level 1 (Dasar), Level 2 (Menengah), dan Level 3 (Lanjutan/Bonus)**.

---

## Daftar Isi
1. [Link Project Wokwi](#1-link-project-wokwi)
2. [Struktur Repositori](#2-struktur-repositori)
3. [Arsitektur Sistem](#3-arsitektur-sistem)
4. [Daftar Topik MQTT](#4-daftar-topik-mqtt)
5. [Rangkaian dan Pin](#5-rangkaian-dan-pin)
6. [Cara Menjalankan](#6-cara-menjalankan)
7. [Cara Pengujian](#7-cara-pengujian)
8. [Screenshot](#8-screenshot)
9. [Video Demo](#9-video-demo)
10. [Kendala dan Solusi](#10-kendala-dan-solusi)

---

## 1. Link Project Wokwi

| Level | Link |
|---|---|
| Level 1 | https://wokwi.com/projects/482036643459070977 |
| Level 2 | https://wokwi.com/projects/482066279723840513 |
| Level 3 | https://wokwi.com/projects/482067162024064001 |

---

## 2. Struktur Repositori

```
.
├── README.md
├── level1/
│   ├── sketch.ino
│   ├── diagram.json
│   └── flow.json
├── level2/
│   ├── sketch.ino
│   ├── diagram.json
│   └── flow.json
├── level3/
│   ├── sketch.ino
│   ├── diagram.json
│   ├── libraries.txt
│   └── flow.json
└── screenshots/
    ├── level1-serial.png
    ├── level1-dashboard.png
    ├── level2-serial.png
    ├── level2-dashboard.png
    ├── level3-serial.png
    └── level3-dashboard.png
```

---

## 3. Arsitektur Sistem

```mermaid
flowchart LR
    subgraph WOKWI["Wokwi (simulasi ESP32)"]
        DHT["DHT22<br/>GPIO 15"]
        LED["LED<br/>GPIO 2 (PWM)"]
        BZ["Buzzer<br/>GPIO 4"]
        SV["Servo<br/>GPIO 13"]
        ESP["ESP32<br/>PubSubClient"]
        DHT --> ESP
        ESP --> LED
        ESP --> BZ
        ESP --> SV
    end

    BROKER[("Broker MQTT<br/>broker.emqx.io:1883")]

    subgraph NR["Node-RED"]
        FLOW["Flow<br/>mqtt in / mqtt out / function"]
        UI["Dashboard UI<br/>gauge, switch, slider, text, toast"]
        FLOW <--> UI
    end

    ESP -- "uplink: suhu, status, alarm" --> BROKER
    BROKER -- "downlink: perintah LED, PWM, mode, buzzer, servo" --> ESP
    BROKER <--> FLOW
    UI --- USER(["Pengguna<br/>(browser)"])
```

**Alur komunikasi**

- **Uplink (monitoring):** ESP32 membaca suhu DHT22 lalu mem-publish ke broker. Node-RED subscribe dan menampilkan data pada gauge, teks, dan notifikasi.
- **Downlink (kontrol):** Pengguna mengoperasikan switch dan slider di dashboard. Node-RED mem-publish perintah ke broker, dan ESP32 yang subscribe menjalankan perintah pada aktuator.
- **Feedback status:** Setelah menjalankan perintah, ESP32 mem-publish status aktual (LED, mode, buzzer, servo) sehingga dashboard menampilkan kondisi sebenarnya, bukan sekadar perintah yang dikirim.

---

## 4. Daftar Topik MQTT

Semua topik memakai prefiks `iot/2410010128/` untuk menghindari konflik di broker publik.

### Level 1

| Fungsi | Topik | Arah | Payload |
|---|---|---|---|
| Suhu | `iot/2410010128/sensor/suhu` | ESP32 → Node-RED | angka, mis. `28.0` (tiap 5 detik) |
| Kontrol LED | `iot/2410010128/aktuator/led` | Node-RED → ESP32 | `ON` / `OFF` |
| Status LED | `iot/2410010128/status/led` | ESP32 → Node-RED | `ON` / `OFF` |

### Level 2 (tambahan)

| Fungsi | Topik | Arah | Payload |
|---|---|---|---|
| PWM | `iot/2410010128/aktuator/pwm` | Node-RED → ESP32 | `0`-`255` |
| Alarm suhu | `iot/2410010128/alarm/suhu` | ESP32 → Node-RED | teks alarm saat suhu > 35 °C, `NORMAL` saat kembali normal |

### Level 3 (tambahan)

| Fungsi | Topik | Arah | Payload |
|---|---|---|---|
| Mode | `iot/2410010128/mode` | Node-RED → ESP32 | `AUTO` / `MANUAL` |
| Buzzer | `iot/2410010128/aktuator/buzzer` | Node-RED → ESP32 | `ON` / `OFF` |
| Servo | `iot/2410010128/aktuator/servo` | Node-RED → ESP32 | `0`-`180` (derajat) |
| Status mode | `iot/2410010128/status/mode` | ESP32 → Node-RED | `AUTO` / `MANUAL` |
| Status buzzer | `iot/2410010128/status/buzzer` | ESP32 → Node-RED | `ON` / `OFF` |
| Status servo | `iot/2410010128/status/servo` | ESP32 → Node-RED | sudut (derajat) |

---

## 5. Rangkaian dan Pin

| Komponen | Pin ESP32 | Keterangan |
|---|---|---|
| DHT22 | GPIO 15 | VCC ke 3V3, GND ke GND |
| LED merah | GPIO 2 | lewat resistor 220 Ω ke GND, dikendalikan PWM (LEDC) |
| Buzzer | GPIO 4 | pin lain ke GND (Level 3) |
| Servo | GPIO 13 | V+ ke VIN, GND ke GND (Level 3) |

**Library Wokwi** (`libraries.txt`):

```
PubSubClient
DHT sensor library
ESP32Servo
```

---

## 6. Cara Menjalankan

### Wokwi
1. Buat project ESP32 baru di wokwi.com.
2. Salin isi `sketch.ino` dan `diagram.json` dari folder level yang diinginkan.
3. Tambahkan library pada `libraries.txt` (Level 3 membutuhkan ketiganya).
4. Jalankan simulasi. Serial Monitor harus menampilkan `WiFi connected` dan `Connecting MQTT...connected`.

### Node-RED
1. Pasang palet `node-red-dashboard` (Manage palette).
2. Menu ☰ → **Import** → pilih `flow.json` dari folder level → **Import copy** jika muncul peringatan node sudah ada → **Deploy**.
3. Buka dashboard di `http://localhost:1880/ui`.

### Pengaturan Buzzer (Level 3)
Di `sketch.ino` terdapat saklar:

```cpp
#define BUZZER_PWM   1   // 1 = buzzer berbunyi (nada 1 kHz), 0 = mode ringan tanpa nada
```

Versi yang dikumpulkan memakai `1` agar buzzer berbunyi. Nilai `0` dipakai hanya untuk menguji logika dengan simulasi yang lebih ringan.

---

## 7. Cara Pengujian

### Level 1
1. Ubah suhu DHT22 di Wokwi (klik sensor, geser slider). Gauge di dashboard berubah.
2. Switch LED ON, maka LED Wokwi menyala dan *Status LED* menjadi `ON`.
3. Switch LED OFF, maka LED padam dan *Status LED* menjadi `OFF`.

### Level 2
1. Geser slider PWM (0-255), kecerahan LED berubah.
2. Naikkan suhu di atas 35 °C: dashboard menampilkan teks dan toast merah, ESP32 mengirim pesan ke `alarm/suhu`.
3. Turunkan suhu di bawah 35 °C: notifikasi kembali hijau dan alarm mengirim `NORMAL`.

### Level 3
**Mode MANUAL:** buzzer dan servo dikontrol penuh dari dashboard.

**Mode AUTO:**

| Kondisi | Buzzer | Servo |
|---|---|---|
| Suhu > 35 °C | ON | 90° |
| Suhu ≤ 35 °C | OFF | 0° |

Pada mode AUTO, perintah buzzer dan servo dari dashboard diabaikan, dan status aslinya dikirim kembali ke dashboard.

---

## 8. Screenshot

> Ganti placeholder berikut dengan screenshot milikmu.

### Level 1
**Serial Monitor Wokwi** (publish suhu dan terima perintah)

![Level 1 Serial](screenshots/level1-serial.png)

**Dashboard Node-RED**

![Level 1 Dashboard](screenshots/level1-dashboard.png)

### Level 2
**Serial Monitor Wokwi**

![Level 2 Serial](screenshots/level2-serial.png)

**Dashboard Node-RED** (slider PWM dan notifikasi suhu)

![Level 2 Dashboard](screenshots/level2-dashboard.png)

### Level 3
**Serial Monitor Wokwi** (mode AUTO/MANUAL, status buzzer dan servo)

![Level 3 Serial](screenshots/level3-serial.png)

**Dashboard Node-RED** (kontrol multi-aktuator dan status sistem)

![Level 3 Dashboard](screenshots/level3-dashboard.png)

---

## 9. Video Demo

_(isi link video demo, maksimal 2 menit)_

Isi video: (a) suhu berubah di dashboard, (b) switch ON membuat LED Wokwi menyala, (c) switch OFF membuat LED padam, serta demo PWM, alarm, buzzer, servo, dan mode AUTO/MANUAL.

---

## 10. Kendala dan Solusi

| No | Kendala | Penyebab | Solusi |
|---|---|---|---|
| 1 | Peringatan *"Some of the nodes you are importing already exist in your workspace"* saat import `flow.json` ke Node-RED | ID node yang sama sudah ada dari import sebelumnya | Pilih **Import copy** agar dibuat salinan dengan ID baru, lalu pastikan masuk ke flow baru dan Deploy. |
| 2 | Wokwi lama di tahap *Compiling project...* | Antrean build server pada paket gratis, terutama kompilasi pertama dengan banyak library | Menunggu beberapa menit. Jika gagal, Cancel lalu Play lagi, dan pastikan library sudah ditambahkan. |
| 3 | Serial Monitor hanya menampilkan `Connecting WiFi.....` terus-menerus | Gateway WiFi virtual Wokwi tidak tersambung pada run pertama / dihalangi ekstensi browser | Menggunakan `WiFi.begin("Wokwi-GUEST", "", 6)` (channel 6), Stop lalu Play ulang, dan menonaktifkan ekstensi yang memblokir WebSocket. |
| 4 | Suhu di dashboard tidak berubah (selalu 28.0) | DHT22 di Wokwi hanya simulasi dengan nilai tetap | Klik komponen DHT22 saat simulasi berjalan dan geser slider *Temperature*. |
| 5 | Garis merah pada `#include <DHT.h>` di editor lokal (VS Code) | Library DHT belum terpasang di komputer lokal, hanya ada di server Wokwi | Diabaikan karena bukan error kompilasi. Kode dijalankan di Wokwi dengan `libraries.txt` yang benar. |
| 6 | `Connecting MQTT...` berulang dan program berhenti merespons | `reconnect()` memakai loop `while` yang memblokir seluruh program, sementara broker publik memutus koneksi | `reconnect()` diubah menjadi non-blocking (satu percobaan tiap 5 detik). Pembacaan suhu dan logika AUTO tetap berjalan walaupun MQTT putus. |
| 7 | Koneksi MQTT sering terputus saat simulasi lambat | Broker memutus klien yang tidak mengirim paket dalam batas keepalive (waktu nyata), sedangkan simulasi berjalan jauh lebih lambat dari waktu nyata | Keepalive dinaikkan menjadi 3600 detik dengan `client.setKeepAlive(3600)`. |
| 8 | Mode AUTO terlihat tidak bereaksi pada perubahan suhu | Kecepatan simulasi Wokwi hanya 3-10%, sehingga 5 detik simulasi memakan lebih dari satu menit waktu nyata. Selain itu pengujian sering mengulang dari awal sehingga mode kembali ke MANUAL | Interval pengecekan suhu untuk AUTO dipercepat menjadi 0,5 detik (publish tetap 5 detik). Pengujian dilakukan tanpa restart, menunggu hingga status berubah, dan bagian menunggu dipotong saat mengedit video. |
| 9 | Simulasi Wokwi sangat lambat | Gelombang PWM berfrekuensi tinggi (LED dan buzzer) serta perekaman layar (OBS) membebani komputer | Frekuensi LED diturunkan ke 1 kHz dan buzzer ke 1 kHz, perekaman dihentikan saat menguji, dan tab/aplikasi lain ditutup. Tersedia saklar `BUZZER_PWM` untuk uji logika yang ringan. |
| 10 | Buzzer tidak bersuara pada mode ringan | `BUZZER_PWM 0` hanya mengubah pin HIGH/LOW tanpa nada | Versi final memakai `BUZZER_PWM 1` yang menghasilkan nada 1 kHz melalui LEDC. |
| 11 | Konflik channel PWM antara LED, buzzer, dan servo | `ESP32Servo` dan LEDC memakai pool channel/timer yang sama | LED dan buzzer memakai channel terpisah (4 dan 6) pada core 2.x, dan `ESP32PWM::allocateTimer(0)` dipanggil untuk servo. Kode kompatibel dengan core 2.x dan 3.x. |
| 12 | Slider/switch di dashboard tidak ikut berubah saat mode AUTO bekerja | Slider dan switch hanya mengirim perintah, bukan menampilkan kondisi aktual | Kondisi sebenarnya ditampilkan pada grup **Status Sistem** yang membaca topik `status/*` dari ESP32 (feedback loop). |

---

## Catatan
- Semua topik konsisten memakai NIM `2410010128` pada `sketch.ino` dan `flow.json`.
- Broker yang digunakan sesuai ketentuan: `broker.emqx.io` port `1883` tanpa TLS.
