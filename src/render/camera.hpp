#pragma once
// Kamera 2D ortografis: pan (geser) dan zoom berpusat di kursor.
// Koordinat dunia = satuan grid (0..W, 0..H). Sumbu Y dunia menghadap ke bawah.

namespace sr {

class Camera2D {
public:
    // panX/panY: posisi layar (piksel) dari titik dunia (0,0).
    // zoom: piksel per satuan grid.
    float panX = 0.0f;
    float panY = 0.0f;
    float zoom = 8.0f;

    // Geser kamera sebesar delta piksel.
    void panPixels(float dxPixels, float dyPixels) {
        panX += dxPixels;
        panY += dyPixels;
    }

    // Zoom berpusat di posisi kursor (sx, sy) dalam piksel layar.
    void zoomAt(float sx, float sy, float scroll, float minZoom, float maxZoom) {
        float factor = 1.0f + scroll * 0.1f;
        if (factor <= 0.0f) factor = 0.1f;
        float newZoom = zoom * factor;
        if (newZoom < minZoom) newZoom = minZoom;
        if (newZoom > maxZoom) newZoom = maxZoom;
        // Jaga titik dunia di bawah kursor tetap.
        float wx = (sx - panX) / zoom;
        float wy = (sy - panY) / zoom;
        panX = sx - wx * newZoom;
        panY = sy - wy * newZoom;
        zoom = newZoom;
    }

    // Isi matriks view-proj 4x4 (column-major, siap untuk glUniformMatrix4fv).
    void buildViewProj(float* m, int viewW, int viewH) const {
        const float vw = (float)(viewW > 0 ? viewW : 1);
        const float vh = (float)(viewH > 0 ? viewH : 1);
        m[0]  = 2.0f * zoom / vw;  m[1]  = 0.0f;               m[2]  = 0.0f; m[3]  = 0.0f;
        m[4]  = 0.0f;              m[5]  = -2.0f * zoom / vh;  m[6]  = 0.0f; m[7]  = 0.0f;
        m[8]  = 0.0f;              m[9]  = 0.0f;               m[10] = 1.0f; m[11] = 0.0f;
        m[12] = 2.0f * panX / vw - 1.0f;
        m[13] = 1.0f - 2.0f * panY / vh;
        m[14] = 0.0f;
        m[15] = 1.0f;
    }
};

} // namespace sr
