# ironcast-extras

Add-ons for [ironcast](https://github.com/janetatomas1/ironcast), each its own library with its own
dependencies, built only when its option is on:

| Target            | What                                         | Option                   |
|-------------------|----------------------------------------------|--------------------------|
| `ironcast::charts` | `ChartWidget`, `Chart3DWidget` (ImPlot / ImPlot3D) | `IRONCAST_EXTRAS_CHARTS` |

## Building

Dependencies come from Conan, through the recipes in `submodules/conanfiles` (ironcast included):

```
scripts/install.sh clang          # or gcc, emscripten; scripts\install.ps1 msvc / clang-cl on Windows
scripts/build.sh clang            # or: cmake --preset clang-debug && cmake --build build/clang-debug
```

## License

MIT, see [LICENSE](LICENSE).
