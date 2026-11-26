# Silkroute

CAD PCB auto-router headless (A* + PathFinder, guided by ML). C++17, CMake.

## Build dan jalankan CLI

```sh
cmake -S . -B build -DCMAKE_BUILD_TYPE=Release
cmake --build build
./build/silkroute_cli W H NETS SEED out.svg
```

Contoh benchmark baku:
```sh
./build/silkroute_cli 60 40 40 1 /tmp/small.svg
./build/silkroute_cli 60 40 60 3 /tmp/mid-b.svg
```

## Jalankan unit test

```sh
cmake -S . -B build -DCMAKE_BUILD_TYPE=Release
cmake --build build
ctest --test-dir build --output-on-failure
```

`core/` dan `router/` tidak tergantung GUI (bisa dibangun headless).
