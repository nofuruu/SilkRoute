#pragma once
// Dialog file native OS (Windows/Linux/macOS) untuk Open/Save. Mengembalikan
// path yang dipilih, atau string kosong bila user membatalkan / dialog tidak
// tersedia. Tidak punya dependensi ImGui; aman dipanggil dari event UI.
#include <string>

namespace sr {

// `filter` memakai format pipe: "Deskripsi (*.ext)|*.ext|All files (*.*)|*.*".
std::string nativeOpenFileDialog(const char* title, const char* filter,
                                 const char* defaultExt = nullptr,
                                 const char* initialPath = nullptr);

std::string nativeSaveFileDialog(const char* title, const char* filter,
                                 const char* defaultExt = nullptr,
                                 const char* initialPath = nullptr);

} // namespace sr
