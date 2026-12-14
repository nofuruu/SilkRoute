#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <cctype>
#include <cfloat>
#include <cmath>
#include <algorithm>
#include <filesystem>
#include <fstream>
#include <string>
#include <chrono>
#include <atomic>
#include <memory>
#include <mutex>
#include <thread>
#include <unordered_set>
#include <vector>

#include <glad/gl.h>
#include <GLFW/glfw3.h>
#include <imgui.h>
#include <backends/imgui_impl_glfw.h>
#include <backends/imgui_impl_opengl3.h>

#include "core/board.hpp"
#include "core/commands/command_stack.hpp"
#include "core/commands/component_commands.hpp"
#include "core/commands/move_pin_command.hpp"
#include "core/components/component.hpp"
#include "core/components/manual_route.hpp"
#include "core/generator.hpp"
#include "core/io/board_io.hpp"
#include "core/io/svg.hpp"
#include "core/templates.hpp"
#include "core/verify.hpp"
#include "router/router.hpp"
#include "ui/app_ui.hpp"
#include "ui/nav_panel.hpp"
#include "ui/routing_panel.hpp"
#include "ui/board_panel.hpp"
#include "ui/canvas_panel.hpp"
#include "ui/file_dialogs.hpp"
#include "ui/status_bar.hpp"
#include "ui/ui_state.hpp"
#include "ui/theme.hpp"
#include "ui/i18n.hpp"
#include "ui/welcome.hpp"
#include "render/renderer.hpp"
#include "render/camera.hpp"
#include "render/board_renderer.hpp"
#include "render/component_renderer.hpp"
#include "render/overlay_renderer.hpp"

using namespace sr;

namespace {

struct RouteJob {
    std::mutex mtx;
    Board snapshot;              // salinan board (parsial/final) untuk dirender
    bool hasUpdate = false;
    bool running = false;
    bool finished = false;
    bool cancelled = false;
    RouteProgress progress;
    RouteStats stats;
    VerifyResult verifyResult;
};

// Indeks spasial sederhana: sel/pin -> indeks net untuk hit-test O(1).
struct BoardIndex {
    int w = 0, h = 0, layers = 0;
    std::vector<int> cell; // w*h*layers
    std::vector<int> pin;  // w*h

    void build(const Board& b) {
        w = b.w;
        h = b.h;
        layers = b.layers;
        cell.assign((size_t)w * h * layers, -1);
        pin.assign((size_t)w * h, -1);
        for (int n = 0; n < (int)b.nets.size(); ++n) {
            for (const auto& c : b.nets[n].route) {
                if (c.x < 0 || c.y < 0 || c.x >= w || c.y >= h || c.l < 0 || c.l >= layers)
                    continue;
                cell[(size_t)c.l * w * h + (size_t)c.y * w + c.x] = n;
            }
            for (const auto& p : b.nets[n].pins) {
                if (p.x < 0 || p.y < 0 || p.x >= w || p.y >= h) continue;
                pin[(size_t)p.y * w + p.x] = n;
            }
        }
    }

    int netAtAny(int x, int y) const {
        if (x < 0 || y < 0 || x >= w || y >= h) return -1;
        const int p = pin[(size_t)y * w + x];
        if (p >= 0) return p;
        for (int l = 0; l < layers; ++l) {
            const int n = cell[(size_t)l * w * h + (size_t)y * w + x];
            if (n >= 0) return n;
        }
        return -1;
    }
};

// Layout ImGui disimpan per-user, bukan di folder instalasi (Program Files
// biasanya read-only untuk user biasa).
std::string uiLayoutPath() {
    namespace fs = std::filesystem;
    fs::path dir;
#if defined(_WIN32)
    if (const char* appdata = std::getenv("APPDATA")) dir = fs::path(appdata) / "Silkroute";
#elif defined(__APPLE__)
    if (const char* home = std::getenv("HOME"))
        dir = fs::path(home) / "Library" / "Application Support" / "Silkroute";
#else
    const char* xdg = std::getenv("XDG_CONFIG_HOME");
    const char* home = std::getenv("HOME");
    if (xdg && *xdg) dir = fs::path(xdg) / "silkroute";
    else if (home) dir = fs::path(home) / ".config" / "silkroute";
#endif
    if (!dir.empty()) {
        std::error_code ec;
        fs::create_directories(dir, ec);
        if (!ec) return (dir / "imgui.ini").string();
    }
    return "imgui.ini";
}

} // namespace

