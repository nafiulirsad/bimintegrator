// ---------------------------------------------------------------------------
// Requirement (6): An example plugin compiled against the SDK headers.
//
// Demonstrates: implementing IPlugin, version negotiation, the full lifecycle,
// ABI-safe results (no exceptions / no STL across the boundary), and exporting
// the BIM_PLUGIN_ENTRY factory symbol the host resolves.
// ---------------------------------------------------------------------------

#include <new>  // std::nothrow

#include "bimsdk/export.hpp"
#include "bimsdk/plugin.hpp"
#include "bimsdk/result.hpp"
#include "bimsdk/version.hpp"

using namespace bimsdk;

namespace {

class ExamplePlugin final : public IPlugin {
public:
    bim_result BIMSDK_CALL negotiate(bim_api_version host_version) noexcept override {
        if (!bim_versions_compatible(host_version, BIM_API_VERSION)) {
            return bim_result::version_mismatch;
        }
        return bim_result::ok;
    }

    bim_result BIMSDK_CALL init() noexcept override {
        if (state_ != bim_lifecycle::loaded) {
            return bim_result::not_initialized;
        }
        state_ = bim_lifecycle::initialized;
        return bim_result::ok;
    }

    bim_result BIMSDK_CALL activate() noexcept override {
        if (state_ == bim_lifecycle::active) {
            return bim_result::already_active;
        }
        if (state_ != bim_lifecycle::initialized &&
            state_ != bim_lifecycle::inactive) {
            return bim_result::not_initialized;
        }
        state_ = bim_lifecycle::active;
        return bim_result::ok;
    }

    bim_result BIMSDK_CALL deactivate() noexcept override {
        if (state_ != bim_lifecycle::active) {
            return bim_result::not_active;
        }
        state_ = bim_lifecycle::inactive;
        return bim_result::ok;
    }

    bim_str BIMSDK_CALL name() const noexcept override {
        constexpr const char* kName = "ExamplePlugin";
        return bim_str{kName, 13};
    }

    bim_lifecycle BIMSDK_CALL state() const noexcept override { return state_; }

    void BIMSDK_CALL destroy() noexcept override {
        // Allocation and deallocation both happen inside this module.
        delete this;
    }

private:
    bim_lifecycle state_ = bim_lifecycle::loaded;
};

}  // namespace

// The single exported factory symbol resolved by PluginHost.
extern "C" BIMSDK_API bim_result BIMSDK_CALL
bim_create_plugin(bim_api_version host_version, IPlugin** out_plugin) noexcept {
    if (out_plugin == nullptr) {
        return bim_result::null_argument;
    }

    auto* p = new (std::nothrow) ExamplePlugin();
    if (p == nullptr) {
        return bim_result::unknown_error;
    }

    const bim_result r = p->negotiate(host_version);
    if (!bim_succeeded(r)) {
        p->destroy();
        return r;
    }

    *out_plugin = p;
    return bim_result::ok;
}
