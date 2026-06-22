# BIMIntegrator — C++20 SDK & Plugin Framework

A versioned C++20 SDK and plugin framework for hosting third-party BIM plugins
on Windows. The exported boundary is deliberately ABI-stable: no STL types and
no exceptions cross it, and all failures propagate as result codes.

## Build

Requires CMake >= 3.16 and a C++20 compiler (MSVC, GCC, or Clang).

```sh
cmake -S . -B build
cmake --build build
ctest --test-dir build --output-on-failure   # runs the smoke test
```

Targets produced:
- `bimsdk`         — the SDK shared library (exports the plugin boundary)
- `example_plugin` — example plugin DLL compiled against the SDK
- `bimsdk_tests`   — assert-based smoke test executable

## Layout

```
CMakeLists.txt
include/bimsdk/   public headers
src/              stub implementations
tests/            smoke test (asserts only)
```

## Requirement mapping

| # | Requirement | Where it lives |
|---|-------------|----------------|
| 1 | Versioned API contracts + host<->plugin negotiation | `include/bimsdk/version.hpp` (`bim_api_version`, `BIM_API_VERSION`, `bim_versions_compatible`, exported `bim_sdk_version`); `IPlugin::negotiate` in `plugin.hpp` |
| 2 | ABI / binary-compatibility discipline (no STL, no exceptions at boundary; result type) | `result.hpp` (`bim_result`), `plugin.hpp` (POD `bim_str`, pure-virtual `noexcept` interface), built with `-fno-exceptions`/`/EHs-c-` and `-fno-rtti`/`/GR-` |
| 3 | Symbol export macros (`__declspec(dllexport/dllimport)`) | `include/bimsdk/export.hpp` (`BIMSDK_API`, `BIMSDK_CALL`), driven by the `BIMSDK_BUILD` define from CMake |
| 4 | Plugin lifecycle load -> init -> activate -> deactivate -> unload | `IPlugin` in `plugin.hpp`; `PluginHost` in `host_loader.hpp` / `src/host_loader.cpp` |
| 5 | Error propagation across boundary via result/error-code type | `bim_result` returned from every boundary method; surfaced through `PluginHost` |
| 6 | Example plugin compiling against the SDK | `src/example_plugin.cpp` (`ExamplePlugin`, exported `bim_create_plugin`) |

## ABI / boundary rules enforced

- The exported boundary uses only POD structs (`bim_api_version`, `bim_str`),
  `extern "C"` factory symbols, and `bim_result` return codes.
- `IPlugin` has a non-virtual protected destructor and a `destroy()` method so
  allocation and deallocation both stay inside the plugin module (no
  cross-module `delete`).
- Every boundary method is `noexcept`; the library compiles with exceptions and
  RTTI disabled.
- The host loads the module, resolves the `bim_create_plugin` symbol
  (`BIM_PLUGIN_ENTRY`), negotiates versions, then drives the lifecycle.
