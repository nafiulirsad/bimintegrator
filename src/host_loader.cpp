#include "bimsdk/host_loader.hpp"

// Host-side implementation. STL is permitted here because nothing in this
// translation unit crosses the exported ABI boundary as an STL type.

#if defined(_WIN32)
#  define WIN32_LEAN_AND_MEAN
#  include <windows.h>
#else
#  include <dlfcn.h>
#endif

namespace bimsdk {

namespace {

void* os_load(const char* path) noexcept {
#if defined(_WIN32)
    return reinterpret_cast<void*>(::LoadLibraryA(path));
#else
    return ::dlopen(path, RTLD_NOW | RTLD_LOCAL);
#endif
}

void* os_symbol(void* handle, const char* name) noexcept {
#if defined(_WIN32)
    return reinterpret_cast<void*>(
        ::GetProcAddress(reinterpret_cast<HMODULE>(handle), name));
#else
    return ::dlsym(handle, name);
#endif
}

void os_unload(void* handle) noexcept {
#if defined(_WIN32)
    ::FreeLibrary(reinterpret_cast<HMODULE>(handle));
#else
    ::dlclose(handle);
#endif
}

}  // namespace

PluginHost::PluginHost() noexcept = default;

PluginHost::~PluginHost() {
    // Best-effort cleanup; ignore result in dtor.
    unload();
}

bim_result PluginHost::load(const char* module_path) noexcept {
    if (module_path == nullptr) {
        return bim_result::null_argument;
    }
    if (module_handle_ != nullptr) {
        // Already holding a module; release it first.
        unload();
    }

    module_handle_ = os_load(module_path);
    if (module_handle_ == nullptr) {
        return bim_result::load_failed;
    }

    auto* raw = os_symbol(module_handle_, BIM_PLUGIN_ENTRY);
    if (raw == nullptr) {
        os_unload(module_handle_);
        module_handle_ = nullptr;
        return bim_result::entry_point_missing;
    }

    auto factory = reinterpret_cast<bim_create_plugin_fn>(raw);

    IPlugin* created = nullptr;
    const bim_result r = factory(BIM_API_VERSION, &created);
    if (!bim_succeeded(r) || created == nullptr) {
        os_unload(module_handle_);
        module_handle_ = nullptr;
        return bim_succeeded(r) ? bim_result::plugin_rejected : r;
    }

    plugin_ = created;
    return bim_result::ok;
}

bim_result PluginHost::init() noexcept {
    if (plugin_ == nullptr) {
        return bim_result::not_initialized;
    }
    return plugin_->init();
}

bim_result PluginHost::activate() noexcept {
    if (plugin_ == nullptr) {
        return bim_result::not_initialized;
    }
    return plugin_->activate();
}

bim_result PluginHost::deactivate() noexcept {
    if (plugin_ == nullptr) {
        return bim_result::not_initialized;
    }
    return plugin_->deactivate();
}

bim_result PluginHost::unload() noexcept {
    if (plugin_ != nullptr) {
        plugin_->destroy();  // plugin module frees its own allocation
        plugin_ = nullptr;
    }
    if (module_handle_ != nullptr) {
        os_unload(module_handle_);
        module_handle_ = nullptr;
    }
    return bim_result::ok;
}

}  // namespace bimsdk