int main(int argc, char** argv) {
    int runFrames = -1;
    bool autoRoute = false;
    const char* shotPath = nullptr;
    int selectNet = -1;
    bool selftestUi = false;
    bool selftestNav = false;
    bool forceWelcome = false;
    bool demoAnnotations = false;
    int skinArg = -1;       // 0 Protoboard, 1 PCB
    int gridArg = -1;       // 0 off, 1 on
    int themeArg = -1;      // 0 terang, 1 gelap
    int layersArg = -1;     // uji GUI 4 layer (headless)
    std::string templateArg;
    for (int i = 1; i < argc; ++i) {
        if (std::strcmp(argv[i], "--frames") == 0 && i + 1 < argc) {
            runFrames = std::atoi(argv[++i]);
        } else if (std::strcmp(argv[i], "--shot") == 0 && i + 1 < argc) {
            shotPath = argv[++i];
        } else if (std::strcmp(argv[i], "--autoroute") == 0) {
            autoRoute = true;
        } else if (std::strcmp(argv[i], "--template") == 0 && i + 1 < argc) {
            templateArg = argv[++i];
        } else if (std::strcmp(argv[i], "--select-net") == 0 && i + 1 < argc) {
            selectNet = std::atoi(argv[++i]);
        } else if (std::strcmp(argv[i], "--skin") == 0 && i + 1 < argc) {
            std::string s = argv[++i];
            for (char& ch : s) ch = (char)std::tolower((unsigned char)ch);
            skinArg = (s == "pcb" || s == "hijau") ? 1 : 0;
        } else if (std::strcmp(argv[i], "--no-grid") == 0) {
            gridArg = 0;
        } else if (std::strcmp(argv[i], "--grid") == 0) {
            gridArg = 1;
        } else if (std::strcmp(argv[i], "--light") == 0) {
            themeArg = 0;
        } else if (std::strcmp(argv[i], "--dark") == 0) {
            themeArg = 1;
        } else if (std::strcmp(argv[i], "--selftest-ui") == 0) {
            selftestUi = true;
        } else if (std::strcmp(argv[i], "--selftest-nav") == 0) {
            selftestNav = true;
        } else if (std::strcmp(argv[i], "--welcome") == 0) {
            forceWelcome = true;
        } else if (std::strcmp(argv[i], "--demo-annotations") == 0) {
            demoAnnotations = true;
        } else if (std::strcmp(argv[i], "--layers") == 0 && i + 1 < argc) {
            layersArg = std::atoi(argv[++i]);
        }
    }

    if (!glfwInit()) {
        std::fprintf(stderr, "Failed to init GLFW\n");
        return 1;
    }

    glfwWindowHint(GLFW_CONTEXT_VERSION_MAJOR, 3);
    glfwWindowHint(GLFW_CONTEXT_VERSION_MINOR, 3);
    glfwWindowHint(GLFW_OPENGL_PROFILE, GLFW_OPENGL_CORE_PROFILE);
    glfwWindowHint(GLFW_SAMPLES, 4); // MSAA 4x
#if defined(__APPLE__)
    glfwWindowHint(GLFW_OPENGL_FORWARD_COMPAT, GL_TRUE);
#endif

    GLFWwindow* window = glfwCreateWindow(1280, 720, "Silkroute PCB", nullptr, nullptr);
    if (!window) {
        std::fprintf(stderr, "Failed to create GLFW window (no display?)\n");
        glfwTerminate();
        return 1;
    }
    glfwMakeContextCurrent(window);
    if (!gladLoadGL((GLADloadfunc)glfwGetProcAddress)) {
        std::fprintf(stderr, "Failed to load OpenGL via glad\n");
        glfwDestroyWindow(window);
        glfwTerminate();
        return 1;
    }
    glfwSwapInterval(1); // vsync
    glEnable(GL_MULTISAMPLE);

    IMGUI_CHECKVERSION();
    ImGui::CreateContext();
    static std::string layoutPath = uiLayoutPath();
    ImGui::GetIO().IniFilename = layoutPath.c_str();
    ImGuiIO& io = ImGui::GetIO();
    (void)io;
    io.ConfigFlags |= ImGuiConfigFlags_DockingEnable;
    ImGui::StyleColorsDark();

    ImGui_ImplGlfw_InitForOpenGL(window, true);
    ImGui_ImplOpenGL3_Init("#version 330 core");
    loadFonts();

    Renderer renderer;
    const std::string version = "0.5.2 (EDA)";

    // Data uji headless (--frames/--autoroute) memakai board lama agar benchmark
    // tetap sama. Peluncuran interaktif dimulai dari layar template.
    const bool interactive = (runFrames < 0 && !autoRoute && !selftestUi && !selftestNav);
    Board board;
    if (interactive) {
        board.w = 60;
        board.h = 40;
        board.layers = 2;
    } else {
        board = makeRandomBoard(100, 70, 150, 7,
                                layersArg > 0 ? std::clamp(layersArg, 1, 4) : 2);
    }
    if (layersArg > 0 && interactive) board.layers = std::clamp(layersArg, 1, 4);
    if (!templateArg.empty()) {
        std::string key = templateArg;
        for (char& ch : key) ch = (char)std::tolower((unsigned char)ch);
        for (const TemplateInfo& info : boardTemplates()) {
            std::string name = info.name;
            for (char& ch : name) ch = (char)std::tolower((unsigned char)ch);
            if (name == key) {
                board = makeTemplateBoard(info.kind);
                break;
            }
        }
    }
    if (selftestNav) {
        board = Board{};
        board.w = 40;
        board.h = 30;
        addComponentToBoard(board, makeComponent(ComponentKind::Resistor, 6, 6, 0, "R1"));
        addComponentToBoard(board, makeComponent(ComponentKind::Capacitor, 16, 6, 0, "C1"));
        addComponentToBoard(board, makeComponent(ComponentKind::Lcd, 24, 10, 0, "U1"));
        addComponentToBoard(board, makeComponent(ComponentKind::Header, 6, 16, 0, "J1"));
        addComponentToBoard(board, makeComponent(ComponentKind::Led, 16, 16, 90, "D1"));
    }
    if (demoAnnotations && board.w > 12 && board.h > 12) {
        board.texts.push_back(BoardText{3, 2, "SILKROUTE DEMO"});
        board.shapes.push_back(BoardShape{ShapeKind::Rect, 2, 4, board.w - 3, board.h - 3, false});
        board.shapes.push_back(BoardShape{ShapeKind::Circle, 8, 10, 16, 18, true});
        board.shapes.push_back(
            BoardShape{ShapeKind::Line, 3, board.h - 5, board.w - 4, board.h - 5, false});
    }
    BoardRenderer boardRenderer;
    OverlayRenderer overlay;
    BoardIndex netIndex;
    UiState st;
    auto applyBoard = [&](const Board& b) {
        boardRenderer.setBoard(b);
        netIndex.build(b);
        st.drcRan = false;
        // Statistik diturunkan dari board agar tidak basi setelah edit manual.
        int len = 0;
        for (const Net& n : b.nets) len += (int)n.route.size();
        st.length = len;
        st.vias = 0;
        st.overused = 0;
        if (b.w > 0 && b.h > 0 && b.layers > 0) {
            const int W = b.w, H = b.h, L = b.layers;
            const size_t N = (size_t)W * H * L;
            auto cid = [&](int x, int y, int l) { return (size_t)((l * H + y) * W + x); };
            std::vector<int> occ(N, -1);
            std::vector<char> overHit(N, 0);
            for (size_t ni = 0; ni < b.nets.size(); ++ni) {
                for (const GridPt& c : b.nets[ni].route) {
                    if (c.x < 0 || c.y < 0 || c.x >= W || c.y >= H || c.l < 0 || c.l >= L)
                        continue;
                    const size_t k = cid(c.x, c.y, c.l);
                    if (occ[k] >= 0 && occ[k] != (int)ni && !overHit[k]) {
                        overHit[k] = 1;
                        ++st.overused;
                    }
                    occ[k] = (int)ni;
                }
            }
            std::vector<char> has(N, 0);
            std::vector<char> isPin((size_t)W * H, 0);
            for (const Net& n : b.nets) {
                std::fill(has.begin(), has.end(), 0);
                for (const GridPt& c : n.route)
                    if (c.x >= 0 && c.y >= 0 && c.x < W && c.y < H && c.l >= 0 && c.l < L)
                        has[cid(c.x, c.y, c.l)] = 1;
                std::fill(isPin.begin(), isPin.end(), 0);
                for (const Pin& p : n.pins)
                    if (p.x >= 0 && p.y >= 0 && p.x < W && p.y < H) isPin[p.y * W + p.x] = 1;
                for (int y = 0; y < H; ++y)
                    for (int x = 0; x < W; ++x) {
                        if (isPin[y * W + x]) continue;
                        for (int l = 0; l + 1 < L; ++l)
                            if (has[cid(x, y, l)] && has[cid(x, y, l + 1)]) ++st.vias;
                    }
            }
        }
    };
    applyBoard(board);

    Camera2D cam;
    auto fitCamera = [&](float cw, float ch) {
        const float margin = 40.0f;
        float zx = (cw - 2 * margin) / (float)board.w;
        float zy = (ch - 2 * margin) / (float)board.h;
        float z = std::min(zx, zy);
        if (z < 0.5f) z = 0.5f;
        cam.zoom = z;
        cam.panX = (cw - board.w * z) * 0.5f;
        cam.panY = (ch - board.h * z) * 0.5f;
    };

    // === Worker routing ===
    RouteJob job;
    job.snapshot = board;
    std::atomic<bool> cancelFlag{false};
    std::thread worker;
    Mode selectedMode = Mode::Seimbang;
    CommandStack commandStack;
    double routeStart = 0.0;
    bool jobNotified = false;
    Board preRouteBoard;

    auto startRoute = [&]() {
        {
            std::lock_guard<std::mutex> lk(job.mtx);
            if (job.running) return;
            job.running = true;
            job.finished = false;
            job.cancelled = false;
            job.hasUpdate = false;
            job.stats = RouteStats{};
            job.verifyResult = VerifyResult{};
            job.progress = RouteProgress{};
        }
        if (worker.joinable()) worker.join(); // thread lama sudah selesai
        cancelFlag.store(false);
        routeStart = glfwGetTime();
        jobNotified = false;
        // Hasil routing dicatat sebagai ReplaceBoardCommand saat selesai
        // (undoable). Jangan clear stack agar undo lama tetap valid.
        preRouteBoard = board;

        Board input = board; // worker bekerja pada SALINAN
        RouterParams params = presetFor(selectedMode);
        worker = std::thread([&job, &cancelFlag, input, params]() mutable {
            Router router(params);
            router.setProgressCallback([&job, &cancelFlag, &input](const RouteProgress& pr) -> bool {
                if (cancelFlag.load()) return false;
                std::lock_guard<std::mutex> lk(job.mtx);
                job.snapshot = input; // snapshot konsisten di akhir iterasi
                job.progress = pr;
                job.hasUpdate = true;
                return true;
            });
            RouteStats s = router.route(input);
            VerifyResult vr = verify(input);
            std::lock_guard<std::mutex> lk(job.mtx);
            job.snapshot = input;
            job.stats = s;
            job.verifyResult = vr;
            job.progress = RouteProgress{s.iterations, s.overused, s.routedNets};
            job.running = false;
            job.finished = true;
            job.hasUpdate = true;
            job.cancelled = cancelFlag.load();
        });
    };

    st.recent.load();
    if (skinArg >= 0) st.skin = skinArg == 0 ? BoardSkin::Protoboard : BoardSkin::Pcb;
    if (gridArg >= 0) st.showGrid = gridArg != 0;
    if (themeArg >= 0) st.darkTheme = themeArg != 0;
    st.ruleTrackWidth = board.rules.trackWidth;
    st.ruleClearance = board.rules.clearance;
    st.boardW = board.w;
    st.boardH = board.h;
    st.netCount = (int)board.nets.size();
    st.selectedNet = selectNet;
    st.showWelcome = forceWelcome || (interactive && templateArg.empty());
    st.booting = st.showWelcome;
    st.bootProgress = 0.0f;
    st.bootMsg = "Loading fonts...";
    st.now = glfwGetTime();
    st.welcomeW = 100;
    st.welcomeH = 70;
    if (selftestNav) st.selectedComponent = 0;

    // Bersihkan state routing lama saat board diganti (New/Open/template).
    // Job lama juga direset agar tidak menulis ulang verify/status basi.
    auto resetRouteState = [&]() {
        {
            std::lock_guard<std::mutex> lk(job.mtx);
            job.finished = false;
            job.cancelled = false;
            job.hasUpdate = false;
            job.stats = RouteStats{};
            job.verifyResult = VerifyResult{};
            job.progress = RouteProgress{};
        }
        jobNotified = false;
        st.status = RouteStatus::Idle;
        st.verifyOk = false;
        st.verifyMsg.clear();
        st.failures.clear();
        st.iteration = 0;
        st.dispIter = 0.0f;
        st.progressOverused = 0;
        st.progressRouted = 0;
        st.overused = 0;
        st.vias = 0;
        st.length = 0;
        st.routed = false;
        st.routeMs = 0.0;
        st.routeElapsed = 0.0;
        st.drcRan = false;
        st.drcMsg.clear();
        st.drcDetail.clear();
        st.drcViolations = 0;
    };

    auto cancelManual = [&]() {
        st.manualActive = false;
        st.manualNet = -1;
        st.manualLayer = 0;
        st.manualPoints.clear();
    };

    // Route hanya berguna bila ada net dengan >=2 pin. Ini juga menjelaskan
    // kenapa komponen yang baru ditempel (satu net per pin) tampak "tidak
    // ter-wiring" setelah menekan Route.
    auto requestRouteGuarded = [&]() {
        if (st.multiPinNets == 0) {
            st.toastMsg =
                st.singlePinNets > 0
                    ? "No nets with 2+ pins. Connect pins first."
                    : "Board has no routable nets.";
            st.toastKind = 2;
            st.toastUntil = st.now + 4.5;
            return;
        }
        st.dispIter = 0.0f;
        st.toastUntil = 0.0;
        startRoute();
    };

    if (autoRoute) {
        st.dispIter = 0.0f;
        st.toastUntil = 0.0;
        startRoute();
    }

    double prevMouseX = 0.0, prevMouseY = 0.0;
    bool panning = false;
    bool dragActive = false;
    int dragNet = -1, dragPin = -1;
    bool dragCompActive = false;
    int dragComp = -1, dragCompOffX = 0, dragCompOffY = 0;
    bool shapeDragActive = false;
    int shapeStartX = 0, shapeStartY = 0;
    bool dragAnnoActive = false;
    int dragAnnoKind = 0, dragAnnoIndex = -1;
    int dragAnnoOffX = 0, dragAnnoOffY = 0;
    bool leftPanning = false;
    float leftPanStartX = 0.0f, leftPanStartY = 0.0f;
    bool leftPanMoved = false;
    int leftPanNet = -1;
    int frame = 0;
    double prevFrameStart = glfwGetTime();
    double sumWallMs = 0.0, maxWallMs = 0.0, sumRenderMs = 0.0;
    double sumRunningWallMs = 0.0;
    int timedFrames = 0, framesWhileRunning = 0;
    std::string lastTitle;

    while (!glfwWindowShouldClose(window) && (runFrames < 0 || frame < runFrames)) {
        glfwPollEvents();
        st.now = glfwGetTime();

        int fw = 0, fh = 0;
        glfwGetFramebufferSize(window, &fw, &fh);
        glViewport(0, 0, fw, fh);

        renderer.clear(0.078f, 0.086f, 0.098f, 1.0f); // workspace netral

        ImGui_ImplOpenGL3_NewFrame();
        ImGui_ImplGlfw_NewFrame();
        ImGui::NewFrame();
        sr::gLang = (st.langIndex == 0) ? sr::Lang::ID : sr::Lang::EN;
        const bool uiPopupOpen = ImGui::IsPopupOpen(
            nullptr, ImGuiPopupFlags_AnyPopupId | ImGuiPopupFlags_AnyPopupLevel);
        if (st.themeDirty) {
            applyTheme(st.darkTheme);
            st.themeDirty = false;
        }

        const float sxScale = (io.DisplaySize.x > 0.0f) ? (float)fw / io.DisplaySize.x : 1.0f;
        const float syScale = (io.DisplaySize.y > 0.0f) ? (float)fh / io.DisplaySize.y : 1.0f;

        // === Ambil snapshot terbaru dari worker (aman-thread) ===
        Board displayBoard;
        bool hasDisplay = false;
        RouteProgress prog;
        bool running = false, finished = false, cancelled = false;
        RouteStats stats;
        VerifyResult vr;
        {
            std::lock_guard<std::mutex> lk(job.mtx);
            if (job.hasUpdate) {
                displayBoard = std::move(job.snapshot);
                job.hasUpdate = false;
                hasDisplay = true;
            }
            prog = job.progress;
            running = job.running;
            finished = job.finished;
            cancelled = job.cancelled;
            stats = job.stats;
            vr = job.verifyResult;
        }
        if (hasDisplay) {
            applyBoard(displayBoard);
            if (finished) board = displayBoard; // simpan hasil route ke board yang diedit
        }
        const Board& shownBoard = hasDisplay ? displayBoard : board;

        // === Perbarui state panel ===
        st.running = running;
        if (running) {
            st.status = RouteStatus::Running;
        } else if (finished) {
            st.status = cancelled ? RouteStatus::Cancelled
                                  : (vr.ok ? RouteStatus::Done : RouteStatus::Failed);
        }
        st.iteration = prog.iteration;
        st.progressOverused = prog.overused;
        if (running) {
            st.progressRouted = prog.routedNets;
        } else {
            int rc = 0;
            for (const Net& n : board.nets)
                if (n.routed || (n.locked && !n.route.empty())) ++rc;
            st.progressRouted = rc;
        }
        st.autoRouted = 0;
        for (const Net& n : board.nets)
            if (!n.locked && (!n.route.empty() || n.routed)) ++st.autoRouted;
        st.verifyOk = vr.ok;
        st.verifyMsg = vr.message;
        st.maxIter = presetFor((Mode)st.modeIndex).maxIter;
        if (running) {
            st.routeElapsed = st.now - routeStart;
            st.dispIter += ((float)prog.iteration - st.dispIter) * 0.18f; // interpolasi halus
        } else {
            st.dispIter = (float)prog.iteration;
            if (finished) st.routeElapsed = st.now - routeStart;
        }
        if (finished && !jobNotified) {
            jobNotified = true;
            st.toastUntil = st.now + 3.5;
            if (cancelled) {
                board = preRouteBoard; // buang rute parsial
                applyBoard(board);
                st.toastMsg = "Routing cancelled (board restored)";
                st.toastKind = 3;
            } else {
                board = preRouteBoard;
                auto cmd = std::make_unique<ReplaceBoardCommand>(board, displayBoard);
                commandStack.execute(std::move(cmd)); // undoable (Ctrl+Z)
                applyBoard(board);
                st.boardDirty = true;
                if (vr.ok) {
                    st.toastMsg = "Routing done";
                    st.toastKind = 1;
                } else {
                    char buf[96];
                    std::snprintf(buf, sizeof(buf), "Routing failed (overuse %d)",
                                  prog.overused);
                    st.toastMsg = buf;
                    st.toastKind = 2;
                }
            }
            if (!stats.failures.empty())
                st.toastMsg += " · " + std::to_string(stats.failures.size()) +
                               " failed nets";
        }
        if (finished) {
            st.failures = stats.failures;
            if (!cancelled) {
                st.vias = stats.vias;
                st.length = stats.length;
                st.overused = stats.overused;
                st.routeMs = stats.ms;
                st.routed = vr.ok;
            }
        }
        st.zoom = cam.zoom;
        st.canUndo = commandStack.canUndo() && !running;
        st.canRedo = commandStack.canRedo() && !running;
        st.frameCount = frame;
        st.rebuildCount = boardRenderer.rebuildCount();
        st.boardW = board.w;
        st.boardH = board.h;
        st.netCount = (int)board.nets.size();
        st.pinCount = 0;
        st.multiPinNets = 0;
        st.singlePinNets = 0;
        for (const Net& n : board.nets) {
            st.pinCount += (int)n.pins.size();
            if (n.pins.size() >= 2) ++st.multiPinNets;
            else ++st.singlePinNets;
        }
        st.capacityWarn = capacityWarning(board);
        st.hoverNet = -1;
        st.hoverComponent = -1;

        // Splash loading nyata: tunggu font, buffer GPU, dan beberapa frame awal
        // benar-benar selesai dirender sebelum launcher ditampilkan.
        if (st.showWelcome && st.booting) {
            const int warmupFrames = 12;
            if (!io.Fonts->IsBuilt()) {
                st.bootProgress = 0.10f;
                st.bootMsg = "Loading fonts...";
            } else if (boardRenderer.rebuildCount() == 0) {
                st.bootProgress = 0.35f;
                st.bootMsg = "Building board buffers...";
            } else if (frame < warmupFrames) {
                st.bootProgress =
                    0.35f + 0.60f * ((float)frame / (float)warmupFrames);
                st.bootMsg = "Finishing initial render...";
            } else {
                st.bootProgress = 1.0f;
                st.bootMsg = "Ready.";
                st.booting = false;
            }
        } else if (!st.showWelcome) {
            st.booting = false;
        }

        // === Bangun UI ===
        drawMainMenuBar(st);
        drawCommandBar(st);
        drawPaletteBar(st);
        drawDockSpace(st);
        drawNavPanel(st, board, version);
        drawBoardPanel(st, board);
        if (st.requestBoardChanged) {
            st.requestBoardChanged = false;
            applyBoard(board);
            st.boardDirty = true;
        }
        drawCanvasPanel(st);
        if (st.tool != ToolMode::ManualRoute && st.manualActive) cancelManual();

        // === Layar awal: pilih template / buka board ===
        WelcomeAction welcomeAct;
        drawWelcomeScreen(st, welcomeAct);

        // === Kanvas: geometri framebuffer lokal ===
        const float cFBx = st.canvasX * sxScale;
        const float cFBy = st.canvasY * syScale;
        const float cFBw = st.canvasW * sxScale;
        const float cFBh = st.canvasH * syScale;
        const bool overCanvas = !st.showWelcome && st.canvasHovered &&
                                cFBw > 2.0f && cFBh > 2.0f;

        const bool wantFit = st.requestFit || frame < 3;
        if (wantFit && cFBw > 50.0f && cFBh > 50.0f) {
            fitCamera(cFBw, cFBh);
            if (frame >= 2) st.requestFit = false;
        }
        if (st.requestZoomNet >= 0 && st.requestZoomNet < (int)board.nets.size() &&
            cFBw > 50.0f && cFBh > 50.0f) {
            const Net& zn = board.nets[st.requestZoomNet];
            int x0 = 1000000000, y0 = 1000000000, x1 = -1000000000, y1 = -1000000000;
            for (const Pin& p : zn.pins) {
                x0 = std::min(x0, p.x); y0 = std::min(y0, p.y);
                x1 = std::max(x1, p.x); y1 = std::max(y1, p.y);
            }
            for (const GridPt& c : zn.route) {
                x0 = std::min(x0, c.x); y0 = std::min(y0, c.y);
                x1 = std::max(x1, c.x); y1 = std::max(y1, c.y);
            }
            if (x1 >= x0) {
                const float margin = 24.0f;
                const float bw = (float)(x1 - x0 + 1);
                const float bh = (float)(y1 - y0 + 1);
                float z = std::min((cFBw - 2 * margin) / bw, (cFBh - 2 * margin) / bh);
                if (z < 0.5f) z = 0.5f;
                cam.zoom = z;
                cam.panX = cFBw * 0.5f - (x0 + x1 + 1) * 0.5f * z;
                cam.panY = cFBh * 0.5f - (y0 + y1 + 1) * 0.5f * z;
            }
            st.requestZoomNet = -1;
        }

        const float mx = io.MousePos.x * sxScale - cFBx;
        const float my = io.MousePos.y * syScale - cFBy;
        auto toCell = [&](float fbx, float fby, int& cx, int& cy) {
            cx = (int)std::floor((fbx - cam.panX) / cam.zoom);
            cy = (int)std::floor((fby - cam.panY) / cam.zoom);
        };
        auto cellToScreen = [&](int cx, int cy, ImVec2& p0, ImVec2& p1) {
            const float x0 = cFBx + cam.panX + cx * cam.zoom;
            const float y0 = cFBy + cam.panY + cy * cam.zoom;
            const float x1 = x0 + cam.zoom;
            const float y1 = y0 + cam.zoom;
            p0 = ImVec2(x0 / sxScale, y0 / syScale);
            p1 = ImVec2(x1 / sxScale, y1 / syScale);
        };
        auto componentAt = [&](int cx, int cy) -> int {
            for (int i = 0; i < (int)board.components.size(); ++i) {
                int x0, y0, x1, y1;
                componentBodyRect(board.components[i], x0, y0, x1, y1);
                if (cx >= x0 && cx < x1 && cy >= y0 && cy < y1) return i;
            }
            return -1;
        };
        // Hit-test anotasi (teks/geometri). kind 0 = teks, 1 = shape.
        auto annotationAt = [&](int cx, int cy, int& kind, int& index) -> bool {
            ImFont* f = ImGui::GetFont();
            for (int i = (int)board.texts.size() - 1; i >= 0; --i) {
                const BoardText& t = board.texts[i];
                const float fs = std::max(1.0f, t.size * cam.zoom);
                const ImVec2 ts = f->CalcTextSizeA(fs, FLT_MAX, 0.0f, t.text.c_str());
                const float w = std::max(1.0f, ts.x / std::max(cam.zoom, 0.01f));
                const float h = std::max(t.size, 1.0f);
                if ((float)cx >= t.x - 0.5f && (float)cx <= t.x + w &&
                    (float)cy >= t.y - 0.3f && (float)cy <= t.y + h) {
                    kind = 0;
                    index = i;
                    return true;
                }
            }
            for (int i = (int)board.shapes.size() - 1; i >= 0; --i) {
                const BoardShape& s = board.shapes[i];
                bool hit = false;
                if (s.kind == ShapeKind::Line) {
                    const float ax = (float)s.x0, ay = (float)s.y0;
                    const float bx = (float)s.x1, by = (float)s.y1;
                    const float dx = bx - ax, dy = by - ay;
                    const float len2 = dx * dx + dy * dy;
                    float t = len2 > 0.0f
                                  ? (((float)cx - ax) * dx + ((float)cy - ay) * dy) / len2
                                  : 0.0f;
                    t = std::clamp(t, 0.0f, 1.0f);
                    const float qx = ax + t * dx, qy = ay + t * dy;
                    const float ex = (float)cx - qx, ey = (float)cy - qy;
                    hit = (ex * ex + ey * ey) <= 2.25f;
                } else if (s.kind == ShapeKind::Circle) {
                    const float ccx = (s.x0 + s.x1 + 1) * 0.5f;
                    const float ccy = (s.y0 + s.y1 + 1) * 0.5f;
                    const float rx = std::max(0.5f, (s.x1 - s.x0 + 1) * 0.5f);
                    const float ry = std::max(0.5f, (s.y1 - s.y0 + 1) * 0.5f);
                    const float nx = ((float)cx + 0.5f - ccx) / rx;
                    const float ny = ((float)cy + 0.5f - ccy) / ry;
                    hit = (nx * nx + ny * ny) <= 1.15f;
                } else {
                    hit = (float)cx >= s.x0 - 0.5f && (float)cx <= s.x1 + 1.5f &&
                          (float)cy >= s.y0 - 0.5f && (float)cy <= s.y1 + 1.5f;
                }
                if (hit) {
                    kind = 1;
                    index = i;
                    return true;
                }
            }
            return false;
        };

        // Sel di bawah kursor (untuk status bar) + net hover (spatial index).
        if (overCanvas) {
            toCell(mx, my, st.hoverCellX, st.hoverCellY);
            const int hn = netIndex.netAtAny(st.hoverCellX, st.hoverCellY);
            if (hn >= 0) st.hoverNet = hn;
            if (st.tool == ToolMode::Select)
                st.hoverComponent = componentAt(st.hoverCellX, st.hoverCellY);
        } else {
            st.hoverCellX = st.hoverCellY = -1000000;
        }

        // Pan: drag tombol tengah/kanan, drag area kosong (kiri), atau Space+kiri.
        // Zoom: scroll berpusat di kursor.
        const bool spaceDown = !io.WantTextInput && ImGui::IsKeyDown(ImGuiKey_Space);
        const bool panBtn = io.MouseDown[ImGuiMouseButton_Middle] ||
                            io.MouseDown[ImGuiMouseButton_Right] || leftPanning ||
                            (spaceDown && io.MouseDown[ImGuiMouseButton_Left]);
        if (panBtn && overCanvas) {
            if (panning) cam.panPixels(mx - (float)prevMouseX, my - (float)prevMouseY);
            panning = true;
            if (leftPanning && (std::fabs(mx - leftPanStartX) > 3.0f ||
                                std::fabs(my - leftPanStartY) > 3.0f))
                leftPanMoved = true;
            prevMouseX = mx;
            prevMouseY = my;
        } else {
            panning = false;
        }
        if (overCanvas && io.MouseWheel != 0.0f) {
            if (spaceDown)
                cam.panPixels(0.0f, io.MouseWheel * 48.0f);
            else if (io.KeyShift)
                cam.panPixels(io.MouseWheel * 48.0f, 0.0f);
            else
                cam.zoomAt(mx, my, io.MouseWheel, 0.5f, 200.0f);
        }
        if (overCanvas && io.MouseWheelH != 0.0f)
            cam.panPixels(io.MouseWheelH * 48.0f, 0.0f);
        if (runFrames >= 0) // simulasi pan untuk self-test
            cam.panPixels((frame % 120 < 60) ? 2.0f : -2.0f, 0.0f);

        // === Pilih/geser pin atau komponen; tempatkan komponen ===
        if (running) {
            dragActive = false;
            dragNet = dragPin = -1;
            dragCompActive = false;
            dragComp = -1;
            dragAnnoActive = false;
            dragAnnoIndex = -1;
            leftPanning = false;
        }
        if (!running && !spaceDown && overCanvas &&
            ImGui::IsMouseClicked(ImGuiMouseButton_Left)) {
            int cx, cy;
            toCell(mx, my, cx, cy);
            if (st.tool == ToolMode::Place) {
                auto cmd = std::make_unique<AddComponentCommand>(
                    board, (ComponentKind)st.placeKind, cx, cy, st.placeRotation);
                if (commandStack.execute(std::move(cmd))) {
                    st.selectedComponent = (int)board.components.size() - 1;
                    applyBoard(board);
                    st.boardDirty = true;
                    st.toastMsg = "Added " + board.components.back().ref;
                    st.toastKind = 1;
                    st.toastUntil = st.now + 2.5;
                } else {
                    const Component attempted = makeComponent(
                        (ComponentKind)st.placeKind, cx, cy, st.placeRotation, "?");
                    const std::string ref = componentOverlapRef(board, attempted);
                    st.toastMsg = ref.empty()
                                      ? "Cannot place component here"
                                      : "Overlaps " + ref;
                    st.toastKind = 2;
                    st.toastUntil = st.now + 2.5;
                }
            } else if (st.tool == ToolMode::ManualRoute) {
                int pinNet = -1;
                for (int n = 0; n < (int)board.nets.size() && pinNet < 0; ++n)
                    for (const Pin& p : board.nets[n].pins)
                        if (p.x == cx && p.y == cy) { pinNet = n; break; }
                if (!st.manualActive) {
                    if (pinNet < 0) {
                        st.toastMsg = "Click a pin to start";
                        st.toastKind = 2;
                        st.toastUntil = st.now + 2.5;
                    } else {
                        st.manualActive = true;
                        st.manualNet = pinNet;
                        st.manualLayer = 0;
                        st.manualPoints.clear();
                        st.manualPoints.push_back(GridPt{cx, cy, 0});
                        st.toastMsg = "Manual route: " +
                                      board.nets[pinNet].name;
                        st.toastKind = 0;
                        st.toastUntil = st.now + 2.5;
                    }
                } else if (pinNet >= 0) {
                    if (pinNet != st.manualNet) {
                        int tc = -1, tp = -1;
                        for (int ci = 0; ci < (int)board.components.size() && tc < 0; ++ci) {
                            const Component& comp = board.components[ci];
                            for (int pi = 0; pi < componentPinCount(comp); ++pi) {
                                const GridPt gp = componentPinWorld(comp, pi);
                                if (gp.x == cx && gp.y == cy) { tc = ci; tp = pi; break; }
                            }
                        }
                        if (tc >= 0) {
                            st.showMergeConfirm = true;
                            st.mergeComp = tc;
                            st.mergePin = tp;
                            st.mergeFromNet = st.manualNet;
                            st.mergeTargetNet = board.nets[pinNet].name;
                        } else {
                            st.toastMsg = "Target pin is on a different net";
                            st.toastKind = 2;
                            st.toastUntil = st.now + 2.5;
                        }
                    } else if (st.manualPoints.size() == 1 &&
                               cx == st.manualPoints[0].x && cy == st.manualPoints[0].y) {
                        st.toastMsg = "Choose another target pin";
                        st.toastKind = 2;
                        st.toastUntil = st.now + 2.5;
                    } else {
                        std::vector<GridPt> pts = st.manualPoints;
                        pts.push_back(GridPt{cx, cy, 0});
                        const ManualRouteResult res =
                            buildManualRoute(board, st.manualNet, pts);
                        if (!res.ok) {
                            st.toastMsg = "Manual route failed: " + res.error;
                            st.toastKind = 2;
                            st.toastUntil = st.now + 3.0;
                        } else {
                            auto cmd = std::make_unique<ManualRouteCommand>(
                                board, st.manualNet, res.cells, false);
                            if (commandStack.execute(std::move(cmd))) {
                                applyBoard(board);
                                st.boardDirty = true;
                                st.toastMsg = "Manual route: " +
                                              board.nets[st.manualNet].name;
                                st.toastKind = 1;
                                st.toastUntil = st.now + 2.5;
                                st.manualActive = false;
                                st.manualNet = -1;
                                st.manualLayer = 0;
                                st.manualPoints.clear();
                            }
                        }
                    }
                } else {
                    const GridPt last = st.manualPoints.back();
                    if (last.x != cx || last.y != cy || last.l != st.manualLayer)
                        st.manualPoints.push_back(GridPt{cx, cy, st.manualLayer});
                }
            } else if (st.tool == ToolMode::Text) {
                if (st.textValue[0] != '\0') {
                    BoardText t;
                    t.x = std::clamp(cx, 0, std::max(0, board.w - 1));
                    t.y = std::clamp(cy, 0, std::max(0, board.h - 1));
                    t.text = st.textValue;
                    t.size = st.textSize > 0.05f ? st.textSize : 1.0f;
                    board.texts.push_back(t);
                    st.selectedAnnotation = (int)board.texts.size() - 1;
                    st.selectedComponent = -1;
                    applyBoard(board);
                    st.boardDirty = true;
                    st.toastMsg = "Text added";
                    st.toastKind = 1;
                    st.toastUntil = st.now + 2.0;
                } else {
                    st.toastMsg = "Enter text in the panel first";
                    st.toastKind = 2;
                    st.toastUntil = st.now + 2.5;
                }
            } else if (st.tool == ToolMode::Shape) {
                shapeDragActive = true;
                shapeStartX = std::clamp(cx, 0, std::max(0, board.w - 1));
                shapeStartY = std::clamp(cy, 0, std::max(0, board.h - 1));
            } else {
                for (int n = 0; n < (int)board.nets.size() && dragPin < 0; ++n)
                    for (int k = 0; k < (int)board.nets[n].pins.size(); ++k)
                        if (board.nets[n].pins[k].x == cx && board.nets[n].pins[k].y == cy) {
                            dragNet = n;
                            dragPin = k;
                            break;
                        }
                dragActive = (dragPin >= 0);
                if (!dragActive) {
                    dragComp = componentAt(cx, cy);
                    st.selectedComponent = dragComp;
                    if (dragComp >= 0) {
                        st.selectedAnnotation = -1;
                        st.selectedNet = -1;
                        dragCompActive = true;
                        dragCompOffX = cx - board.components[dragComp].x;
                        dragCompOffY = cy - board.components[dragComp].y;
                    } else {
                        int ak = -1, ai = -1;
                        if (annotationAt(cx, cy, ak, ai)) {
                            st.selectedAnnotation =
                                (ak == 0) ? ai : (-2 - ai);
                            st.selectedComponent = -1;
                            st.selectedNet = -1;
                            dragAnnoActive = true;
                            dragAnnoKind = ak;
                            dragAnnoIndex = ai;
                            if (ak == 0) {
                                dragAnnoOffX = cx - board.texts[ai].x;
                                dragAnnoOffY = cy - board.texts[ai].y;
                            } else {
                                dragAnnoOffX = cx - board.shapes[ai].x0;
                                dragAnnoOffY = cy - board.shapes[ai].y0;
                            }
                        } else {
                            // Klik area kosong: kandidat pan kiri; pilih net
                            // baru dieksekusi saat tombol dilepas tanpa geser.
                            leftPanning = true;
                            leftPanStartX = mx;
                            leftPanStartY = my;
                            leftPanMoved = false;
                            leftPanNet = netIndex.netAtAny(cx, cy);
                            prevMouseX = mx;
                            prevMouseY = my;
                            panning = true;
                        }
                    }
                }
            }
        }
        if (dragActive && !running && ImGui::IsMouseReleased(ImGuiMouseButton_Left)) {
            int cx, cy;
            toCell(mx, my, cx, cy);
            const int ox = board.nets[dragNet].pins[dragPin].x;
            const int oy = board.nets[dragNet].pins[dragPin].y;
            if (cx != ox || cy != oy) {
                auto cmd = std::make_unique<MovePinCommand>(board, dragNet, dragPin, cx, cy);
                if (commandStack.execute(std::move(cmd))) {
                    applyBoard(board);
                    st.boardDirty = true;
                }
            }
            dragActive = false;
            dragNet = dragPin = -1;
        }
        if (dragCompActive && !running && ImGui::IsMouseReleased(ImGuiMouseButton_Left)) {
            int cx, cy;
            toCell(mx, my, cx, cy);
            const int nx = cx - dragCompOffX;
            const int ny = cy - dragCompOffY;
            const Component& c = board.components[dragComp];
            if (nx != c.x || ny != c.y) {
                auto cmd = std::make_unique<MoveComponentCommand>(board, dragComp, nx, ny);
                if (commandStack.execute(std::move(cmd))) {
                    applyBoard(board);
                    st.boardDirty = true;
                } else {
                    Component moved = c;
                    moved.x = nx;
                    moved.y = ny;
                    const std::string ref = componentOverlapRef(board, moved, dragComp);
                    st.toastMsg = ref.empty()
                                      ? "Invalid component position"
                                      : "Overlaps " + ref;
                    st.toastKind = 2;
                    st.toastUntil = st.now + 2.5;
                }
            }
            dragCompActive = false;
            dragComp = -1;
        }
        if (dragAnnoActive && !running && ImGui::IsMouseReleased(ImGuiMouseButton_Left)) {
            int cx, cy;
            toCell(mx, my, cx, cy);
            const int nox = cx - dragAnnoOffX;
            const int noy = cy - dragAnnoOffY;
            bool moved = false;
            if (dragAnnoKind == 0 && dragAnnoIndex >= 0 &&
                dragAnnoIndex < (int)board.texts.size()) {
                BoardText& t = board.texts[dragAnnoIndex];
                const int nx = std::clamp(nox, 0, std::max(0, board.w - 1));
                const int ny = std::clamp(noy, 0, std::max(0, board.h - 1));
                if (nx != t.x || ny != t.y) {
                    t.x = nx;
                    t.y = ny;
                    moved = true;
                }
            } else if (dragAnnoKind == 1 && dragAnnoIndex >= 0 &&
                       dragAnnoIndex < (int)board.shapes.size()) {
                BoardShape& s = board.shapes[dragAnnoIndex];
                int dx = nox - s.x0, dy = noy - s.y0;
                dx = std::clamp(dx, -s.x0, std::max(-s.x0, board.w - 1 - s.x1));
                dy = std::clamp(dy, -s.y0, std::max(-s.y0, board.h - 1 - s.y1));
                if (dx != 0 || dy != 0) {
                    s.x0 += dx;
                    s.x1 += dx;
                    s.y0 += dy;
                    s.y1 += dy;
                    moved = true;
                }
            }
            if (moved) {
                applyBoard(board);
                st.boardDirty = true;
            }
            dragAnnoActive = false;
            dragAnnoIndex = -1;
        }
        if (leftPanning && !ImGui::IsMouseDown(ImGuiMouseButton_Left)) {
            if (!leftPanMoved) {
                // Klik tanpa geser: pilih net di bawah kursor (atau kosongkan).
                st.selectedComponent = -1;
                st.selectedAnnotation = -1;
                st.selectedNet =
                    (leftPanNet >= 0 && leftPanNet != st.selectedNet) ? leftPanNet : -1;
            }
            leftPanning = false;
            leftPanNet = -1;
            panning = false;
        }
        if (shapeDragActive && !running && ImGui::IsMouseReleased(ImGuiMouseButton_Left)) {
            int cx, cy;
            toCell(mx, my, cx, cy);
            cx = std::clamp(cx, 0, std::max(0, board.w - 1));
            cy = std::clamp(cy, 0, std::max(0, board.h - 1));
            BoardShape s;
            s.kind = (ShapeKind)std::clamp(st.shapeKind, 0, 2);
            s.filled = st.shapeFilled;
            s.x0 = std::min(shapeStartX, cx);
            s.y0 = std::min(shapeStartY, cy);
            s.x1 = std::max(shapeStartX, cx);
            s.y1 = std::max(shapeStartY, cy);
            if (s.x1 <= s.x0 && s.y1 <= s.y0) {
                if (s.kind == ShapeKind::Line) s.x1 = std::min(board.w - 1, s.x0 + 4);
                else { s.x1 = std::min(board.w - 1, s.x0 + 3); s.y1 = std::min(board.h - 1, s.y0 + 2); }
            }
            board.shapes.push_back(s);
            st.selectedAnnotation = -2 - ((int)board.shapes.size() - 1);
            applyBoard(board);
            st.boardDirty = true;
            st.toastMsg = "Shape added";
            st.toastKind = 1;
            st.toastUntil = st.now + 2.0;
            shapeDragActive = false;
        }
        // Semua overlay kanvas memakai foreground draw list; potong ke rect
        // kanvas agar label tidak menembus sidebar, dialog, atau panel lain.
        if (!uiPopupOpen) {
        ImGui::GetForegroundDrawList()->PushClipRect(
            ImVec2(st.canvasX, st.canvasY),
            ImVec2(st.canvasX + st.canvasW, st.canvasY + st.canvasH), true);

        if (dragActive) { // sorot sel tujuan
            int cx, cy;
            toCell(mx, my, cx, cy);
            ImVec2 p0, p1;
            cellToScreen(cx, cy, p0, p1);
            ImGui::GetForegroundDrawList()->AddRect(p0, p1, IM_COL32(255, 220, 0, 220),
                                                     0.0f, 0, 2.0f);
        }
        if (dragCompActive) { // sorot body tujuan
            int cx, cy;
            toCell(mx, my, cx, cy);
            Component tmp = board.components[dragComp];
            tmp.x = cx - dragCompOffX;
            tmp.y = cy - dragCompOffY;
            int x0, y0, x1, y1;
            componentBodyRect(tmp, x0, y0, x1, y1);
            const float px0 = (cFBx + cam.panX + x0 * cam.zoom) / sxScale;
            const float py0 = (cFBy + cam.panY + y0 * cam.zoom) / syScale;
            const float px1 = (cFBx + cam.panX + x1 * cam.zoom) / sxScale;
            const float py1 = (cFBy + cam.panY + y1 * cam.zoom) / syScale;
            ImGui::GetForegroundDrawList()->AddRect(ImVec2(px0, py0), ImVec2(px1, py1),
                                                     IM_COL32(255, 220, 0, 220), 0.0f, 0, 2.0f);
        }

        if (shapeDragActive) { // pratinjau bentuk
            int cx, cy;
            toCell(mx, my, cx, cy);
            cx = std::clamp(cx, 0, std::max(0, board.w - 1));
            cy = std::clamp(cy, 0, std::max(0, board.h - 1));
            const int x0 = std::min(shapeStartX, cx), y0 = std::min(shapeStartY, cy);
            const int x1 = std::max(shapeStartX, cx), y1 = std::max(shapeStartY, cy);
            ImVec2 p0, p1;
            cellToScreen(x0, y0, p0, p1);
            ImVec2 q0, q1;
            cellToScreen(x1 + 1, y1 + 1, q0, q1);
            ImDrawList* sdl = ImGui::GetForegroundDrawList();
            if (st.shapeKind == 1)
                sdl->AddCircle(ImVec2((p0.x + q0.x) * 0.5f, (p0.y + q0.y) * 0.5f),
                               std::min(q0.x - p0.x, q0.y - p0.y) * 0.5f,
                               IM_COL32(255, 220, 120, 220), 0, 1.5f);
            else
                sdl->AddRect(p0, q0, IM_COL32(255, 220, 120, 220), 0.0f, 0, 1.5f);
        }

        // Label komponen: semua ref saat aktif, selected/hover selalu tampil.
        {
            const BoardPalette lp = boardPalette(st.skin, st.darkTheme);
            const bool showAll = st.showComponentLabels && cam.zoom >= 2.5f &&
                                 board.components.size() <= 400;
            ImDrawList* ldl = ImGui::GetForegroundDrawList();
            ImFont* font = ImGui::GetFont();
            for (int i = 0; i < (int)board.components.size(); ++i) {
                const bool emphasize = (i == st.selectedComponent) ||
                                       (i == st.hoverComponent);
                if (!showAll && !emphasize) continue;
                const Component& c = board.components[i];
                int x0, y0, x1, y1;
                componentBodyRect(c, x0, y0, x1, y1);
                ImVec2 s0, s1;
                cellToScreen(x0, y0, s0, s1);
                char label[96];
                if (emphasize)
                    std::snprintf(label, sizeof(label), "%s  %s", c.ref.c_str(),
                                  componentKindName(c.kind));
                else
                    std::snprintf(label, sizeof(label), "%s", c.ref.c_str());
                const float fs = std::clamp(cam.zoom * (emphasize ? 0.95f : 0.85f),
                                            12.0f, emphasize ? 28.0f : 24.0f);
                ImVec2 tp(s0.x, s0.y - fs - 2.0f);
                if (tp.y < st.canvasY + 2.0f) tp.y = s1.y + 2.0f;
                const ImU32 col = emphasize
                                      ? IM_COL32(255, 220, 90, 255)
                                      : IM_COL32((int)std::lround(lp.silk[0] * 255.0f),
                                                 (int)std::lround(lp.silk[1] * 255.0f),
                                                 (int)std::lround(lp.silk[2] * 255.0f),
                                                 235);
                ldl->AddText(font, fs, ImVec2(tp.x + 1.0f, tp.y + 1.0f),
                             IM_COL32(0, 0, 0, 190), label);
                ldl->AddText(font, fs, tp, col, label);
                if (cam.zoom >= 9.0f) {
                    const ComponentSpec& spec = componentSpec(c.kind);
                    const float pfs = std::clamp(cam.zoom * 0.55f, 10.0f, 18.0f);
                    for (int k = 0; k < (int)spec.pins.size(); ++k) {
                        const char* pn = spec.pins[k].name;
                        if (!pn || !pn[0]) continue;
                        const GridPt p = componentPinWorld(c, k);
                        ImVec2 q0, q1;
                        cellToScreen(p.x, p.y, q0, q1);
                        const ImVec2 tsz = font->CalcTextSizeA(pfs, FLT_MAX, 0.0f, pn);
                        const ImVec2 pp((q0.x + q1.x) * 0.5f - tsz.x * 0.5f,
                                        q0.y - pfs - 2.0f);
                        ldl->AddText(font, pfs, ImVec2(pp.x + 1.0f, pp.y + 1.0f),
                                     IM_COL32(0, 0, 0, 190), pn);
                        ldl->AddText(font, pfs, pp,
                                     IM_COL32(255, 226, 120, 245), pn);
                    }
                }
            }
        }

        // Ratline (koneksi belum dirutekan) + label nama net.
        {
            const bool showAll = st.showNetLabels && board.nets.size() <= 16 &&
                                 cam.zoom >= 6.0f;
            static const ImU32 palette[8] = {
                IM_COL32(120, 190, 255, 255), IM_COL32(255, 170, 90, 255),
                IM_COL32(140, 220, 150, 255), IM_COL32(230, 140, 230, 255),
                IM_COL32(240, 220, 110, 255), IM_COL32(120, 220, 220, 255),
                IM_COL32(255, 130, 150, 255), IM_COL32(180, 180, 250, 255),
            };
            auto netColor = [&](int i) { return palette[i % 8]; };
            auto withA = [](ImU32 c, int a) { return (c & 0x00FFFFFFu) | ((ImU32)a << 24); };
            auto center = [&](const Pin& p, ImVec2& out) {
                ImVec2 a, b;
                cellToScreen(p.x, p.y, a, b);
                out = ImVec2((a.x + b.x) * 0.5f, (a.y + b.y) * 0.5f);
            };
            auto dashed = [&](ImDrawList* dl, ImVec2 a, ImVec2 b, ImU32 col, float th) {
                const float dx = b.x - a.x, dy = b.y - a.y;
                const float len = std::sqrt(dx * dx + dy * dy);
                if (len < 1.0f) return;
                const float ux = dx / len, uy = dy / len;
                for (float t = 0.0f; t < len; t += 9.0f) {
                    const float t1 = std::min(t + 5.0f, len);
                    dl->AddLine(ImVec2(a.x + ux * t, a.y + uy * t),
                                ImVec2(a.x + ux * t1, a.y + uy * t1), col, th);
                }
            };
            ImDrawList* ndl = ImGui::GetForegroundDrawList();
            std::vector<ImVec4> placedLabels;
            for (int i = 0; i < (int)board.nets.size(); ++i) {
                const bool active = (i == st.selectedNet) ||
                                    (st.selectedNet < 0 && i == st.hoverNet);
                if (!active && !showAll) continue;
                const Net& net = board.nets[i];
                if (net.pins.empty()) continue;
                const ImU32 col = netColor(i);
                if (st.showRatlines && net.pins.size() >= 2 &&
                    (!net.routed || active)) {
                    // MST sederhana (Prim) untuk ratline antar pin.
                    const int n = (int)net.pins.size();
                    std::vector<char> used(n, 0);
                    std::vector<int> dist(n, 1 << 30), from(n, 0);
                    dist[0] = 0;
                    ImVec2 sa, sb;
                    for (int k = 0; k < n; ++k) {
                        int best = -1;
                        for (int j = 0; j < n; ++j)
                            if (!used[j] && (best < 0 || dist[j] < dist[best])) best = j;
                        if (best < 0) break;
                        used[best] = 1;
                        if (k > 0) {
                            center(net.pins[from[best]], sa);
                            center(net.pins[best], sb);
                            dashed(ndl, sa, sb, withA(col, active ? 190 : 55),
                                   active ? 1.3f : 1.0f);
                        }
                        for (int j = 0; j < n; ++j) {
                            if (used[j]) continue;
                            const int dx = net.pins[j].x - net.pins[best].x;
                            const int dy = net.pins[j].y - net.pins[best].y;
                            const int d2 = dx * dx + dy * dy;
                            if (d2 < dist[j]) { dist[j] = d2; from[j] = best; }
                        }
                    }
                }
                if (st.showNetLabels && (active || showAll)) {
                    ImVec2 anchor;
                    center(net.pins[0], anchor);
                    char nl[80];
                    std::snprintf(nl, sizeof(nl), "%s", net.name.c_str());
                    const float fs = ImGui::GetFontSize();
                    const ImVec2 ts = ImGui::CalcTextSize(nl);
                    const float bw = ts.x + 6.0f, bh = ts.y + 2.0f;
                    ImVec2 tp(anchor.x + 5.0f, anchor.y - fs - 3.0f);
                    tp.x = std::clamp(tp.x, st.canvasX + 2.0f,
                                      st.canvasX + st.canvasW - bw - 4.0f);
                    tp.y = std::clamp(tp.y, st.canvasY + 2.0f,
                                      st.canvasY + st.canvasH - bh - 4.0f);
                    auto hits = [&](const ImVec2& q) {
                        const ImVec4 r(q.x - 3.0f, q.y - 1.0f,
                                       q.x + ts.x + 3.0f, q.y + ts.y + 1.0f);
                        for (const ImVec4& o : placedLabels)
                            if (r.x < o.z && r.z > o.x && r.y < o.w && r.w > o.y)
                                return true;
                        return false;
                    };
                    for (int tries = 0; tries < 16 && hits(tp); ++tries) {
                        tp.y += fs + 4.0f;
                        if (tp.y + bh > st.canvasY + st.canvasH - 4.0f)
                            tp.y = st.canvasY + 2.0f + (tries % 4) * (fs + 4.0f);
                    }
                    placedLabels.push_back(ImVec4(tp.x - 3.0f, tp.y - 1.0f,
                                                 tp.x + ts.x + 3.0f, tp.y + ts.y + 1.0f));
                    ndl->AddRectFilled(ImVec2(tp.x - 3.0f, tp.y - 1.0f),
                                       ImVec2(tp.x + ts.x + 3.0f, tp.y + ts.y + 1.0f),
                                       IM_COL32(14, 18, 26, 225), 3.0f);
                    ndl->AddRect(ImVec2(tp.x - 3.0f, tp.y - 1.0f),
                                 ImVec2(tp.x + ts.x + 3.0f, tp.y + ts.y + 1.0f),
                                 withA(col, active ? 220 : 110), 3.0f, 0, 1.0f);
                    ndl->AddText(tp, withA(col, active ? 255 : 200), nl);
                }
            }
        }

        // Preview manual route: waypoint + garis ke kursor.
        if (st.tool == ToolMode::ManualRoute && st.manualActive &&
            !st.manualPoints.empty()) {
            ImDrawList* mrdl = ImGui::GetForegroundDrawList();
            auto layerColor = [](int l) {
                return (l == 0) ? IM_COL32(240, 96, 96, 230) : IM_COL32(96, 168, 240, 230);
            };
            auto centerOf = [&](int x, int y, ImVec2& out) {
                ImVec2 a, b;
                cellToScreen(x, y, a, b);
                out = ImVec2((a.x + b.x) * 0.5f, (a.y + b.y) * 0.5f);
            };
            ImVec2 prev{};
            bool havePrev = false;
            for (size_t i = 0; i < st.manualPoints.size(); ++i) {
                ImVec2 cur{};
                centerOf(st.manualPoints[i].x, st.manualPoints[i].y, cur);
                if (havePrev)
                    mrdl->AddLine(prev, cur, layerColor(st.manualPoints[i - 1].l), 2.5f);
                mrdl->AddCircleFilled(cur, 4.0f, layerColor(st.manualPoints[i].l));
                prev = cur;
                havePrev = true;
            }
            if (st.hoverCellX > -1000000) {
                ImVec2 cur{};
                centerOf(st.hoverCellX, st.hoverCellY, cur);
                mrdl->AddLine(prev, cur, layerColor(st.manualLayer), 1.5f);
            }
        }

        // Crosshair, sorot sel, dan hint alat di kanvas.
        if (overCanvas) {
            ImDrawList* cdl = ImGui::GetForegroundDrawList();
            if (st.hoverCellX > -1000000) {
                ImVec2 s0, s1;
                cellToScreen(st.hoverCellX, st.hoverCellY, s0, s1);
                cdl->AddRect(s0, s1, IM_COL32(120, 180, 255, 150), 0.0f, 0, 1.0f);
                const float hx = (s0.x + s1.x) * 0.5f;
                const float hy = (s0.y + s1.y) * 0.5f;
                cdl->AddLine(ImVec2(st.canvasX, hy),
                             ImVec2(st.canvasX + st.canvasW, hy),
                             IM_COL32(120, 180, 255, 36));
                cdl->AddLine(ImVec2(hx, st.canvasY),
                             ImVec2(hx, st.canvasY + st.canvasH),
                             IM_COL32(120, 180, 255, 36));
            }
            const char* hint = "";
            if (st.tool == ToolMode::Select)
                hint = "Select · drag to move · Space+drag pan";
            else if (st.tool == ToolMode::Place)
                hint = "Place · click to drop · Space+drag pan";
            else if (st.tool == ToolMode::ManualRoute)
                hint = st.manualActive ? "Manual · waypoints · V layer · Esc cancel"
                                       : "Manual · click a pin";
            else if (st.tool == ToolMode::Text)
                hint = "Text · click to place";
            else if (st.tool == ToolMode::Shape)
                hint = "Shape · drag to draw";
            cdl->AddText(ImVec2(st.canvasX + 8.0f, st.canvasY + 8.0f),
                         IM_COL32(160, 190, 230, 190), hint);
            if (st.tool != ToolMode::Select) ImGui::SetMouseCursor(ImGuiMouseCursor_Hand);
        }
        ImGui::GetForegroundDrawList()->PopClipRect();
        }

        // Undo/redo via keyboard (Ctrl+Z / Ctrl+Y).
        if (!st.showWelcome && !running && !io.WantTextInput && io.KeyCtrl) {
            if (ImGui::IsKeyPressed(ImGuiKey_Z, false) && commandStack.undo()) {
                applyBoard(board);
                st.boardDirty = true;
            }
            if (ImGui::IsKeyPressed(ImGuiKey_Y, false) && commandStack.redo()) {
                applyBoard(board);
                st.boardDirty = true;
            }
        }

        // Shortcut global: R route, Esc batal, F fit, +/- zoom, 1/2 layer, Ctrl+S/O.
        if (!st.showWelcome && !io.WantTextInput) {
            if (!running && ImGui::IsKeyPressed(ImGuiKey_R, false)) requestRouteGuarded();
            if (ImGui::IsKeyPressed(ImGuiKey_Escape, false)) {
                if (running)
                    cancelFlag.store(true);
                else if (st.manualActive)
                    cancelManual();
                else
                    st.tool = ToolMode::Select;
            }
            if (st.manualActive) {
                if (ImGui::IsKeyPressed(ImGuiKey_V, false))
                    st.manualLayer = 1 - st.manualLayer;
                if (ImGui::IsKeyPressed(ImGuiKey_Backspace, false) &&
                    st.manualPoints.size() > 1)
                    st.manualPoints.pop_back();
            }
            if (!running && !st.manualActive && st.selectedAnnotation != -1) {
                if (ImGui::IsKeyPressed(ImGuiKey_Delete, false) ||
                    ImGui::IsKeyPressed(ImGuiKey_Backspace, false))
                    st.requestDeleteAnnotation = true;
            }
            if (!running && !st.manualActive && st.selectedComponent >= 0) {
                if (ImGui::IsKeyPressed(ImGuiKey_Delete, false) ||
                    ImGui::IsKeyPressed(ImGuiKey_Backspace, false))
                    st.requestDeleteComponent = true;
                if (ImGui::IsKeyPressed(ImGuiKey_RightBracket, false))
                    st.requestRotateComponent = true;
            } else if (!running && !st.manualActive &&
                       st.selectedAnnotation == -1 && st.selectedNet >= 0 &&
                       st.selectedNet < (int)board.nets.size()) {
                if (ImGui::IsKeyPressed(ImGuiKey_Delete, false) ||
                    ImGui::IsKeyPressed(ImGuiKey_Backspace, false))
                    st.requestDeleteSelection = true;
            }
            if (ImGui::IsKeyPressed(ImGuiKey_F, false)) st.requestFit = true;
            if (!io.KeyCtrl && ImGui::IsKeyPressed(ImGuiKey_B, false))
                st.skin = (st.skin == BoardSkin::Pcb) ? BoardSkin::Protoboard
                                                      : BoardSkin::Pcb;
            if (!io.KeyCtrl && ImGui::IsKeyPressed(ImGuiKey_T, false))
                st.tool = ToolMode::Text;
            if (!io.KeyCtrl && ImGui::IsKeyPressed(ImGuiKey_G, false))
                st.tool = ToolMode::Shape;
            if (ImGui::IsKeyPressed(ImGuiKey_Equal, false) ||
                ImGui::IsKeyPressed(ImGuiKey_KeypadAdd, false))
                cam.zoomAt(cFBw * 0.5f, cFBh * 0.5f, 1.0f, 0.5f, 200.0f);
            if (ImGui::IsKeyPressed(ImGuiKey_Minus, false) ||
                ImGui::IsKeyPressed(ImGuiKey_KeypadSubtract, false))
                cam.zoomAt(cFBw * 0.5f, cFBh * 0.5f, -1.0f, 0.5f, 200.0f);
            if (ImGui::IsKeyPressed(ImGuiKey_1, false)) st.showLayer[0] = !st.showLayer[0];
            if (ImGui::IsKeyPressed(ImGuiKey_2, false)) st.showLayer[1] = !st.showLayer[1];
            if (ImGui::IsKeyPressed(ImGuiKey_3, false)) st.showLayer[2] = !st.showLayer[2];
            if (ImGui::IsKeyPressed(ImGuiKey_4, false)) st.showLayer[3] = !st.showLayer[3];
            if (io.KeyCtrl && ImGui::IsKeyPressed(ImGuiKey_S, false)) st.requestSave = true;
            if (io.KeyCtrl && ImGui::IsKeyPressed(ImGuiKey_O, false)) st.requestOpen = true;
            if (io.KeyCtrl && ImGui::IsKeyPressed(ImGuiKey_N, false)) st.requestNew = true;
        }

        // === Status bar (setelah input agar koordinat mutakhir) ===
        st.zoom = cam.zoom;
        const int infoNet = (st.selectedNet >= 0) ? st.selectedNet : st.hoverNet;
        const char* selectedName = (infoNet >= 0 && infoNet < (int)board.nets.size())
                                       ? board.nets[infoNet].name.c_str()
                                       : nullptr;
        drawStatusBar(st, selectedName);

        if (st.showMergeConfirm) {
            ImGui::OpenPopup("Merge nets?");
            st.showMergeConfirm = false;
        }
        if (ImGui::BeginPopupModal("Merge nets?", nullptr,
                                   ImGuiWindowFlags_AlwaysAutoResize)) {
            const bool fieldsOk =
                st.mergeFromNet >= 0 && st.mergeFromNet < (int)board.nets.size() &&
                st.mergeComp >= 0 && st.mergeComp < (int)board.components.size() &&
                st.mergePin >= 0 &&
                st.mergePin < componentPinCount(board.components[st.mergeComp]);
            if (!fieldsOk) {
                ImGui::CloseCurrentPopup();
            } else {
                const Component& tc = board.components[st.mergeComp];
                const ComponentSpec& spec = componentSpec(tc.kind);
                const char* pinName = spec.pins[st.mergePin].name;
                const std::string srcName = board.nets[st.mergeFromNet].name;
                const int targetNet = findNetIndex(board, st.mergeTargetNet);
                const int targetPins = (targetNet >= 0)
                                           ? (int)board.nets[targetNet].pins.size()
                                           : 0;
                ImGui::TextWrapped("Move pin %s.%s from %s to %s?", tc.ref.c_str(),
                                   pinName, st.mergeTargetNet.c_str(),
                                   srcName.c_str());
                if (targetPins > 1)
                    ImGui::TextColored(ImVec4(1.0f, 0.78f, 0.35f, 1.0f),
                                       "Target net has %d pins; only this pin moves.",
                                       targetPins);
                ImGui::Spacing();
                if (ImGui::Button("Connect & Route", ImVec2(180.0f, 0.0f))) {
                    Board merged = board;
                    std::string err = "pin move failed";
                    bool ok = false;
                    SetComponentPinNetCommand mergeCmd(merged, st.mergeComp, st.mergePin,
                                                       srcName);
                    if (!mergeCmd.valid()) {
                        err = "invalid target pin";
                    } else {
                        mergeCmd.apply();
                        const int srcNet = findNetIndex(merged, srcName);
                        if (srcNet < 0) {
                            err = "source net missing";
                        } else {
                            std::vector<GridPt> pts = st.manualPoints;
                            const GridPt target =
                                componentPinWorld(merged.components[st.mergeComp],
                                                  st.mergePin);
                            pts.push_back(target);
                            const ManualRouteResult res =
                                buildManualRoute(merged, srcNet, pts);
                            if (!res.ok) {
                                err = res.error;
                            } else {
                                ManualRouteCommand routeCmd(merged, srcNet,
                                                            res.cells, false);
                                if (!routeCmd.valid()) {
                                    err = "merged route invalid";
                                } else {
                                    routeCmd.apply();
                                    ok = true;
                                }
                            }
                        }
                    }
                    if (ok) {
                        auto cmd = std::make_unique<ReplaceBoardCommand>(
                            board, std::move(merged));
                        if (commandStack.execute(std::move(cmd))) {
                            applyBoard(board);
                            st.boardDirty = true;
                            const int newNet = findNetIndex(board, srcName);
                            st.selectedNet = newNet;
                            st.toastMsg = "Connected to " + srcName;
                            st.toastKind = 1;
                            st.toastUntil = st.now + 2.5;
                            st.manualActive = false;
                            st.manualNet = -1;
                            st.manualLayer = 0;
                            st.manualPoints.clear();
                        } else {
                            ok = false;
                            err = "connect command failed";
                        }
                    }
                    if (!ok) {
                        st.toastMsg = "Connect failed: " + err;
                        st.toastKind = 2;
                        st.toastUntil = st.now + 3.5;
                    }
                    st.mergeComp = -1;
                    st.mergePin = -1;
                    st.mergeFromNet = -1;
                    st.mergeTargetNet.clear();
                    ImGui::CloseCurrentPopup();
                }
                ImGui::SameLine();
                if (ImGui::Button("Cancel", ImVec2(80.0f, 0.0f))) {
                    st.mergeComp = -1;
                    st.mergePin = -1;
                    st.mergeFromNet = -1;
                    st.mergeTargetNet.clear();
                    ImGui::CloseCurrentPopup();
                }
            }
            ImGui::EndPopup();
        }

        // === File I/O (modal + aksi) ===
        FileDialogAction fileAct;
        drawFileDialogs(st, fileAct);
        if (!st.recentOpenPath.empty()) {
            if (running) {
                st.toastMsg = "Stop routing first";
                st.toastKind = 2;
                st.toastUntil = st.now + 2.0;
            } else {
                fileAct.doOpen = true;
                fileAct.openPath = st.recentOpenPath;
            }
            st.recentOpenPath.clear();
        }
        if (fileAct.doNew && !running) {
            board = makeRandomBoard(fileAct.w, fileAct.h, fileAct.nets, fileAct.seed,
                                    fileAct.layers);
            commandStack.clear();
            st.selectedNet = -1;
            st.selectedComponent = -1;
            st.tool = ToolMode::Select;
            applyBoard(board);
            resetRouteState();
            st.requestFit = true;
            st.boardFile.clear();
            st.boardDirty = false;
            st.ioError.clear();
        }
        if (fileAct.doOpen) {
            if (running) {
                st.ioError = "Stop routing before opening a file";
                st.showOpenBoard = true;
            } else {
                Board tmp;
                std::string err;
                if (loadBoard(fileAct.openPath, tmp, &err)) {
                    board = std::move(tmp);
                    commandStack.clear();
                    st.selectedNet = -1;
                    st.selectedComponent = -1;
                    st.tool = ToolMode::Select;
                    applyBoard(board);
                    resetRouteState();
                    st.requestFit = true;
                    st.boardFile = fileAct.openPath;
                    st.recent.add(fileAct.openPath);
                    st.boardDirty = false;
                    st.ioError.clear();
                } else {
                    st.ioError = err;
                    st.showOpenBoard = true;
                }
            }
        }
        if (fileAct.doSaveAs) {
            std::string err;
            if (saveBoard(board, fileAct.savePath, &err)) {
                st.boardFile = fileAct.savePath;
                st.recent.add(fileAct.savePath);
                st.boardDirty = false;
                st.ioError.clear();
            } else {
                st.ioError = err;
                st.showSaveAs = true;
            }
        }
        if (fileAct.doExportSvg) {
            writeSvg(board, fileAct.exportPath);
            std::ifstream chk(fileAct.exportPath);
            if (!chk) {
                st.ioError = "SVG write failed: " + fileAct.exportPath;
                st.showExportSvg = true;
            }
        }
        if (st.requestSave) {
            st.requestSave = false;
            if (st.boardFile.empty()) {
                if (st.ioPath[0] == '\0')
                    std::snprintf(st.ioPath, sizeof(st.ioPath), "%s", "board.srboard");
                st.showSaveAs = true;
            } else {
                std::string err;
                if (saveBoard(board, st.boardFile, &err)) {
                    st.recent.add(st.boardFile);
                    st.boardDirty = false;
                    st.ioError.clear();
                } else {
                    st.ioError = err;
                    st.showSaveAs = true;
                }
            }
        }

        // Judul jendela: nama file + penanda dirty.
        {
            std::string title = "Silkroute PCB";
            if (st.boardFile.empty())
                title += " - Untitled";
            else
                title += " - " + std::filesystem::path(st.boardFile).filename().string();
            if (st.boardDirty) title += " *";
            if (title != lastTitle) {
                glfwSetWindowTitle(window, title.c_str());
                lastTitle = title;
            }
        }

        // Selftest UI opsional: canvas rect valid + round-trip save/load + SVG.
        if (selftestUi && frame == 2) {
            const std::string p = "/tmp/silkroute_selftest.srboard";
            const std::string sp = "/tmp/silkroute_selftest.svg";
            std::string err;
            const bool canvasOk = st.canvasW > 50.0f && st.canvasH > 50.0f;
            const bool saved = saveBoard(board, p, &err);
            Board rb;
            const bool loaded = saved && loadBoard(p, rb, &err);
            const bool same = loaded && rb.w == board.w && rb.h == board.h &&
                              rb.nets.size() == board.nets.size();
            writeSvg(board, sp);
            std::ifstream chk(sp);
            const bool svgOk = chk.good();
            std::printf("[selftest-ui] canvas=%dx%d canvasOk=%d save=%d load=%d same=%d svg=%d err=%s\n",
                        (int)st.canvasW, (int)st.canvasH, canvasOk ? 1 : 0, saved ? 1 : 0,
                        loaded ? 1 : 0, same ? 1 : 0, svgOk ? 1 : 0,
                        err.empty() ? "-" : err.c_str());
            std::fflush(stdout);
        }

        // Selftest nav: komponen, command undo/redo, dan round-trip IO.
        if (selftestNav && frame == 2) {
            const std::string p = "/tmp/silkroute_nav.srboard";
            std::string err;
            Board rb;
            const bool saved = saveBoard(board, p, &err);
            const bool loaded = saved && loadBoard(p, rb, &err);
            const bool same = loaded && rb.components.size() == board.components.size() &&
                              rb.nets.size() == board.nets.size();
            Board test = board;
            CommandStack ts;
            auto add = std::make_unique<AddComponentCommand>(test, ComponentKind::Led, 2, 26,
                                                             0, "D9");
            const bool addOk = ts.execute(std::move(add)) &&
                               test.components.size() == board.components.size() + 1;
            const bool undoOk = ts.undo() && test.components.size() == board.components.size();
            const bool redoOk = ts.redo() &&
                                test.components.size() == board.components.size() + 1;

            Board mr = board;
            Net man;
            man.name = "MAN";
            man.pins = {{1, 1}, {6, 1}};
            mr.nets.push_back(man);
            const int manNet = (int)mr.nets.size() - 1;
            const ManualRouteResult mres = buildManualRoute(
                mr, manNet, std::vector<GridPt>{{1, 1, 0}, {6, 1, 0}});
            CommandStack ms;
            auto mcmd = std::make_unique<ManualRouteCommand>(mr, manNet, mres.cells, true);
            const bool mapply = mres.ok && ms.execute(std::move(mcmd)) &&
                                mr.nets[manNet].route.size() == mres.cells.size();
            const bool mundo = ms.undo() && mr.nets[manNet].route.empty();

            std::printf("[selftest-nav] components=%d nets=%d save=%d load=%d same=%d "
                        "add=%d undo=%d redo=%d mroute=%d mapply=%d mundo=%d err=%s\n",
                        (int)board.components.size(), (int)board.nets.size(), saved ? 1 : 0,
                        loaded ? 1 : 0, same ? 1 : 0, addOk ? 1 : 0, undoOk ? 1 : 0,
                        redoOk ? 1 : 0, mres.ok ? 1 : 0, mapply ? 1 : 0, mundo ? 1 : 0,
                        err.empty() ? "-" : err.c_str());
            std::fflush(stdout);

            // T6: alur integrasi add -> manual route (lock) -> auto-route ->
            // route manual bertahan -> save -> load -> verify.
            auto routeEq = [](const std::vector<GridPt>& a, const std::vector<GridPt>& b) {
                if (a.size() != b.size()) return false;
                for (size_t i = 0; i < a.size(); ++i)
                    if (a[i].x != b[i].x || a[i].y != b[i].y || a[i].l != b[i].l)
                        return false;
                return true;
            };
            Board flow;
            flow.w = 30;
            flow.h = 20;
            flow.layers = 2;
            CommandStack fs;
            const bool flowAdd =
                fs.execute(std::make_unique<AddComponentCommand>(
                    flow, ComponentKind::Resistor, 2, 2, 0, "R1")) &&
                fs.execute(std::make_unique<AddComponentCommand>(
                    flow, ComponentKind::Resistor, 10, 10, 0, "R2"));
            const bool flowMerge =
                fs.execute(std::make_unique<SetComponentPinNetCommand>(flow, 0, 1, "R1.1")) &&
                fs.execute(std::make_unique<SetComponentPinNetCommand>(flow, 1, 1, "R2.1"));
            const int flowNet = findNetIndex(flow, "R1.1");
            const ManualRouteResult flowMres =
                buildManualRoute(flow, flowNet,
                                 std::vector<GridPt>{{2, 2, 0}, {4, 2, 0}});
            const bool flowManual =
                flowMres.ok &&
                fs.execute(std::make_unique<ManualRouteCommand>(
                    flow, flowNet, flowMres.cells, true));
            const bool flowLocked = flow.nets[flowNet].locked;
            const std::vector<GridPt> manualRoute = flow.nets[flowNet].route;
            Router flowRouter;
            const RouteStats flowStats = flowRouter.route(flow);
            const bool flowPersist = flow.nets[flowNet].locked &&
                                     routeEq(flow.nets[flowNet].route, manualRoute);
            const VerifyResult flowVerify = verify(flow);

            const std::string fp = "/tmp/silkroute_t6.srboard";
            std::string ferr;
            const bool flowSaved = saveBoard(flow, fp, &ferr);
            Board flowLoaded;
            const bool flowLoad = flowSaved && loadBoard(fp, flowLoaded, &ferr);
            const bool flowSame = flowLoad && flowLoaded.nets.size() == flow.nets.size() &&
                                  flowLoaded.nets[flowNet].locked &&
                                  routeEq(flowLoaded.nets[flowNet].route, manualRoute);

            std::printf("[selftest-t6] add=%d merge=%d manual=%d locked=%d "
                        "autoroute=%d persist=%d verify=%s load=%d same=%d\n",
                        flowAdd ? 1 : 0, flowMerge ? 1 : 0, flowManual ? 1 : 0,
                        flowLocked ? 1 : 0, flowStats.routedNets > 0 ? 1 : 0,
                        flowPersist ? 1 : 0, flowVerify.ok ? "OK" : "FAIL",
                        flowLoad ? 1 : 0, flowSame ? 1 : 0);
            std::fflush(stdout);
        }

        // === Aksi tombol ===
        if (welcomeAct.type != WelcomeAction::Type::None) {
            switch (welcomeAct.type) {
                case WelcomeAction::Type::Create:
                    board = makeTemplateBoard(welcomeAct.tmpl, welcomeAct.w, welcomeAct.h);
                    commandStack.clear();
                    st.selectedNet = -1;
                    st.selectedComponent = -1;
                    st.selectedAnnotation = -1;
                    st.tool = ToolMode::Select;
                    st.boardFile.clear();
                    st.boardDirty = false;
                    applyBoard(board);
                    resetRouteState();
                    st.requestFit = true;
                    st.showWelcome = false;
                    st.booting = false;
                    st.toastMsg = "New board ready";
                    st.toastKind = 1;
                    st.toastUntil = st.now + 2.5;
                    break;
                case WelcomeAction::Type::Open:
                    st.showWelcome = false;
                    st.booting = false;
                    if (!welcomeAct.path.empty())
                        st.recentOpenPath = welcomeAct.path;
                    else
                        st.requestOpen = true;
                    break;
                case WelcomeAction::Type::Quit:
                    glfwSetWindowShouldClose(window, 1);
                    break;
                default:
                    break;
            }
        }
        selectedMode = (Mode)st.modeIndex;
        if (st.requestClearRoutes || st.requestRetryRoute) {
            const bool retry = st.requestRetryRoute;
            st.requestClearRoutes = false;
            st.requestRetryRoute = false;
            if (!running) {
                Board after = board;
                const int cleared = clearAutoRoutes(after);
                if (cleared > 0) {
                    auto cmd = std::make_unique<ReplaceBoardCommand>(board, std::move(after));
                    if (commandStack.execute(std::move(cmd))) {
                        applyBoard(board);
                        st.boardDirty = true;
                    }
                }
                if (retry) {
                    requestRouteGuarded();
                } else if (cleared > 0) {
                    st.toastMsg = "Cleared " + std::to_string(cleared) + " auto routes";
                    st.toastKind = 1;
                    st.toastUntil = st.now + 2.5;
                } else {
                    st.toastMsg = "No auto routes to clear";
                    st.toastKind = 0;
                    st.toastUntil = st.now + 2.0;
                }
            }
        }
        if (st.requestRoute) {
            st.requestRoute = false;
            requestRouteGuarded();
        }
        if (st.requestCancel) { st.requestCancel = false; cancelFlag.store(true); }
        if (st.requestUndo) {
            st.requestUndo = false;
            if (!running && commandStack.undo()) {
                applyBoard(board);
                st.boardDirty = true;
            }
        }
        if (st.requestRedo) {
            st.requestRedo = false;
            if (!running && commandStack.redo()) {
                applyBoard(board);
                st.boardDirty = true;
            }
        }
        if (st.requestRotateComponent) {
            st.requestRotateComponent = false;
            if (!running && st.selectedComponent >= 0 &&
                st.selectedComponent < (int)board.components.size()) {
                const int next = (board.components[st.selectedComponent].rotation + 90) % 360;
                auto cmd = std::make_unique<RotateComponentCommand>(board, st.selectedComponent, next);
                if (commandStack.execute(std::move(cmd))) {
                    applyBoard(board);
                    st.boardDirty = true;
                    st.toastMsg = "Component rotated";
                    st.toastKind = 1;
                    st.toastUntil = st.now + 1.8;
                } else {
                    Component rotated = board.components[st.selectedComponent];
                    rotated.rotation = next;
                    const std::string ref =
                        componentOverlapRef(board, rotated, st.selectedComponent);
                    st.toastMsg = ref.empty()
                                      ? "Invalid rotation (out of board or collision)"
                                      : "Overlaps " + ref;
                    st.toastKind = 2;
                    st.toastUntil = st.now + 2.5;
                }
            }
        }
        if (st.requestSetNetColor) {
            st.requestSetNetColor = false;
            if (!running && st.selectedNet >= 0 &&
                st.selectedNet < (int)board.nets.size()) {
                Net& n = board.nets[st.selectedNet];
                if (st.netColorIsAuto) {
                    n.hasColor = false;
                } else {
                    n.hasColor = true;
                    for (int i = 0; i < 3; ++i) n.color[i] = st.netColorEdit[i];
                }
                applyBoard(board);
                st.boardDirty = true;
            }
        }
        if (st.requestDeleteSelection) {
            st.requestDeleteSelection = false;
            if (!running) {
                if (st.selectedAnnotation != -1) {
                    st.requestDeleteAnnotation = true;
                } else if (st.selectedComponent >= 0) {
                    st.requestDeleteComponent = true;
                } else if (st.selectedNet >= 0 &&
                           st.selectedNet < (int)board.nets.size() &&
                           !board.nets[st.selectedNet].route.empty()) {
                    st.requestClearNetRoute = true;
                }
            }
        }
        if (st.requestDeleteComponent) {
            st.requestDeleteComponent = false;
            if (!running && st.selectedComponent >= 0 &&
                st.selectedComponent < (int)board.components.size()) {
                auto cmd = std::make_unique<DeleteComponentCommand>(board, st.selectedComponent);
                if (commandStack.execute(std::move(cmd))) {
                    st.selectedComponent = -1;
                    applyBoard(board);
                    st.boardDirty = true;
                    st.toastMsg = "Component deleted";
                    st.toastKind = 1;
                    st.toastUntil = st.now + 1.8;
                }
            }
        }
        if (st.requestDeleteAnnotation) {
            st.requestDeleteAnnotation = false;
            const int a = st.selectedAnnotation;
            bool removed = false;
            if (a >= 0 && a < (int)board.texts.size()) {
                board.texts.erase(board.texts.begin() + a);
                removed = true;
            } else if (a <= -2) {
                const int si = -2 - a;
                if (si >= 0 && si < (int)board.shapes.size()) {
                    board.shapes.erase(board.shapes.begin() + si);
                    removed = true;
                }
            }
            if (removed) {
                st.selectedAnnotation = -1;
                applyBoard(board);
                st.boardDirty = true;
                st.toastMsg = "Annotation deleted";
                st.toastKind = 1;
                st.toastUntil = st.now + 1.8;
            }
        }
        if (st.requestClearNetRoute) {
            st.requestClearNetRoute = false;
            const int n = st.selectedNet;
            if (!running && n >= 0 && n < (int)board.nets.size()) {
                auto cmd = std::make_unique<ManualRouteCommand>(
                    board, n, std::vector<GridPt>{}, true);
                if (commandStack.execute(std::move(cmd))) {
                    applyBoard(board);
                    st.boardDirty = true;
                    st.toastMsg = "Route " + board.nets[n].name + " deleted";
                    st.toastKind = 1;
                    st.toastUntil = st.now + 2.5;
                }
            }
        }
        if (st.requestUnlockNet) {
            st.requestUnlockNet = false;
            const int n = st.selectedNet;
            if (!running && n >= 0 && n < (int)board.nets.size()) {
                auto cmd = std::make_unique<SetNetLockCommand>(board, n, false);
                if (commandStack.execute(std::move(cmd))) {
                    applyBoard(board);
                    st.boardDirty = true;
                    st.toastMsg = "Unlocked " + board.nets[n].name;
                    st.toastKind = 1;
                    st.toastUntil = st.now + 2.5;
                }
            }
        }
        if (st.requestManualCancel) {
            st.requestManualCancel = false;
            cancelManual();
        }
        if (st.requestSetPinNet) {
            st.requestSetPinNet = false;
            auto cmd = std::make_unique<SetComponentPinNetCommand>(
                board, st.setPinNetComp, st.setPinNetPin, std::string(st.setPinNetName));
            if (commandStack.execute(std::move(cmd))) {
                applyBoard(board);
                st.boardDirty = true;
                st.toastMsg = "Pin net changed";
                st.toastKind = 1;
                st.toastUntil = st.now + 1.8;
            } else {
                st.toastMsg = "Invalid or duplicate net name";
                st.toastKind = 2;
                st.toastUntil = st.now + 2.5;
            }
        }

        // === Gambar board di area kanvas (scissor) ===
        const double renderStart = glfwGetTime();
        int vx = (int)std::lround(cFBx);
        int vTop = (int)std::lround(cFBy);
        int vw = (int)std::lround(cFBw);
        int vh = (int)std::lround(cFBh);
        int vy = fh - vTop - vh;
        if (vw > 0 && vh > 0) {
            const BoardPalette pal = boardPalette(st.skin, st.darkTheme);
            const bool pcb = (st.skin == BoardSkin::Pcb);
            glEnable(GL_SCISSOR_TEST);
            glViewport(vx, vy, vw, vh);
            glScissor(vx, vy, vw, vh);
            glClearColor(pal.workspace[0], pal.workspace[1], pal.workspace[2], 1.0f);
            glClear(GL_COLOR_BUFFER_BIT);

            float viewProj[16];
            cam.buildViewProj(viewProj, vw, vh);
            const float bw = (float)board.w, bh = (float)board.h;

            const float wx0 = (0.0f - cam.panX) / cam.zoom;
            const float wx1 = ((float)vw - cam.panX) / cam.zoom;
            const float wy0 = (0.0f - cam.panY) / cam.zoom;
            const float wy1 = ((float)vh - cam.panY) / cam.zoom;
            float step = 1.0f;
            if (cam.zoom < 2.0f) step = 20.0f;
            else if (cam.zoom < 5.0f) step = 10.0f;
            else if (cam.zoom < 10.0f) step = 5.0f;
            const float lineW = std::max(1.0f / cam.zoom, 0.01f);
            const float fade = std::clamp((cam.zoom - 1.0f) / 4.0f, 0.0f, 1.0f);

            // Substrate + grid, di belakang tembaga.
            overlay.begin(viewProj);
            if (bw > 0.0f && bh > 0.0f) {
                if (pcb) {
                    // Border papan + solder mask hijau.
                    overlay.addRectFilled(-0.42f, -0.42f, bw + 0.42f, bh + 0.42f,
                                          pal.boardEdge[0], pal.boardEdge[1],
                                          pal.boardEdge[2], 1.0f);
                    overlay.addRectFilled(0.0f, 0.0f, bw, bh,
                                          pal.boardFill[0], pal.boardFill[1],
                                          pal.boardFill[2], 1.0f);
                    overlay.addRect(0.10f, 0.10f, bw - 0.10f, bh - 0.10f,
                                    1.0f / cam.zoom, pal.gridMinor[0],
                                    pal.gridMinor[1], pal.gridMinor[2], 0.12f);
                } else {
                    overlay.addRectFilled(0.0f, 0.0f, bw, bh,
                                          pal.boardFill[0], pal.boardFill[1],
                                          pal.boardFill[2], 1.0f);
                }
            }

            if (st.showGrid && bw > 0.0f && bh > 0.0f) {
                const float gx0 = std::max(wx0, 0.0f), gx1 = std::min(wx1, bw);
                const float gy0 = std::max(wy0, 0.0f), gy1 = std::min(wy1, bh);
                const float minorA = (pcb ? 0.030f : 0.040f) * fade;
                const float majorA = (pcb ? 0.060f : 0.100f) * fade;
                for (int i = (int)std::floor(gx0 / step);
                     i <= (int)std::ceil(gx1 / step); ++i) {
                    const float x = (float)i * step;
                    if (x < 0.0f || x > bw) continue;
                    const bool major = (i % 5 == 0);
                    const float a = major ? majorA : minorA;
                    if (a <= 0.001f) continue;
                    const float* gc = major ? pal.gridMajor : pal.gridMinor;
                    overlay.addLine(x, gy0, x, gy1, lineW, gc[0], gc[1], gc[2], a);
                }
                for (int j = (int)std::floor(gy0 / step);
                     j <= (int)std::ceil(gy1 / step); ++j) {
                    const float y = (float)j * step;
                    if (y < 0.0f || y > bh) continue;
                    const bool major = (j % 5 == 0);
                    const float a = major ? majorA : minorA;
                    if (a <= 0.001f) continue;
                    const float* gc = major ? pal.gridMajor : pal.gridMinor;
                    overlay.addLine(gx0, y, gx1, y, lineW, gc[0], gc[1], gc[2], a);
                }
            }

            if (bw > 0.0f && bh > 0.0f) {
                const float edgeW = (pcb ? 2.2f : 1.6f) / cam.zoom;
                if (pcb) {
                    overlay.addRect(0.0f, 0.0f, bw, bh, edgeW,
                                    pal.silk[0], pal.silk[1], pal.silk[2], 0.85f);
                    if (bw > 6.0f && bh > 6.0f) {
                        const float mx[4] = {2.2f, bw - 2.2f, 2.2f, bw - 2.2f};
                        const float my[4] = {2.2f, 2.2f, bh - 2.2f, bh - 2.2f};
                        for (int k = 0; k < 4; ++k) {
                            overlay.addCircleFilled(mx[k], my[k], 0.55f,
                                                    pal.hole[0], pal.hole[1],
                                                    pal.hole[2], 1.0f);
                            overlay.addCircle(mx[k], my[k], 0.40f, 0.15f,
                                              pal.pad[0], pal.pad[1], pal.pad[2], 0.95f);
                            overlay.addCircleFilled(mx[k], my[k], 0.24f,
                                                    pal.hole[0], pal.hole[1],
                                                    pal.hole[2], 1.0f);
                        }
                    }
                } else {
                    overlay.addRect(0.0f, 0.0f, bw, bh, edgeW,
                                    pal.boardEdge[0], pal.boardEdge[1],
                                    pal.boardEdge[2], 0.85f);
                }
                overlay.addLine(-1.0f, 0.0f, 1.0f, 0.0f, lineW,
                                pal.accent[0], pal.accent[1], pal.accent[2], 0.45f);
                overlay.addLine(0.0f, -1.0f, 0.0f, 1.0f, lineW,
                                pal.accent[0], pal.accent[1], pal.accent[2], 0.45f);
            }
            overlay.flush();

            boardRenderer.setSkin(st.skin);
            boardRenderer.setDarkTheme(st.darkTheme);
            boardRenderer.setTrackWidth(st.trackWidth);
            for (int l = 0; l < BoardRenderer::kMaxLayers; ++l)
                boardRenderer.setLayerColorOverride(l, st.hasLayerColor[l],
                                                    st.layerColor[l]);
            boardRenderer.render(viewProj, st.showLayer, st.layerOpacity,
                                 std::min(board.layers, BoardRenderer::kMaxLayers));

            // Body komponen + detail silkscreen.
            ComponentRenderStyle cs;
            cs.skin = st.skin;
            cs.darkTheme = st.darkTheme;
            cs.selected = st.selectedComponent;
            cs.hovered = st.hoverComponent;
            cs.zoom = cam.zoom;
            overlay.begin(viewProj);
            renderComponentBodies(overlay, shownBoard, cs);
            if (st.tool == ToolMode::Place && overCanvas && st.hoverCellX > -1000000) {
                Component ghost = makeComponent((ComponentKind)st.placeKind, st.hoverCellX,
                                                st.hoverCellY, st.placeRotation, "?");
                int gx0, gy0, gx1, gy1;
                componentBodyRect(ghost, gx0, gy0, gx1, gy1);
                const bool ghostOk = placementOkNew(board, ghost);
                const float gr = ghostOk ? 1.00f : 0.95f;
                const float gg = ghostOk ? 0.82f : 0.35f;
                const float gb = ghostOk ? 0.35f : 0.35f;
                overlay.addRect((float)gx0, (float)gy0, (float)gx1, (float)gy1,
                                2.0f / cam.zoom, gr, gg, gb, 0.9f);
                for (int i = 0; i < componentPinCount(ghost); ++i) {
                    const GridPt p = componentPinWorld(ghost, i);
                    overlay.addRectFilled((float)p.x + 0.15f, (float)p.y + 0.15f,
                                          (float)p.x + 0.85f, (float)p.y + 0.85f,
                                          gr, gg, gb, 0.55f);
                }
            }
            overlay.flush();

            // Highlight net terpilih / hover (tipis mengikuti lebar jalur).
            const int hiNet = (st.selectedNet >= 0) ? st.selectedNet : st.hoverNet;
            if (hiNet >= 0 && hiNet < (int)shownBoard.nets.size()) {
                const bool sel = (st.selectedNet == hiNet);
                const float a = sel ? 0.30f : 0.16f;
                const float hr = sel ? 1.00f : 0.80f;
                const float hg = sel ? 0.82f : 0.86f;
                const float hb = sel ? 0.35f : 0.96f;
                const float hw = std::max(st.trackWidth, 0.28f);
                const Net& net = shownBoard.nets[hiNet];
                const int W = board.w, H = board.h;
                std::unordered_set<long long> cells;
                cells.reserve(net.route.size() * 2 + 1);
                auto key = [W, H](int x, int y, int l) {
                    return (long long)l * W * H + (long long)y * W + x;
                };
                for (const auto& c : net.route) cells.insert(key(c.x, c.y, c.l));
                overlay.begin(viewProj);
                for (const auto& c : net.route) {
                    const float cx = c.x + 0.5f, cy = c.y + 0.5f;
                    overlay.addRectFilled(cx - hw * 0.5f, cy - hw * 0.5f,
                                          cx + hw * 0.5f, cy + hw * 0.5f,
                                          hr, hg, hb, a);
                    if (cells.count(key(c.x + 1, c.y, c.l)) && c.x + 1 < W)
                        overlay.addLine(cx, cy, cx + 1.0f, cy, hw, hr, hg, hb, a);
                    if (cells.count(key(c.x, c.y + 1, c.l)) && c.y + 1 < H)
                        overlay.addLine(cx, cy, cx, cy + 1.0f, hw, hr, hg, hb, a);
                }
                for (const auto& p : net.pins)
                    overlay.addRectFilled(p.x + 0.5f - hw * 0.5f, p.y + 0.5f - hw * 0.5f,
                                          p.x + 0.5f + hw * 0.5f, p.y + 0.5f + hw * 0.5f,
                                          hr, hg, hb, sel ? 0.50f : 0.25f);
                overlay.flush();
            }

            // Anotasi teks & geometri (silkscreen) di atas board.
            if (!uiPopupOpen) {
                ImDrawList* adl = ImGui::GetForegroundDrawList();
                adl->PushClipRect(ImVec2(st.canvasX, st.canvasY),
                                  ImVec2(st.canvasX + st.canvasW, st.canvasY + st.canvasH),
                                  true);
                const ImU32 shapeCol =
                    IM_COL32((int)std::lround(pal.silk[0] * 255.0f),
                             (int)std::lround(pal.silk[1] * 255.0f),
                             (int)std::lround(pal.silk[2] * 255.0f), 220);
                const ImU32 shapeFill =
                    IM_COL32((int)std::lround(pal.silk[0] * 255.0f),
                             (int)std::lround(pal.silk[1] * 255.0f),
                             (int)std::lround(pal.silk[2] * 255.0f), 70);
                for (int si = 0; si < (int)board.shapes.size(); ++si) {
                    const BoardShape& s = board.shapes[si];
                    const ImVec2 a = ImVec2((cFBx + cam.panX + s.x0 * cam.zoom) / sxScale,
                                            (cFBy + cam.panY + s.y0 * cam.zoom) / syScale);
                    const ImVec2 b = ImVec2((cFBx + cam.panX + (s.x1 + 1) * cam.zoom) / sxScale,
                                            (cFBy + cam.panY + (s.y1 + 1) * cam.zoom) / syScale);
                    if (s.kind == ShapeKind::Line) {
                        adl->AddLine(a, b, shapeCol, 1.5f);
                    } else if (s.kind == ShapeKind::Circle) {
                        const ImVec2 c((a.x + b.x) * 0.5f, (a.y + b.y) * 0.5f);
                        const float r = std::min(b.x - a.x, b.y - a.y) * 0.5f;
                        if (s.filled) adl->AddCircleFilled(c, r, shapeFill);
                        else adl->AddCircle(c, r, shapeCol, 0, 1.5f);
                    } else {
                        if (s.filled) adl->AddRectFilled(a, b, shapeFill);
                        else adl->AddRect(a, b, shapeCol, 0.0f, 0, 1.5f);
                    }
                    if (st.selectedAnnotation == -2 - si)
                        adl->AddRect(ImVec2(std::min(a.x, b.x) - 2.0f,
                                            std::min(a.y, b.y) - 2.0f),
                                     ImVec2(std::max(a.x, b.x) + 2.0f,
                                            std::max(a.y, b.y) + 2.0f),
                                     IM_COL32(255, 220, 90, 220), 2.0f, 0, 1.5f);
                }
                for (int ti = 0; ti < (int)board.texts.size(); ++ti) {
                    const BoardText& t = board.texts[ti];
                    const ImVec2 p((cFBx + cam.panX + t.x * cam.zoom) / sxScale,
                                   (cFBy + cam.panY + t.y * cam.zoom) / syScale);
                    const float fs = std::clamp((t.size * cam.zoom) / syScale, 6.0f, 220.0f);
                    const ImU32 col = IM_COL32((int)std::lround(pal.silk[0] * 255.0f),
                                               (int)std::lround(pal.silk[1] * 255.0f),
                                               (int)std::lround(pal.silk[2] * 255.0f), 230);
                    ImFont* tf = ImGui::GetFont();
                    adl->AddText(tf, fs, ImVec2(p.x + 1.0f, p.y + 1.0f),
                                 IM_COL32(0, 0, 0, 170), t.text.c_str());
                    adl->AddText(tf, fs, p, col, t.text.c_str());
                    if (st.selectedAnnotation == ti) {
                        const ImVec2 ts = tf->CalcTextSizeA(fs, FLT_MAX, 0.0f, t.text.c_str());
                        adl->AddRect(ImVec2(p.x - 2.0f, p.y - 1.0f),
                                     ImVec2(p.x + ts.x + 2.0f, p.y + ts.y + 1.0f),
                                     IM_COL32(255, 220, 90, 220), 2.0f, 0, 1.5f);
                    }
                }
                adl->PopClipRect();
            }

            glDisable(GL_SCISSOR_TEST);
            glViewport(0, 0, fw, fh);
        }
        const double renderEnd = glfwGetTime();

        ImGui::Render();
        ImGui_ImplOpenGL3_RenderDrawData(ImGui::GetDrawData());

        // Tangkap framebuffer (PPM) pada frame terakhir bila diminta.
        if (shotPath && runFrames >= 0 && frame == runFrames - 1) {
            std::vector<unsigned char> px((size_t)fw * fh * 3);
            glPixelStorei(GL_PACK_ALIGNMENT, 1);
            glReadPixels(0, 0, fw, fh, GL_RGB, GL_UNSIGNED_BYTE, px.data());
            if (FILE* f = std::fopen(shotPath, "wb")) {
                std::fprintf(f, "P6\n%d %d\n255\n", fw, fh);
                for (int y = fh - 1; y >= 0; --y)
                    std::fwrite(&px[(size_t)y * fw * 3], 1, (size_t)fw * 3, f);
                std::fclose(f);
                std::printf("[shot] %s %dx%d\n", shotPath, fw, fh);
                std::fflush(stdout);
            }
        }

        glfwSwapBuffers(window);

        // Metrik frame (lewati 2 frame pertama untuk pemanasan).
        const double now = glfwGetTime();
        float wallMs = (float)((now - prevFrameStart) * 1000.0);
        float renderMs = (float)((renderEnd - renderStart) * 1000.0);
        prevFrameStart = now;
        if (frame >= 2) {
            sumWallMs += wallMs;
            if (wallMs > maxWallMs) maxWallMs = wallMs;
            sumRenderMs += renderMs;
            ++timedFrames;
            if (running) { ++framesWhileRunning; sumRunningWallMs += wallMs; }
        }
        st.lastFrameMs = wallMs;
        st.avgFrameMs = timedFrames > 0 ? (float)(sumWallMs / timedFrames) : wallMs;

        ++frame;
    }

    // Hentikan worker bila masih berjalan, lalu join.
    cancelFlag.store(true);
    if (worker.joinable()) worker.join();

    if (runFrames >= 0 && timedFrames > 0) {
        int finalIter = 0, finalOver = 0;
        bool finOk = false, finCancelled = false;
        {
            std::lock_guard<std::mutex> lk(job.mtx);
            finalIter = job.progress.iteration;
            finalOver = job.progress.overused;
            finOk = job.verifyResult.ok;
            finCancelled = job.cancelled;
        }
        std::printf("[selftest] frames=%d avgWallMs=%.3f maxWallMs=%.3f avgRenderMs=%.3f "
                    "runningFrames=%d avgRunningWallMs=%.3f rebuilds=%d "
                    "finalIter=%d finalOveruse=%d verify=%s cancelled=%d\n",
                    timedFrames, sumWallMs / timedFrames, maxWallMs,
                    sumRenderMs / timedFrames, framesWhileRunning,
                    framesWhileRunning > 0 ? sumRunningWallMs / framesWhileRunning : 0.0,
                    boardRenderer.rebuildCount(), finalIter, finalOver,
                    finOk ? "OK" : "GAGAL", finCancelled ? 1 : 0);
        std::fflush(stdout);
    }

    ImGui_ImplOpenGL3_Shutdown();
    ImGui_ImplGlfw_Shutdown();
    ImGui::DestroyContext();

    glfwDestroyWindow(window);
    glfwTerminate();
    return 0;
}
