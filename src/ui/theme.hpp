#pragma once
// Tema (warna/rounding/padding) dan pemuatan font teks + ikon.
namespace sr {

// Muat font teks (DejaVu Sans) dan merge glyph ikon Font Awesome.
// Bila file tidak ada, pakai font default ImGui (fallback).
void loadFonts();

// Terapkan gaya gelap/terang. Panggil ulang setiap kali tema berubah.
void applyTheme(bool dark);

} // namespace sr
