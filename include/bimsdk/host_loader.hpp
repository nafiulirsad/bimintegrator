#pragma once

#include "bimsdk/export.hpp"
#include "bimsdk/plugin.hpp"
#include "bimsdk/result.hpp"
#include "bimsdk/version.hpp"

// ---------------------------------------------------------------------------
// Requirement (4): Host-side loader that drives the full lifecycle.
//
// PluginHost loads a plugin module from disk, resolves the factory symbol,
// performs version negotiation, and steps the plugin through its lifecycle.
// This type lives entirely host-side; it MAY use STL internally because it is
// never passed across the exported boundary (its members are not exposed in a
// way that crosses a DLL). The public surface keeps to POD + bim_result.
// ---------------------------------------------------------------------------

namespace bimsdk {

class BIMSDK_API PluginHost {
public:
    PluginHost() noexcept;
    ~PluginHost();

    PluginHost(const PluginHost&)            = delete;
    PluginHost& operator=(const PluginHost&) = delete;

    // Load module, resolve BIM_PLUGIN_ENTRY, negotiate version, and create
    // the plugin instance. On success the plugin is in `loaded` state.
    bim_result load(const char* module_path) noexcept;

    // Lifecycle drivers (forwarded to the contained IPlugin).
    bim_result init() noexcept;
    bim_result activate() noexcept;
    bim_result deactivate() noexcept;

    // Destroys the plugin and unloads the OS module.
    bim_result unload() noexcept;

    // Non-owning view of the loaded plugin (nullptr if none).
    IPlugin* plugin() const noexcept { return plugin_; }

private:
    void*    module_handle_ = nullptr;  // HMODULE on Windows, void* elsewhere
    IPlugin* plugin_        = nullptr;
};

}  // namespace bimsdk
