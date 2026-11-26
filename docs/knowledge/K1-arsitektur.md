# K1: Arsitektur

## Prinsip
- Pisahkan logika dari tampilan. `core/` dan `router/` tidak tahu apa-apa tentang GUI. Alasannya: router harus bisa jalan headless untuk benchmark dan training ML.
- ML membimbing router klasik (urutan net, bobot cost, prediksi kemacetan). Router klasik menjamin hasil valid.
- Training di Python, inference di C++ (ONNX Runtime).

## Model data (src/core/board.hpp)
- `Pin {x, y}`: pad through-hole, menempati semua layer.
- `GridPt {x, y, l}`: satu sel grid tembaga di layer `l` (0 = top, 1 = bottom).
- `Net {name, pins, route, routed}`: daftar pin dan hasil routing (sel-sel tembaga).
- `Board {w, h, layers, nets}`: koordinat dalam satuan grid (1 grid = mis. 0.5 mm).

## Modul
| Folder | Isi |
|---|---|
| `core/` | data board, `verify()`, DRC, io (simpan/muat, nanti Gerber), undo/redo |
| `router/` | grid, A*, PathFinder, strategi ordering, fungsi cost |
| `ml/` | ekstraksi fitur, wrapper ONNX (tahap 3) |
| `render/`, `ui/` | GUI (tahap 2) |
| `app/` | `cli_main.cpp` (headless), `gui_main.cpp` (tahap 2) |

## Threading
- Thread UI/render terpisah dari worker (routing, DRC, ML).
- Worker mengirim hasil parsial berkala. Router menerima callback progres (tanpa dependensi GUI) yang bisa membatalkan.

## Out of scope MVP
RL penuh untuk urutan net, view 3D, simulasi ala Wokwi, export Gerber, editor skematik.
