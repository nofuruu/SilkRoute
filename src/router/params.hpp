#pragma once
#include <string>

#include "router/router.hpp"

namespace sr {

// Memuat RouterParams dari file JSON (lihat format ml_training/best_params.json).
// Kunci yang tidak ada memakai nilai default RouterParams.
// Objek parameter boleh berada di top-level atau di dalam objek "params".
// Bila file tidak ada atau JSON rusak, mengembalikan default dan mengisi *err
// dengan pesan yang jelas (tidak crash). *err kosong berarti berhasil.
RouterParams loadParams(const std::string& jsonPath, std::string* err = nullptr);

} // namespace sr
