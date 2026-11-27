// Jendela GUI Silkroute: render board ter-batch + pan/zoom + toggle layer,
// routing di worker thread (snapshot aman-thread) + tombol Route/Batal.
// Argumen opsional: --frames N (jalankan N frame lalu keluar), --autoroute,
//                   --shot <file.ppm> (simpan frame terakhir).
#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <string>
#include <chrono>
#include <atomic>
#include <mutex>
#include <thread>
#include <vector>

#include <glad/gl.h>
#include <GLFW/glfw3.h>
#include <imgui.h>
#include <backends/imgui_impl_glfw.h>
#include <backends/imgui_impl_opengl3.h>

#include "core/board.hpp"
#include "core/generator.hpp"
#include "core/verify.hpp"
#include "router/router.hpp"
#include "ui/panel.hpp"
#include "render/renderer.hpp"
#include "render/camera.hpp"
#include "render/board_renderer.hpp"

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

} // namespace

int main(int argc, char** argv) {
    int runFrames = -1;
    bool autoRoute = false;
    const char* shotPath = nullptr;
    for (int i = 1; i < argc; ++i) {
        if (std::strcmp(argv[i], "--frames") == 0 && i + 1 < argc) {
            runFrames = std::atoi(argv[++i]);
        } else if (std::strcmp(argv[i], "--shot") == 0 && i + 1 < argc) {
            shotPath = argv[++i];
        } else if (std::strcmp(argv[i], "--autoroute") == 0) {
            autoRoute = true;
        }
    }

    if (!glfwInit()) {
        std::fprintf(stderr, "Gagal inisialisasi GLFW\n");
        return 1;
    }

    glfwWindowHint(GLFW_CONTEXT_VERSION_MAJOR, 3);
    glfwWindowHint(GLFW_CONTEXT_VERSION_MINOR, 3);
    glfwWindowHint(GLFW_OPENGL_PROFILE, GLFW_OPENGL_CORE_PROFILE);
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

    IMGUI_CHECKVERSION();
    ImGui::CreateContext();
    ImGuiIO& io = ImGui::GetIO();
    (void)io;
    ImGui::StyleColorsDark();

    ImGui_ImplGlfw_InitForOpenGL(window, true);
    ImGui_ImplOpenGL3_Init("#version 330 core");

    Renderer renderer;
    Panel panel;
    const std::string version = "0.1.0 (tahap 2, task 3)";

    // Data uji: board 100x70, 150 net, seed 7 (belum di-route).
    Board board = makeRandomBoard(100, 70, 150, 7);

    BoardRenderer boardRenderer;
    boardRenderer.setBoard(board);

    // Kamera: muat seluruh board di awal.
    Camera2D cam;
    {
        int fw = 0, fh = 0;
        glfwGetFramebufferSize(window, &fw, &fh);
        const float margin = 40.0f;
        float zx = (fw - 2 * margin) / (float)board.w;
        float zy = (fh - 2 * margin) / (float)board.h;
        cam.zoom = zx < zy ? zx : zy;
        if (cam.zoom < 0.5f) cam.zoom = 0.5f;
        cam.panX = (fw - board.w * cam.zoom) * 0.5f;
        cam.panY = (fh - board.h * cam.zoom) * 0.5f;
    }

    // === Worker routing ===
    RouteJob job;
    job.snapshot = board;
    std::atomic<bool> cancelFlag{false};
    std::thread worker;
    Mode selectedMode = Mode::Seimbang;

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

    PanelState ps;
    ps.boardW = board.w;
    ps.boardH = board.h;
    ps.netCount = (int)board.nets.size();

    if (autoRoute) startRoute();

    double prevMouseX = 0.0, prevMouseY = 0.0;
    bool panning = false;
    int frame = 0;
    double prevFrameStart = glfwGetTime();
    double sumWallMs = 0.0, maxWallMs = 0.0, sumRenderMs = 0.0;
    double sumRunningWallMs = 0.0;
    int timedFrames = 0, framesWhileRunning = 0;

    while (!glfwWindowShouldClose(window) && (runFrames < 0 || frame < runFrames)) {
        glfwPollEvents();

        int fw = 0, fh = 0;
        glfwGetFramebufferSize(window, &fw, &fh);
        glViewport(0, 0, fw, fh);

        renderer.clear(0.043f, 0.239f, 0.180f, 1.0f); // #0b3d2e

        ImGui_ImplOpenGL3_NewFrame();
        ImGui_ImplGlfw_NewFrame();
        ImGui::NewFrame();

        // === Input kamera (hanya bila kursor di atas area board) ===
        const bool overBoard = !io.WantCaptureMouse;
        const bool panBtn = io.MouseDown[ImGuiMouseButton_Middle] ||
                            io.MouseDown[ImGuiMouseButton_Right];
        if (panBtn && overBoard) {
            if (panning) {
                cam.panPixels((float)(io.MousePos.x - prevMouseX),
                              (float)(io.MousePos.y - prevMouseY));
            }
            panning = true;
            prevMouseX = io.MousePos.x;
            prevMouseY = io.MousePos.y;
        } else {
            panning = false;
        }
        if (overBoard && io.MouseWheel != 0.0f) {
            cam.zoomAt(io.MousePos.x, io.MousePos.y, io.MouseWheel, 0.5f, 200.0f);
        }
        if (runFrames >= 0) { // simulasi pan untuk self-test
            cam.panPixels((frame % 120 < 60) ? 2.0f : -2.0f, 0.0f);
        }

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
        if (hasDisplay) boardRenderer.setBoard(displayBoard);

        // === Perbarui state panel ===
        ps.running = running;
        if (running) {
            ps.status = RouteStatus::Running;
        } else if (finished) {
            ps.status = cancelled ? RouteStatus::Cancelled
                                  : (vr.ok ? RouteStatus::Done : RouteStatus::Failed);
        }
        ps.iteration = prog.iteration;
        ps.progressOverused = prog.overused;
        ps.progressRouted = prog.routedNets;
        ps.verifyOk = vr.ok;
        ps.verifyMsg = vr.message;
        if (finished) {
            ps.vias = stats.vias;
            ps.length = stats.length;
            ps.overused = stats.overused;
            ps.routeMs = stats.ms;
            ps.routed = vr.ok;
        }
        ps.zoom = cam.zoom;
        ps.frameCount = frame;
        ps.rebuildCount = boardRenderer.rebuildCount();
        panel.render(version, ps);

        // === Aksi tombol ===
        selectedMode = (Mode)ps.modeIndex;
        if (ps.requestRoute) { ps.requestRoute = false; startRoute(); }
        if (ps.requestCancel) { ps.requestCancel = false; cancelFlag.store(true); }

        // === Gambar board (di bawah overlay ImGui) ===
        const double renderStart = glfwGetTime();
        float viewProj[16];
        cam.buildViewProj(viewProj, fw, fh);
        boardRenderer.render(viewProj, ps.showTop, ps.showBottom);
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
        ps.lastFrameMs = wallMs;
        ps.avgFrameMs = timedFrames > 0 ? (float)(sumWallMs / timedFrames) : wallMs;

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
