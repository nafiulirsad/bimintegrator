#pragma once

// ---------------------------------------------------------------------------
// Requirement (3): Symbol export macros.
//
// BIMSDK_API expands to __declspec(dllexport) while building the SDK
// (BIMSDK_BUILD defined by CMake) and __declspec(dllimport) for consumers.
// On non-Windows toolchains it degrades to default visibility so the headers
// still compile during development on Linux/macOS.
// ---------------------------------------------------------------------------

#if defined(_WIN32)
#  if defined(BIMSDK_BUILD)
#    define BIMSDK_API __declspec(dllexport)
#  else
#    define BIMSDK_API __declspec(dllimport)
#  endif
#else
#  if defined(BIMSDK_BUILD)
#    define BIMSDK_API __attribute__((visibility("default")))
#  else
#    define BIMSDK_API
#  endif
#endif

// All exported entry points use the C calling convention so the boundary is
// not perturbed by C++ name mangling / compiler-specific decoration.
#if defined(_WIN32)
#  define BIMSDK_CALL __cdecl
#else
#  define BIMSDK_CALL
#endif
