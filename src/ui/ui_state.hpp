#pragma once
// State bersama untuk seluruh panel UI. Hanya data; tidak menyentuh core/router.
#include <string>

namespace sr {

enum class RouteStatus { Idle, Running, Done, Cancelled, Failed };

struct UiState {
    // Layer yang ditampilkan
    bool showTop = true;
    bool showBottom = true;
    float topOpacity = 1.0f;
    float bottomOpacity = 1.0f;

    // Metrik frame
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

    // Routing di worker thread
    RouteStatus status = RouteStatus::Idle;
    bool running = false;
    int iteration = 0;
    int progressOverused = 0;
    int progressRouted = 0;
    bool verifyOk = false;
    std::string verifyMsg;

    // Feedback animasi (Fase 4)
    int maxIter = 40;
    float dispIter = 0.0f;       // iterasi terinterpolasi halus
    double routeElapsed = 0.0;   // detik sejak routing mulai
    double now = 0.0;            // waktu frame (glfwGetTime)
    std::string toastMsg;
    double toastUntil = 0.0;
    int toastKind = 0;           // 0 info, 1 ok, 2 gagal, 3 batal

    // Aksi dari tombol; dibaca lalu direset oleh gui_main.
    bool requestRoute = false;
    bool requestCancel = false;

    // Undo/redo placement
    bool canUndo = false;
    bool canRedo = false;
    bool requestUndo = false;
    bool requestRedo = false;

    // Kanvas: rect dalam koordinat layar logis ImGui (top-left).
    float canvasX = 0.0f, canvasY = 0.0f, canvasW = 0.0f, canvasH = 0.0f;
    bool canvasHovered = false;

    // Sel di bawah kursor (dihitung gui_main), -1000000 bila tak valid.
    int hoverCellX = -1000000, hoverCellY = -1000000;

    // Net terpilih / hover (dipakai board list + highlight kanvas).
    int selectedNet = -1;
    int hoverNet = -1;

    // Menu
    bool requestResetLayout = false;
    bool requestFit = true; // minta kamera fit ke seluruh board
    bool showRouting = true;
    bool showBoard = true;
    bool showStatus = true;

    // Tema
    bool darkTheme = true;
    bool themeDirty = true;

    // File I/O (dihubungkan pada Fase 5)
    bool requestNew = false;
    bool requestOpen = false;
    bool requestSave = false;
    bool requestSaveAs = false;
    bool requestExportSvg = false;

    // Dialog file / status dokumen
    bool showNewBoard = false;
    bool showOpenBoard = false;
    bool showSaveAs = false;
    bool showExportSvg = false;
    int newW = 100, newH = 70, newNets = 150, newSeed = 7;
    char ioPath[512] = "";
    std::string ioError;
    std::string boardFile;
    bool boardDirty = false;
};

} // namespace sr
