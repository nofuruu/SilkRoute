// Jendela GUI Silkroute: app shell ber-dock (menu bar, panel terpisah, kanvas
// ber-scissor), render board ter-batch + pan/zoom, routing di worker thread.
// Argumen opsional: --frames N, --autoroute, --shot <file.ppm>.
#include <cstdio>
#include <cstdlib>
#include <cstring>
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
#include <vector>

#include <glad/gl.h>
#include <GLFW/glfw3.h>
#include <imgui.h>
#include <backends/imgui_impl_glfw.h>
#include <backends/imgui_impl_opengl3.h>

#include "core/board.hpp"
#include "core/commands/command_stack.hpp"
#include "core/commands/move_pin_command.hpp"
#include "core/generator.hpp"
#include "core/io/board_io.hpp"
#include "core/io/svg.hpp"
#include "core/verify.hpp"
#include "router/router.hpp"
#include "ui/app_ui.hpp"
#include "ui/routing_panel.hpp"
#include "ui/board_panel.hpp"
#include "ui/canvas_panel.hpp"
#include "ui/file_dialogs.hpp"
#include "ui/status_bar.hpp"
#include "ui/ui_state.hpp"
#include "ui/theme.hpp"
#include "render/renderer.hpp"
#include "render/camera.hpp"
#include "render/board_renderer.hpp"
#include "render/overlay_renderer.hpp"

using namespace sr;

namespace {

// Status bersama antara worker routing dan thread UI.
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

} // namespace

