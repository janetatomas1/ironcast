# ironcast-extras

Add-ons for [ironcast](https://github.com/janetatomas1/ironcast), each its own library with its own
dependencies, built only when its option is on. Each is named after the library it wraps: target, namespace
and headers are all `ironcast::<name>` / `<ironcast/<name>/...>`.

| Target             | What                                                 | Option                   |
|--------------------|------------------------------------------------------|--------------------------|
| `ironcast::implot` | `ChartWidget`, `Chart3DWidget` (ImPlot / ImPlot3D)   | `IRONCAST_EXTRAS_IMPLOT` |

```cmake
find_package(ironcast-extras CONFIG REQUIRED COMPONENTS implot)
target_link_libraries(app PRIVATE ironcast::opengl ironcast::implot)
```

## Building

Dependencies come from Conan, through the recipes in `submodules/conanfiles` (ironcast included):

```
scripts/install.sh clang          # or gcc, emscripten; scripts\install.ps1 msvc / clang-cl on Windows
scripts/build.sh clang            # or: cmake --preset clang-debug && cmake --build build/clang-debug
```

## License

MIT, see [LICENSE](LICENSE).
