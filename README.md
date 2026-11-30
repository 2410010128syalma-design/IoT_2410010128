# Challenge Pemrograman IoT: Sistem Kontrol Jarak Jauh (Node-RED + EMQX + Wokwi)

- **Nama:** Nuriatun Syalma
- **NIM:** 2410010128
- **Broker MQTT:** `broker.emqx.io` (Port `1883`)
- **Simulator:** Wokwi (ESP32)
- **Antarmuka:** Node-RED Dashboard

---

## 🔗 Link Project Wokwi Per Level

| Level | Deskripsi | Link Project Wokwi |
| --- | --- | --- |
| **Level 1 (Dasar)** | Monitoring suhu DHT22 & kontrol LED ON/OFF + status feedback | [Buka Project Wokwi Level 1](https://wokwi.com/projects/482036643459070977) |
| **Level 2 (Menengah)** | Penambahan kontrol kecerahan LED (PWM 0–255) & alarm suhu > 35°C | [Buka Project Wokwi Level 2](https://wokwi.com/projects/482066279723840513)) |
| **Level 3 (Lanjutan)** | Multi-aktuator (Buzzer & Servo) dengan mode otomatis (`AUTO`) & `MANUAL` | [Buka Project Wokwi Level 3](https://wokwi.com/projects/482067162024064001) |

---

## 🏗️ Arsitektur Sistem (Diagram Blok)

Sistem menerapkan komunikasi dua arah (*uplink* data sensor/status dan *downlink* perintah aktuator) melalui protokol MQTT:

```
+-----------------------------------+                       +-----------------------------------+
|      PERANGKAT IoT (WOKWI)        |                       |       NODE-RED DASHBOARD          |
|           ESP32 DevKit            |                       |         (Antarmuka User)          |
|                                   |                       |                                   |
|  [Sensor DHT22 (GPIO 15)] --------+---> Publish Suhu ---->|---> [Gauge Suhu & Alarm > 35°C]   |
|                                   |         & Alarm       |                                   |
|  [LED Merah (GPIO 2)] <-----------+--- Subscribe LED/PWM -|<--- [Switch LED & Slider PWM]     |
|       |                           |                       |                                   |
|       +---> Status Feedback ------+---> Publish Status -->|---> [Teks Status LED/Mode/Aktuator]|
|                                   |                       |                                   |
|  [Buzzer (GPIO 4)] <--------------+--- Subscribe Mode, ---|<--- [Switch Mode AUTO/MANUAL]     |
|  [Servo Motor (GPIO 13)] <--------+    Buzzer, & Servo    |<--- [Switch Buzzer & Slider Servo]|
+-----------------------------------+                       +-----------------------------------+
                  ^                                                           ^
                  |____________________ MQTT (Port 1883) _____________________|
                                        broker.emqx.io
```

---

## 📡 Daftar Topik MQTT (`iot/2410010128/..`)

| Level | Fungsi | Topik MQTT | Arah Komunikasi | Payload |
| --- | --- | --- | --- | --- |
| **1** | Data Suhu DHT22 | `iot/2410010128/sensor/suhu` | ESP32 → Node-RED | Nilai suhu (°C) tiap 5 detik |
| **1** | Kontrol LED ON/OFF | `iot/2410010128/aktuator/led` | Node-RED → ESP32 | `"ON"` / `"OFF"` |
| **1** | Feedback Status LED | `iot/2410010128/status/led` | ESP32 → Node-RED | `"ON"` / `"OFF"` |
| **2** | Kontrol Kecerahan LED | `iot/2410010128/aktuator/pwm` | Node-RED → ESP32 | Nilai integer `0` – `255` |
| **2** | Status Alarm Suhu | `iot/2410010128/alarm/suhu` | ESP32 → Node-RED | Pesan alarm saat suhu > 35°C, `"NORMAL"` saat kembali normal |
| **3** | Mode Sistem | `iot/2410010128/mode` | Node-RED → ESP32 | `"AUTO"` / `"MANUAL"` |
| **3** | Kontrol Buzzer | `iot/2410010128/aktuator/buzzer` | Node-RED → ESP32 | `"ON"` / `"OFF"` (aktif di mode `MANUAL`) |
| **3** | Kontrol Sudut Servo | `iot/2410010128/aktuator/servo` | Node-RED → ESP32 | Nilai sudut `0` – `180` (aktif di mode `MANUAL`) |
| **3** | Feedback Mode | `iot/2410010128/status/mode` | ESP32 → Node-RED | `"AUTO"` / `"MANUAL"` |
| **3** | Feedback Buzzer | `iot/2410010128/status/buzzer` | ESP32 → Node-RED | `"ON"` / `"OFF"` |
| **3** | Feedback Servo | `iot/2410010128/status/servo` | ESP32 → Node-RED | Sudut servo (derajat) |

---

## 🔌 Rangkaian & Library

| Komponen | Pin ESP32 | Keterangan |
| --- | --- | --- |
| DHT22 | GPIO 15 | VCC ke 3V3, GND ke GND |
| LED merah | GPIO 2 | Lewat resistor 220 Ω ke GND, dikendalikan PWM (LEDC) |
| Buzzer | GPIO 4 | Level 3 |
| Servo | GPIO 13 | Level 3 (V+ ke VIN) |

**Library Wokwi:** `PubSubClient`, `DHT sensor library`, `ESP32Servo` (Level 3).

**Pengaturan buzzer (Level 3):** di `sketch.ino` terdapat `#define BUZZER_PWM 1`. Nilai `1` membuat buzzer berbunyi (versi yang dikumpulkan), nilai `0` hanya dipakai untuk menguji logika dengan simulasi yang lebih ringan.

---

## 📸 Dokumentasi Pengujian Per Level

### 1. Level 1 (Dasar)

- **Pengujian:** Pembacaan suhu DHT22 setiap 5 detik dan kendali sakelar LED `ON`/`OFF` beserta umpan balik statusnya.
- **Bukti Screenshot (Serial Monitor Wokwi & Dashboard Node-RED):**

<img width="958" height="436" alt="Screenshot 2026-11-30 212537" src="https://github.com/user-attachments/assets/b408d33e-fbaa-4b21-98f2-56ab1a55f999" />


### 2. Level 2 (Menengah)

- **Pengujian:** Pengaturan intensitas cahaya LED menggunakan slider PWM (`0–255`) serta peringatan notifikasi merah dan status alarm saat suhu melebihi 35°C.
- **Bukti Screenshot (Serial Monitor Wokwi & Dashboard Node-RED):**

<img width="958" height="440" alt="Screenshot 2026-11-30 211752" src="https://github.com/user-attachments/assets/cbce126a-b52b-4728-9554-109b43891dad" />


### 3. Level 3 (Lanjutan / Bonus)

- **Pengujian:**
  * **Mode `AUTO`:** Saat suhu > 35°C, buzzer menyala otomatis dan servo bergerak ke 90° (ventilasi terbuka). Saat suhu ≤ 35°C, buzzer mati dan servo kembali ke 0°. Perintah manual dari dashboard diabaikan selama mode ini aktif, dan status aslinya dikirim kembali ke dashboard.
  * **Mode `MANUAL`:** Pengguna mengendalikan buzzer (`ON`/`OFF`) dan sudut servo (0°–180°) secara penuh melalui dashboard.
- **Bukti Screenshot (Serial Monitor Wokwi & Dashboard Node-RED):**

1. **Manual**

<img width="1600" height="730" alt="image" src="https://github.com/user-attachments/assets/94c22aa2-a0ce-426c-b8d7-7964ba6373a8" />


2. **Auto**

<img width="959" height="438" alt="Screenshot 2026-11-30 213910" src="https://github.com/user-attachments/assets/56921075-912b-4081-ac97-003c46770e97" />


---

## 🎥 Video Demo

Video demonstrasi (maksimal 2 menit): (https://drive.google.com/file/d/1ei7tIl_Cn14QB7lXmaTp6ZLwaygy4CxB/view?usp=sharing)

---

## 📁 Struktur Repositori

```
.
├── README.md
├── Challenge-IoT-2410010128-Level1/   (sketch.ino, diagram.json, libraries.txt, flow.json)
├── Challenge-IoT-2410010128-Level2/   (sketch.ino, diagram.json, libraries.txt, flow.json)
├── Challenge-IoT-2410010128-Level3/   (sketch.ino, diagram.json, libraries.txt, flow.json)
└── demonstrasi-challenge-2410010128.mp4
```

---

## 🛠️ Kendala yang Dihadapi & Solusinya

1. **Peringatan Node Sudah Ada Saat Import Flow ke Node-RED**
   - **Kendala:** Saat meng-import `flow.json`, muncul pesan *"Some of the nodes you are importing already exist in your workspace"* karena ID node yang sama sudah ada dari import sebelumnya.
   - **Solusi:** Memilih **Import copy** agar dibuat salinan dengan ID baru, memastikan flow masuk ke tab baru, lalu menekan **Deploy**.

2. **Kompilasi Wokwi Lama dan WiFi Tidak Tersambung**
   - **Kendala:** Wokwi lama di tahap *Compiling project...* (antrean build server paket gratis), dan Serial Monitor sempat hanya menampilkan `Connecting WiFi.....` terus-menerus.
   - **Solusi:** Menunggu kompilasi selesai, memakai `WiFi.begin("Wokwi-GUEST", "", 6)` dengan channel 6, lalu Stop dan Play ulang serta menonaktifkan ekstensi browser yang memblokir koneksi WebSocket Wokwi.

3. **Suhu DHT22 Tidak Berubah di Dashboard**
   - **Kendala:** Suhu di dashboard selalu menunjukkan 28.0 karena DHT22 di Wokwi hanya simulasi dengan nilai tetap.
   - **Solusi:** Mengklik komponen DHT22 saat simulasi berjalan lalu menggeser slider *Temperature*.

4. **Koneksi MQTT Sering Terputus dan Program Berhenti Merespons**
   - **Kendala:** Log menampilkan `Connecting MQTT...` berulang. Fungsi `reconnect()` memakai loop `while` yang memblokir seluruh program sehingga pembacaan suhu dan logika mode `AUTO` ikut terhenti.
   - **Solusi:** Mengubah `reconnect()` menjadi non-blocking (satu percobaan tiap 5 detik) dan menaikkan keepalive menjadi 3600 detik dengan `client.setKeepAlive(3600)`, sehingga mode `AUTO` tetap berjalan walau MQTT sedang putus.

5. **Simulasi Wokwi Berjalan Sangat Lambat (3–10%)**
   - **Kendala:** Perubahan suhu butuh waktu lama untuk terbaca sehingga mode `AUTO` terlihat tidak bereaksi. Penyebabnya adalah gelombang PWM berfrekuensi tinggi (LED dan buzzer) serta perekaman layar yang berjalan bersamaan.
   - **Solusi:** Menurunkan frekuensi PWM LED dan buzzer menjadi 1 kHz, mempercepat pengecekan suhu mode `AUTO` menjadi 0,5 detik (publish tetap 5 detik), menghentikan perekaman saat menguji, dan menambahkan saklar `BUZZER_PWM` untuk uji logika yang ringan. Pada video, bagian menunggu dipotong saat mengedit.

6. **Sinkronisasi Mode (`AUTO`/`MANUAL`) Setelah Simulasi Di-restart**
   - **Kendala:** Setiap simulasi dijalankan ulang, ESP32 kembali ke mode `MANUAL`, sedangkan dashboard bisa tertinggal pada posisi lain sehingga logika otomatis belum berjalan.
   - **Solusi:** Menunggu status `Mode` di grup *Status Sistem* menunjukkan kondisi sebenarnya, lalu men-*toggle* switch **Mode (`AUTO / MANUAL`)** agar topik `iot/2410010128/mode` terkirim kembali. Kondisi aktual selalu dibaca dari topik `status/*`.

7. **Konflik Channel PWM antara LED, Buzzer, dan Servo**
   - **Kendala:** `ESP32Servo` dan LEDC memakai pool channel/timer yang sama sehingga berpotensi bentrok.
   - **Solusi:** LED dan buzzer memakai channel terpisah (4 dan 6) pada core 2.x, serta `ESP32PWM::allocateTimer(0)` dipanggil untuk servo. Kode dibuat kompatibel dengan core ESP32 versi 2.x dan 3.x.

8. **Perubahan Flow Belum Berdampak di Dashboard**
   - **Kendala:** Perubahan node di editor Node-RED belum terlihat di antarmuka (node ditandai titik biru).
   - **Solusi:** Menekan tombol **Deploy** setiap kali mengubah flow sebelum menguji dashboard.
