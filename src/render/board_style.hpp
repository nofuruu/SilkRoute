#pragma once
// Palet tampilan board. Protoboard mengikuti tema terang/gelap; PCB selalu
// memakai solder mask hijau agar hasil terlihat seperti papan PCB sungguhan.
namespace sr {

enum class BoardSkin { Protoboard, Pcb };

struct BoardPalette {
    float workspace[3];
    float boardFill[3];
    float boardEdge[3];
    float gridMinor[3];
    float gridMajor[3];
    float trackTop[3];
    float trackBottom[3];
    float trackOutline[3];
    float pad[3];
    float via[3];
    float silk[3];
    float silkDim[3];
    float componentFill[3];
    float accent[3];
    float hole[3];
};

inline const char* boardSkinName(BoardSkin skin) {
    return skin == BoardSkin::Pcb ? "PCB" : "Protoboard";
}

inline void layerCopperColor(const BoardPalette& p, int layer, int layers,
                             float out[3]) {
    if (layers <= 2) {
        const float* c = (layer == 0) ? p.trackTop : p.trackBottom;
        out[0] = c[0]; out[1] = c[1]; out[2] = c[2];
        return;
    }
    if (layer == 0) {
        out[0] = p.trackTop[0]; out[1] = p.trackTop[1]; out[2] = p.trackTop[2];
    } else if (layer == layers - 1) {
        out[0] = p.trackBottom[0]; out[1] = p.trackBottom[1]; out[2] = p.trackBottom[2];
    } else if (layer == 1) {
        out[0] = 0.36f; out[1] = 0.74f; out[2] = 0.44f;
    } else {
        out[0] = 0.78f; out[1] = 0.55f; out[2] = 0.86f;
    }
}

inline BoardPalette boardPalette(BoardSkin skin, bool dark) {
    if (skin == BoardSkin::Pcb) {
        return BoardPalette{
            {0.055f, 0.064f, 0.074f}, // workspace
            {0.035f, 0.275f, 0.155f}, // boardFill (solder mask hijau)
            {0.015f, 0.150f, 0.082f}, // boardEdge
            {0.760f, 0.940f, 0.820f}, // gridMinor
            {0.820f, 0.980f, 0.870f}, // gridMajor
            {0.800f, 0.555f, 0.225f}, // trackTop (copper)
            {0.170f, 0.500f, 0.420f}, // trackBottom
            {0.015f, 0.095f, 0.055f}, // trackOutline
            {0.870f, 0.710f, 0.310f}, // pad
            {0.900f, 0.760f, 0.340f}, // via
            {0.930f, 0.945f, 0.900f}, // silk
            {0.660f, 0.780f, 0.700f}, // silkDim
            {0.025f, 0.195f, 0.115f}, // componentFill
            {1.000f, 0.820f, 0.350f}, // accent
            {0.020f, 0.070f, 0.040f}, // hole
        };
    }
    if (dark) {
        return BoardPalette{
            {0.070f, 0.076f, 0.088f},
            {0.118f, 0.130f, 0.152f},
            {0.380f, 0.450f, 0.560f},
            {0.660f, 0.710f, 0.780f},
            {0.720f, 0.780f, 0.860f},
            {0.930f, 0.320f, 0.330f},
            {0.340f, 0.560f, 1.000f},
            {0.035f, 0.045f, 0.058f},
            {0.850f, 0.720f, 0.300f},
            {0.960f, 0.850f, 0.100f},
            {0.620f, 0.790f, 1.000f},
            {0.420f, 0.590f, 0.820f},
            {0.165f, 0.195f, 0.245f},
            {1.000f, 0.820f, 0.350f},
            {0.090f, 0.100f, 0.120f},
        };
    }
    return BoardPalette{
        {0.865f, 0.860f, 0.845f},
        {0.960f, 0.950f, 0.925f},
        {0.520f, 0.550f, 0.600f},
        {0.420f, 0.460f, 0.520f},
        {0.420f, 0.460f, 0.520f},
        {0.800f, 0.200f, 0.220f},
        {0.150f, 0.380f, 0.780f},
        {0.190f, 0.170f, 0.150f},
        {0.700f, 0.520f, 0.100f},
        {0.850f, 0.650f, 0.050f},
        {0.170f, 0.330f, 0.540f},
        {0.330f, 0.430f, 0.580f},
        {0.820f, 0.810f, 0.780f},
        {0.700f, 0.450f, 0.080f},
        {0.120f, 0.120f, 0.120f},
    };
}

} // namespace sr
