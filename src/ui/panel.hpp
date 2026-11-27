#pragma once
// Panel ImGui: toggle layer, tombol Route/Batal, status routing, metrik frame,
// dan penghitung rebuild buffer.
#include <string>

namespace sr {

enum class RouteStatus { Idle, Running, Done, Cancelled, Failed };

struct PanelState {
    bool showTop = true;
    bool showBottom = true;

    float lastFrameMs = 0.0f;
    float avgFrameMs = 0.0f;

    int rebuildCount = 0;
    int frameCount = 0;

    // Statistik board + routing
    int boardW = 0, boardH = 0, netCount = 0;
    int vias = 0;
    int length = 0;
    int overused = 0;
    bool routed = false;
    float zoom = 1.0f;

    // Mode kecepatan (0 Cepat, 1 Seimbang, 2 Optimal) + waktu routing.
    int modeIndex = 1;
    double routeMs = 0.0;

    // Routing di worker thread (task3)
    RouteStatus status = RouteStatus::Idle;
    bool running = false;
    int iteration = 0;
    int progressOverused = 0;
    int progressRouted = 0;
    bool verifyOk = false;
    std::string verifyMsg;

    // Aksi dari tombol; dibaca lalu direset oleh gui_main.
    bool requestRoute = false;
    bool requestCancel = false;
};

class Panel {
public:
    Panel();
    // Menggambar panel; mengubah st.showTop/showBottom dan flag request*.
    void render(const std::string& version, PanelState& st);

private:
    float lastFrameMs_ = 0.0f;
};

} // namespace sr