int main(int argc, char** argv) {
    int runFrames = -1;
    bool autoRoute = false;
    const char* shotPath = nullptr;
    int selectNet = -1;
    bool selftestUi = false;
    for (int i = 1; i < argc; ++i) {
        if (std::strcmp(argv[i], "--frames") == 0 && i + 1 < argc) {
            runFrames = std::atoi(argv[++i]);
        } else if (std::strcmp(argv[i], "--shot") == 0 && i + 1 < argc) {
            shotPath = argv[++i];
        } else if (std::strcmp(argv[i], "--autoroute") == 0) {
            autoRoute = true;
        } else if (std::strcmp(argv[i], "--select-net") == 0 && i + 1 < argc) {
            selectNet = std::atoi(argv[++i]);
        } else if (std::strcmp(argv[i], "--selftest-ui") == 0) {
            selftestUi = true;
        }
    }

    if (!glfwInit()) {
        std::fprintf(stderr, "Gagal inisialisasi GLFW\n");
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
        std::fprintf(stderr, "Gagal membuat jendela GLFW (tidak ada display?)\n");
        glfwTerminate();
        return 1;
    }
    glfwMakeContextCurrent(window);
    if (!gladLoadGL((GLADloadfunc)glfwGetProcAddress)) {
        std::fprintf(stderr, "Gagal memuat OpenGL via glad\n");
        glfwDestroyWindow(window);
        glfwTerminate();
        return 1;
    }
    glfwSwapInterval(1); // vsync
    glEnable(GL_MULTISAMPLE);

    IMGUI_CHECKVERSION();
    ImGui::CreateContext();
    ImGuiIO& io = ImGui::GetIO();
    (void)io;
    io.ConfigFlags |= ImGuiConfigFlags_DockingEnable;
    ImGui::StyleColorsDark();

    ImGui_ImplGlfw_InitForOpenGL(window, true);
    ImGui_ImplOpenGL3_Init("#version 330 core");
    loadFonts();

    Renderer renderer;
    const std::string version = "0.2.0 (SISIPAN UI)";

    // Data uji: board 100x70, 150 net, seed 7 (belum di-route).
    Board board = makeRandomBoard(100, 70, 150, 7);
    BoardRenderer boardRenderer;
    OverlayRenderer overlay;
    BoardIndex netIndex;
    auto applyBoard = [&](const Board& b) {
        boardRenderer.setBoard(b);
        netIndex.build(b);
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
        commandStack.clear(); // routing menulis ulang board; undo lama tak berlaku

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

    UiState st;
    st.boardW = board.w;
    st.boardH = board.h;
    st.netCount = (int)board.nets.size();
    st.selectedNet = selectNet;

    if (autoRoute) {
        st.dispIter = 0.0f;
        st.toastUntil = 0.0;
        startRoute();
    }

    double prevMouseX = 0.0, prevMouseY = 0.0;
    bool panning = false;
    bool dragActive = false;
    int dragNet = -1, dragPin = -1;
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
        st.progressRouted = prog.routedNets;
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
            st.boardDirty = true; // hasil routing mengubah board
            st.toastUntil = st.now + 3.5;
            if (cancelled) {
                st.toastMsg = "Routing dibatalkan";
                st.toastKind = 3;
            } else if (vr.ok) {
                st.toastMsg = "Routing selesai";
                st.toastKind = 1;
            } else {
                char buf[96];
                std::snprintf(buf, sizeof(buf), "Routing gagal (overuse %d)",
                              prog.overused);
                st.toastMsg = buf;
                st.toastKind = 2;
            }
        }
        if (finished) {
            st.vias = stats.vias;
            st.length = stats.length;
            st.overused = stats.overused;
            st.routeMs = stats.ms;
            st.routed = vr.ok;
        }
        st.zoom = cam.zoom;
        st.canUndo = commandStack.canUndo() && !running;
        st.canRedo = commandStack.canRedo() && !running;
        st.frameCount = frame;
        st.rebuildCount = boardRenderer.rebuildCount();
        st.boardW = board.w;
        st.boardH = board.h;
        st.netCount = (int)board.nets.size();
        st.hoverNet = -1;

        // === Bangun UI ===
        drawMainMenuBar(st);
        drawDockSpace(st);
        drawRoutingPanel(st, version);
        drawBoardPanel(st, board);
        drawCanvasPanel(st);

        // === Kanvas: geometri framebuffer lokal ===
        const float cFBx = st.canvasX * sxScale;
        const float cFBy = st.canvasY * syScale;
        const float cFBw = st.canvasW * sxScale;
        const float cFBh = st.canvasH * syScale;
        const bool overCanvas = st.canvasHovered && cFBw > 2.0f && cFBh > 2.0f;

        const bool wantFit = st.requestFit || frame < 3;
        if (wantFit && cFBw > 50.0f && cFBh > 50.0f) {
            fitCamera(cFBw, cFBh);
            if (frame >= 2) st.requestFit = false;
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

        // Sel di bawah kursor (untuk status bar) + net hover (spatial index).
        if (overCanvas) {
            toCell(mx, my, st.hoverCellX, st.hoverCellY);
            const int hn = netIndex.netAtAny(st.hoverCellX, st.hoverCellY);
            if (hn >= 0) st.hoverNet = hn;
        } else {
            st.hoverCellX = st.hoverCellY = -1000000;
        }

        // Pan: drag tombol tengah/kanan. Zoom: scroll berpusat di kursor.
        const bool panBtn = io.MouseDown[ImGuiMouseButton_Middle] ||
                            io.MouseDown[ImGuiMouseButton_Right];
        if (panBtn && overCanvas) {
            if (panning) cam.panPixels(mx - (float)prevMouseX, my - (float)prevMouseY);
            panning = true;
            prevMouseX = mx;
            prevMouseY = my;
        } else {
            panning = false;
        }
        if (overCanvas && io.MouseWheel != 0.0f)
            cam.zoomAt(mx, my, io.MouseWheel, 0.5f, 200.0f);
        if (runFrames >= 0) // simulasi pan untuk self-test
            cam.panPixels((frame % 120 < 60) ? 2.0f : -2.0f, 0.0f);

        // === Pilih & geser pin (hanya saat tidak routing) ===
        if (running && dragActive) { dragActive = false; dragNet = dragPin = -1; }
        if (!running && overCanvas && ImGui::IsMouseClicked(ImGuiMouseButton_Left)) {
            int cx, cy;
            toCell(mx, my, cx, cy);
            dragNet = dragPin = -1;
            for (int n = 0; n < (int)board.nets.size() && dragPin < 0; ++n)
                for (int k = 0; k < (int)board.nets[n].pins.size(); ++k)
                    if (board.nets[n].pins[k].x == cx && board.nets[n].pins[k].y == cy) {
                        dragNet = n;
                        dragPin = k;
                        break;
                    }
            dragActive = (dragPin >= 0);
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
        if (dragActive) { // sorot sel tujuan
            int cx, cy;
            toCell(mx, my, cx, cy);
            ImVec2 p0, p1;
            cellToScreen(cx, cy, p0, p1);
            ImGui::GetForegroundDrawList()->AddRect(p0, p1, IM_COL32(255, 220, 0, 220),
                                                     0.0f, 0, 2.0f);
        }

        // Undo/redo via keyboard (Ctrl+Z / Ctrl+Y).
        if (!running && !io.WantTextInput && io.KeyCtrl) {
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
        if (!io.WantTextInput) {
            if (!running && ImGui::IsKeyPressed(ImGuiKey_R, false)) startRoute();
            if (running && ImGui::IsKeyPressed(ImGuiKey_Escape, false))
                cancelFlag.store(true);
            if (ImGui::IsKeyPressed(ImGuiKey_F, false)) st.requestFit = true;
            if (ImGui::IsKeyPressed(ImGuiKey_Equal, false) ||
                ImGui::IsKeyPressed(ImGuiKey_KeypadAdd, false))
                cam.zoomAt(cFBw * 0.5f, cFBh * 0.5f, 1.0f, 0.5f, 200.0f);
            if (ImGui::IsKeyPressed(ImGuiKey_Minus, false) ||
                ImGui::IsKeyPressed(ImGuiKey_KeypadSubtract, false))
                cam.zoomAt(cFBw * 0.5f, cFBh * 0.5f, -1.0f, 0.5f, 200.0f);
            if (ImGui::IsKeyPressed(ImGuiKey_1, false)) st.showTop = !st.showTop;
            if (ImGui::IsKeyPressed(ImGuiKey_2, false)) st.showBottom = !st.showBottom;
            if (io.KeyCtrl && ImGui::IsKeyPressed(ImGuiKey_S, false)) st.requestSave = true;
            if (io.KeyCtrl && ImGui::IsKeyPressed(ImGuiKey_O, false)) st.requestOpen = true;
            if (io.KeyCtrl && ImGui::IsKeyPressed(ImGuiKey_N, false)) st.requestNew = true;
        }

        // === Status bar (setelah input agar koordinat mutakhir) ===
        st.zoom = cam.zoom;
        const char* selectedName = (st.selectedNet >= 0 && st.selectedNet < (int)board.nets.size())
                                       ? board.nets[st.selectedNet].name.c_str()
                                       : nullptr;
        drawStatusBar(st, selectedName);

        // === File I/O (modal + aksi) ===
        FileDialogAction fileAct;
        drawFileDialogs(st, fileAct);
        if (fileAct.doNew && !running) {
            board = makeRandomBoard(fileAct.w, fileAct.h, fileAct.nets, fileAct.seed);
            commandStack.clear();
            st.selectedNet = -1;
            applyBoard(board);
            st.requestFit = true;
            st.boardFile.clear();
            st.boardDirty = false;
            st.ioError.clear();
        }
        if (fileAct.doOpen) {
            if (running) {
                st.ioError = "Hentikan routing sebelum membuka file";
                st.showOpenBoard = true;
            } else {
                Board tmp;
                std::string err;
                if (loadBoard(fileAct.openPath, tmp, &err)) {
                    board = std::move(tmp);
                    commandStack.clear();
                    st.selectedNet = -1;
                    applyBoard(board);
                    st.requestFit = true;
                    st.boardFile = fileAct.openPath;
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
                st.ioError = "gagal menulis SVG: " + fileAct.exportPath;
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

        // === Aksi tombol ===
        selectedMode = (Mode)st.modeIndex;
        if (st.requestRoute) {
            st.requestRoute = false;
            st.dispIter = 0.0f;
            st.toastUntil = 0.0;
            startRoute();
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

        // === Gambar board di area kanvas (scissor) ===
        const double renderStart = glfwGetTime();
        int vx = (int)std::lround(cFBx);
        int vTop = (int)std::lround(cFBy);
        int vw = (int)std::lround(cFBw);
        int vh = (int)std::lround(cFBh);
        int vy = fh - vTop - vh;
        if (vw > 0 && vh > 0) {
            glEnable(GL_SCISSOR_TEST);
            glViewport(vx, vy, vw, vh);
            glScissor(vx, vy, vw, vh);
            glClearColor(0.094f, 0.102f, 0.114f, 1.0f); // #181A1D netral
            glClear(GL_COLOR_BUFFER_BIT);

            float viewProj[16];
            cam.buildViewProj(viewProj, vw, vh);

            // Grid dengan LOD + outline board + origin (di belakang board).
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

            overlay.begin(viewProj);
            for (int i = (int)std::floor(wx0 / step); i <= (int)std::ceil(wx1 / step); ++i) {
                const float x = (float)i * step;
                const float a = ((i % 5 == 0) ? 0.10f : 0.040f) * fade;
                if (a > 0.001f)
                    overlay.addLine(x, wy0, x, wy1, lineW, 0.62f, 0.66f, 0.72f, a);
            }
            for (int j = (int)std::floor(wy0 / step); j <= (int)std::ceil(wy1 / step); ++j) {
                const float y = (float)j * step;
                const float a = ((j % 5 == 0) ? 0.10f : 0.040f) * fade;
                if (a > 0.001f)
                    overlay.addLine(wx0, y, wx1, y, lineW, 0.62f, 0.66f, 0.72f, a);
            }
            overlay.addRect(0.0f, 0.0f, (float)board.w, (float)board.h,
                            1.6f / cam.zoom, 0.42f, 0.61f, 0.93f, 0.55f);
            overlay.addLine(-1.0f, 0.0f, 1.0f, 0.0f, lineW, 0.42f, 0.61f, 0.93f, 0.55f);
            overlay.addLine(0.0f, -1.0f, 0.0f, 1.0f, lineW, 0.42f, 0.61f, 0.93f, 0.55f);
            overlay.flush();

            boardRenderer.render(viewProj, st.showTop, st.showBottom,
                                 st.topOpacity, st.bottomOpacity);

            // Highlight net terpilih / hover (di atas board).
            const int hiNet = (st.selectedNet >= 0) ? st.selectedNet : st.hoverNet;
            if (hiNet >= 0 && hiNet < (int)shownBoard.nets.size()) {
                const bool sel = (st.selectedNet == hiNet);
                const float a = sel ? 0.22f : 0.12f;
                const float hr = sel ? 1.00f : 0.80f;
                const float hg = sel ? 0.82f : 0.86f;
                const float hb = sel ? 0.35f : 0.96f;
                overlay.begin(viewProj);
                const Net& net = shownBoard.nets[hiNet];
                for (const auto& c : net.route)
                    overlay.addRectFilled((float)c.x, (float)c.y, c.x + 1.0f, c.y + 1.0f,
                                          hr, hg, hb, a);
                for (const auto& p : net.pins)
                    overlay.addRectFilled(p.x + 0.05f, p.y + 0.05f, p.x + 0.95f, p.y + 0.95f,
                                          hr, hg, hb, sel ? 0.45f : 0.22f);
                overlay.flush();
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
