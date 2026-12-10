#pragma once
// Inference prediktor kemacetan (ONNX Runtime). Bila dibangun tanpa ONNX,
// load() mengembalikan false dan router tetap berjalan dengan bias nol.
#include <string>
#include <vector>

#include "core/board.hpp"

namespace sr {

class CongestionModel {
public:
    CongestionModel();
    ~CongestionModel();
    CongestionModel(const CongestionModel&) = delete;
    CongestionModel& operator=(const CongestionModel&) = delete;

    // Muat model ONNX. Mengembalikan false + pesan jelas bila gagal.
    bool load(const std::string& onnxPath, std::string* err = nullptr);
    bool loaded() const { return loaded_; }

    // Hitung heatmap kemacetan kasar gw*gh (0..1) dari fitur board.
    bool predict(const Board& b, int gw, int gh, std::vector<float>& out,
                 std::string* err = nullptr);

private:
    struct Impl;
    Impl* impl_ = nullptr;
    bool loaded_ = false;
};

} // namespace sr
