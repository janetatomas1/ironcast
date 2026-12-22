# ironcast-extras

Add-ons for [ironcast](../README.md), each its own library with its own
dependencies, built only when its option is on. Each is named after the library it wraps: target, namespace
and headers are all `ironcast::<name>` / `<ironcast/<name>/...>`.

| Target             | What                                                 | Option                   |
|--------------------|------------------------------------------------------|--------------------------|
| `ironcast::implot` | `ChartWidget`, `Chart3DWidget` (ImPlot / ImPlot3D)   | `IRONCAST_EXTRAS_IMPLOT` |
| `ironcast::inspector` | Widget inspector plugin, F12 (no extra dependency) | `IRONCAST_EXTRAS_INSPECTOR` |
| `ironcast::background` | Window background images and painters, a plugin (no extra dependency) | `IRONCAST_EXTRAS_BACKGROUND` |

```cmake
find_package(ironcast-extras CONFIG REQUIRED COMPONENTS implot inspector)
target_link_libraries(app PRIVATE ironcast::opengl ironcast::implot ironcast::inspector)
```

```cpp
#include <ironcast/inspector/inspector.hpp>

app.add_plugin<ironcast::inspector::Inspector>();  // F12 in any window
```

## zion

`examples/zion` (in the repository root): a Linux system monitor (CPU, processes, system info, logs), the full-app demo (SDL_GPU;
Linux only).

| | |
|:-:|:-:|
| ![CPU tab: per-core load graphs while Burn CPU runs](docs/screenshots/zion-1-cpu-load.webp) | ![GPU & RAM tab with the card dropdown open](docs/screenshots/zion-2-gpu-ram.webp) |
| Per-core load, live | GPU and RAM, with a dropdown open |
| ![The window resized: the layout reflows and values wrap](docs/screenshots/zion-5-resized.webp) | ![The window made narrow](docs/screenshots/zion-4-resized-narrow.webp) |
| Resized: the flexbox layout reflows | Narrower still |

## Building

Built with ironcast (see [Building](../README.md#building)), unless `IRONCAST_EXTRAS` is off. `extras/` is also
a CMake project of its own, the package `ironcast-extras`, which builds against an installed ironcast.

## License

MIT, see [LICENSE](../LICENSE).
