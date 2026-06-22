#pragma once

#include <cstdint>

#include "bimsdk/export.hpp"
#include "bimsdk/result.hpp"
#include "bimsdk/version.hpp"

// ---------------------------------------------------------------------------
// Requirement (4): Plugin lifecycle abstraction.
//
//   load -> negotiate -> init -> activate -> deactivate -> unload
//
// IPlugin is a pure-virtual interface with a stable vtable layout. It uses
// only POD parameters and bim_result returns (Requirement 2 & 5): no STL
// types, no exceptions cross this boundary. C-strings are passed as raw
// const char* with explicit length where needed.
// ---------------------------------------------------------------------------

namespace bimsdk {

// Lightweight, ABI-stable description string view (no std::string_view to
// avoid coupling to a specific STL ABI across the boundary).
struct bim_str {
    const char*   data;
    std::uint32_t length;
};

// Plugin lifecycle states, observable by the host.
enum class bim_lifecycle : std::int32_t {
    loaded      = 0,
    initialized = 1,
    active      = 2,
    inactive    = 3,
};

// Pure-virtual plugin contract. The host only ever holds an IPlugin*.
class IPlugin {
public:
    // Negotiate against the host-provided API version. Plugin returns ok if
    // it can operate against `host_version`, else version_mismatch.
    virtual bim_result BIMSDK_CALL negotiate(bim_api_version host_version) noexcept = 0;

    // Lifecycle transitions. Each returns a result code instead of throwing.
    virtual bim_result BIMSDK_CALL init() noexcept = 0;
    virtual bim_result BIMSDK_CALL activate() noexcept = 0;
    virtual bim_result BIMSDK_CALL deactivate() noexcept = 0;

    // Human-readable identity for diagnostics.
    virtual bim_str BIMSDK_CALL name() const noexcept = 0;
    virtual bim_lifecycle BIMSDK_CALL state() const noexcept = 0;

    // The host calls destroy() to release the plugin; the plugin module owns
    // its allocation (allocator symmetry across the DLL boundary).
    virtual void BIMSDK_CALL destroy() noexcept = 0;

protected:
    // Non-virtual protected dtor: the host must call destroy(), not delete,
    // so allocation/deallocation stay inside the plugin module.
    ~IPlugin() = default;
};

// ---------------------------------------------------------------------------
// The single exported factory symbol every plugin module must provide.
// The host resolves this by name (BIM_PLUGIN_ENTRY) via the OS loader.
// Returns ok and writes *out_plugin on success.
// ---------------------------------------------------------------------------
using bim_create_plugin_fn = bim_result (BIMSDK_CALL*)(bim_api_version host_version,
                                                       IPlugin** out_plugin) noexcept;

// The exported entry-point name resolved by the host loader.
#define BIM_PLUGIN_ENTRY "bim_create_plugin"

}  // namespace bimsdk
