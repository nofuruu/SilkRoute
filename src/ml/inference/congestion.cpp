#include "ml/inference/congestion.hpp"

#include "ml/heatmap.hpp"

#include <cstddef>
#include <cstdint>
#include <memory>
#include <string>
#include <vector>

#ifdef SILKROUTE_HAVE_ONNX
#include <onnxruntime_cxx_api.h>
#endif

namespace sr {

struct CongestionModel::Impl {
#ifdef SILKROUTE_HAVE_ONNX
    Ort::Env env{ORT_LOGGING_LEVEL_WARNING, "silkroute"};
    Ort::SessionOptions opts;
    std::unique_ptr<Ort::Session> session;
    Ort::AllocatorWithDefaultOptions allocator;
    std::string inputName;
    std::string outputName;

    Impl() {
        opts.SetIntraOpNumThreads(1);
        opts.SetGraphOptimizationLevel(GraphOptimizationLevel::ORT_ENABLE_ALL);
    }
#endif
};

CongestionModel::CongestionModel() : impl_(new Impl()) {}
CongestionModel::~CongestionModel() { delete impl_; }

static void setErr(std::string* err, const std::string& msg) {
    if (err) *err = msg;
}

bool CongestionModel::load(const std::string& onnxPath, std::string* err) {
    loaded_ = false;
#ifdef SILKROUTE_HAVE_ONNX
    try {
        impl_->session = std::make_unique<Ort::Session>(impl_->env, onnxPath.c_str(),
                                                        impl_->opts);
        Ort::AllocatedStringPtr in = impl_->session->GetInputNameAllocated(0, impl_->allocator);
        Ort::AllocatedStringPtr out =
            impl_->session->GetOutputNameAllocated(0, impl_->allocator);
        impl_->inputName = in.get();
        impl_->outputName = out.get();
        loaded_ = true;
        return true;
    } catch (const std::exception& e) {
        setErr(err, "gagal memuat model ONNX '" + onnxPath + "': " + e.what());
        return false;
    }
#else
    setErr(err, "dibangun tanpa ONNX Runtime; inference dimatikan");
    (void)onnxPath;
    return false;
#endif
}

bool CongestionModel::predict(const Board& b, int gw, int gh,
                              std::vector<float>& out, std::string* err) {
    if (!loaded_) {
        setErr(err, "model belum dimuat");
        return false;
    }
    if (gw <= 0 || gh <= 0) {
        setErr(err, "ukuran grid tidak valid");
        return false;
    }
    const std::vector<float> pin = pinDensityHeatmap(b, gw, gh);
    const std::vector<float> bbox = netBboxHeatmap(b, gw, gh);
    const size_t plane = (size_t)gw * gh;
    std::vector<float> input(2 * plane);
    for (size_t i = 0; i < plane; ++i) {
        input[i] = pin[i];
        input[plane + i] = bbox[i];
    }
    out.assign(plane, 0.f);

#ifdef SILKROUTE_HAVE_ONNX
    try {
        const int64_t shape[4] = {1, 2, (int64_t)gh, (int64_t)gw};
        Ort::MemoryInfo mem = Ort::MemoryInfo::CreateCpu(OrtArenaAllocator, OrtMemTypeDefault);
        Ort::Value tensor = Ort::Value::CreateTensor<float>(
            mem, input.data(), input.size(), shape, 4);
        const char* inNames[] = {impl_->inputName.c_str()};
        const char* outNames[] = {impl_->outputName.c_str()};
        std::vector<Ort::Value> outputs =
            impl_->session->Run(Ort::RunOptions{nullptr}, inNames, &tensor, 1, outNames, 1);
        if (outputs.empty() || !outputs[0].IsTensor()) {
            setErr(err, "output ONNX bukan tensor");
            return false;
        }
        Ort::TensorTypeAndShapeInfo info = outputs[0].GetTensorTypeAndShapeInfo();
        const size_t n = info.GetElementCount();
        if (n != plane) {
            setErr(err, "ukuran output model tidak cocok: " + std::to_string(n) +
                            " != " + std::to_string(plane));
            return false;
        }
        const float* data = outputs[0].GetTensorData<float>();
        for (size_t i = 0; i < plane; ++i) {
            float v = data[i];
            if (v < 0.f) v = 0.f;
            if (v > 1.f) v = 1.f;
            out[i] = v;
        }
        return true;
    } catch (const std::exception& e) {
        setErr(err, std::string("inference ONNX gagal: ") + e.what());
        return false;
    }
#else
    setErr(err, "dibangun tanpa ONNX Runtime; inference dimatikan");
    return false;
#endif
}

} // namespace sr
