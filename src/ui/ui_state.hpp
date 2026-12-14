#pragma once
// State bersama untuk seluruh panel UI. Hanya data; tidak menyentuh core/router.
#include <string>
#include <vector>

#include "core/board.hpp"
#include "render/board_style.hpp"
#include "router/router.hpp"
#include "ui/recent_files.hpp"

namespace sr {

enum class RouteStatus { Idle, Running, Done, Cancelled, Failed };

// Alat aktif di kanvas.
enum class ToolMode { Select, Place, ManualRoute, Text, Shape };

struct UiState {
    // Layer yang ditampilkan (maks. 4 di GUI)
    bool showLayer[4] = {true, true, true, true};
    float layerOpacity[4] = {1.0f, 1.0f, 1.0f, 1.0f};
    float layerColor[4][3] = {};
    bool hasLayerColor[4] = {};
    float netColorEdit[3] = {1.0f, 0.85f, 0.35f};
    bool netColorIsAuto = true;
    bool requestSetNetColor = false;

    // Metrik frame
    float lastFrameMs = 0.0f;
    float avgFrameMs = 0.0f;
    int rebuildCount = 0;
    int frameCount = 0;

    // Statistik board + routing
    int boardW = 0, boardH = 0, netCount = 0;
    int pinCount = 0;
    int multiPinNets = 0;
    int singlePinNets = 0;   // net dengan <2 pin: tidak dirutekan router
    std::string capacityWarn;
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
    std::vector<NetFailure> failures;   // net bermasalah dari routing terakhir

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
    bool requestClearRoutes = false; // hapus semua rute hasil auto-route
    bool requestRetryRoute = false;  // hapus rute lalu route ulang
    int autoRouted = 0;              // net non-locked yang punya rute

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
    int requestZoomNet = -1;   // minta kamera fokus ke bbox net ini

    // Menu
    bool requestResetLayout = false;
    bool requestFit = true; // minta kamera fit ke seluruh board
    bool showNav = true;
    bool showRouting = false; // kontrol routing dipindah ke Nav
    bool showBoard = true;
    bool showStatus = true;

    // Alat kanvas
    ToolMode tool = ToolMode::Select;
    int placeKind = 0;       // indeks ComponentKind
    int placeRotation = 0;   // 0/90/180/270
    int paletteCategory = 0; // 0 semua, 1 pasif, 2 aktif
    float paletteBarH = 62.0f;
    int selectedComponent = -1;
    int hoverComponent = -1;
    bool requestDeleteComponent = false;
    bool requestDeleteSelection = false;
    bool requestRotateComponent = false;
    bool requestSetPinNet = false;
    int setPinNetComp = -1;
    int setPinNetPin = -1;
    char setPinNetName[128] = "";

    // Manual routing (pin -> waypoint -> pin)
    bool manualActive = false;
    int manualNet = -1;
    int manualLayer = 0;
    std::vector<GridPt> manualPoints;
    bool requestManualCancel = false;

    // Anotasi: teks & geometri
    char textValue[128] = "TEXT";
    float textSize = 1.0f;      // tinggi huruf teks baru (sel grid)
    int shapeKind = 0;          // 0 Rect, 1 Circle, 2 Line
    bool shapeFilled = false;
    int selectedAnnotation = -1; // >=0: indeks teks, <0: indeks shape = -2 - value
    bool requestDeleteAnnotation = false;

    // Layar awal + template
    bool showWelcome = false;
    bool booting = true;         // true = splash/loading nyata sebelum launcher
    float bootProgress = 0.0f;
    const char* bootMsg = "Menyiapkan aplikasi...";
    int templateIndex = 1;       // indeks boardTemplates()
    int welcomeW = 100, welcomeH = 70;

    // Tampilan jalur & manajemen wiring
    BoardSkin skin = BoardSkin::Protoboard; // Protoboard ikut tema; PCB
    bool showGrid = true;
    float trackWidth = 0.22f;    // lebar visual jalur (fraksi sel grid)
    int ruleTrackWidth = 1;      // lebar tembaga nyata (sel)
    int ruleClearance = 0;       // jarak minimum antar-net (sel)
    bool drcRan = false;
    bool drcOk = true;
    std::string drcMsg;
    std::string drcDetail;
    int drcViolations = 0;
    bool showNetLabels = true;   // label nama net di kanvas
    bool showComponentLabels = true; // label ref komponen di kanvas
    bool showRatlines = true;    // garis putus-putus koneksi belum dirutekan
    bool requestClearNetRoute = false;
    bool requestUnlockNet = false;

    bool showMergeConfirm = false;
    int mergeComp = -1;
    int mergePin = -1;
    int mergeFromNet = -1;
    std::string mergeTargetNet;

    // Tema & bahasa
    bool darkTheme = true;
    bool themeDirty = true;
    int langIndex = 1; // 0 Bahasa Indonesia, 1 English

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
    int newW = 100, newH = 70, newNets = 150, newSeed = 7, newLayers = 2;
    char ioPath[512] = "";
    std::string ioError;
    std::string boardFile;
    std::string recentOpenPath;
    RecentFiles recent;
    bool boardDirty = false;
    bool requestBoardChanged = false; // board dimutasi panel; minta rebuild renderer
};

} // namespace sr
