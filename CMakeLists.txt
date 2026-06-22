cmake_minimum_required(VERSION 3.16)
project(BIMIntegrator LANGUAGES CXX VERSION 1.0.0)

set(CMAKE_CXX_STANDARD 20)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_CXX_EXTENSIONS OFF)

# ---------------------------------------------------------------------------
# Core SDK shared library (exports the ABI-stable plugin boundary).
# ---------------------------------------------------------------------------
add_library(bimsdk SHARED
    src/version.cpp
    src/host_loader.cpp
)
target_include_directories(bimsdk PUBLIC
    $<BUILD_INTERFACE:${CMAKE_CURRENT_SOURCE_DIR}/include>
)
# Signal that we are building (exporting) the SDK so the EXPORT macro resolves
# to dllexport rather than dllimport.
target_compile_definitions(bimsdk PRIVATE BIMSDK_BUILD)

# No exceptions / no RTTI across the exported boundary keeps the ABI lean.
if(MSVC)
    target_compile_options(bimsdk PRIVATE /EHs-c- /GR-)
else()
    target_compile_options(bimsdk PRIVATE -fno-exceptions -fno-rtti)
endif()

# ---------------------------------------------------------------------------
# Example plugin: compiles against the SDK headers, links the import lib.
# ---------------------------------------------------------------------------
add_library(example_plugin SHARED
    src/example_plugin.cpp
)
target_link_libraries(example_plugin PRIVATE bimsdk)

# ---------------------------------------------------------------------------
# Smoke test executable (asserts only, no external framework).
# ---------------------------------------------------------------------------
add_executable(bimsdk_tests tests/test_main.cpp)
target_link_libraries(bimsdk_tests PRIVATE bimsdk)

enable_testing()
add_test(NAME smoke COMMAND bimsdk_tests)
