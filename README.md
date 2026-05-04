# Envyy Coffee Smart Cafe - Implementasi Struktur Data & Algoritma

Proyek ini adalah implementasi sistem manajemen Cafe (BrewTech Smart Cafe) yang kompleks dan fungsional. Proyek tidak hanya berjalan di CLI, tetapi dibangun menjadi sebuah **Single-threaded HTTP Server murni menggunakan Socket API C++** yang menyediakan RESTful API untuk frontend aplikasi cafe.

## Kriteria Tugas yang Telah Terpenuhi

### 1. Implementasi STACK & ANTRIAN (Real World Case, Tanpa Fungsi Instan)
Proyek ini mengimplementasikan struktur data manual menggunakan *Linked List* murni (tidak menggunakan `std::stack` atau `std::queue` bawaan C++).
*   **QUEUE (Antrian - FIFO)**: Terdapat di `queue.h`.
    *   **Kasus Dunia Nyata**: Digunakan untuk menampung pesanan pelanggan yang masuk (Order Queue). Ketika pesanan dicheckout pelanggan, pesanan akan masuk ke dalam antrian sebelum disebarkan ke para Barista yang bertugas.
*   **STACK (Tumpukan - LIFO)**: Terdapat di `stack.h`.
    *   **Kasus Dunia Nyata**: Digunakan untuk fitur **Undo (Batalkan Pesanan)**. Sistem melacak tindakan pesanan menggunakan tumpukan histori. Jika ada pesanan yang salah dibuat, Barista atau Kasir dapat membatalkannya (pop dari tumpukan terakhir).

### 2. Algoritma Divide & Conquer (D&C)
Algoritma ini diimplementasikan untuk melakukan pemecahan masalah dengan membagi data menjadi dua bagian rekursif:
*   **Kasus 1 - Merge Sort (Pengurutan Pesanan)**: Diimplementasikan fungsi `mergeSort` secara manual untuk mengurutkan *array* pesanan berdasarkan ID atau Nomor Pesanan sehingga selalu tampil terurut sempurna di Dashboard meskipun ada pesanan yang diproses atau dibatalkan.
*   **Kasus 2 - Load Balancing Distribusi Order (`dcDistribute`)**: Ketika banyak pesanan masuk sekaligus, sistem menggunakan D&C untuk membagi-bagi (split array di tengah) pesanan ke beberapa Barista secara rekursif hingga menemukan Barista yang paling "menganggur" (least-loaded).

### 3. Algoritma Paralel (Multithreading)
Meskipun web server berjalan *single-threaded*, bagian perhitungan data dipecah secara paralel menggunakan `std::thread` dari C++ modern.
*   **Pembahasan & Kasus (Laporan Pendapatan)**: Fitur `/api/stats` digunakan oleh manajer cafe untuk melihat ringkasan (Total Order, Proses, Selesai, dan Revenue Pendapatan). Ketika pesanan telah mencapai puluhan ribu, melakukan iterasi akan memperlambat response server. Algoritma paralel memecah memori (Order Store) menjadi beberapa *chunk*, mendelegasikan perhitungan setiap *chunk* ke dalam **Thread Berbeda**, lalu menggabungkan total perhitungannya dengan *thread-safe* `std::mutex`.

### 4. Kreativitas, Keunikan & Kompleksitas
*   **Bukan Aplikasi CLI Biasa**: Ini adalah HTTP REST Server C++. Backend berinteraksi langsung dengan Browser melalui protokol HTTP murni buatan sendiri.
*   **Penerapan Konsep Bisnis Nyata**: Menangani alur bisnis nyata (Pelanggan -> Antrian Sistem -> Load Balancer D&C -> Barista -> Proses Paralel Rekap Pendapatan).
*   **Manajemen Memori Pointers**: Manajemen linked-list (Queue & Stack) dilakukan dengan sangat rapi untuk mencegah kebocoran memori (memory leak).

---

## Cara Menjalankan Server

Karena menggunakan raw C++ socket:

**Windows (Menggunakan MSYS2 UCRT64):**
1. Buka terminal **MSYS2 UCRT64**.
2. Arahkan ke direktori `backend` proyek ini.
3. Gunakan `make` untuk mengkompilasi dengan cepat (jika tersedia), atau kompilasi manual:
```bash
make
# ATAU manual:
g++ -std=c++17 -O2 -Wall -o cafe_server main.cpp -lws2_32
```
4. Jalankan server:
```bash
./cafe_server.exe
```

**Linux / macOS:**
```bash
make
# ATAU manual:
g++ -std=c++17 -O2 -Wall -o cafe_server main.cpp
./cafe_server
```

Server akan aktif dan merespons pada port `http://localhost:8080`.
