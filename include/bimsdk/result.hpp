#pragma once

#include <cstdint>

// ---------------------------------------------------------------------------
// Requirement (2) & (5): ABI-safe error propagation across the boundary.
//
// No exceptions and no STL types cross the exported boundary. Errors are
// returned as a plain POD result code. bim_result is a 32-bit trivially
// copyable enum-like value so it has a fixed, compiler-agnostic layout.
// ---------------------------------------------------------------------------

namespace bimsdk {

enum class bim_result : std::int32_t {
    ok                  = 0,
    unknown_error       = 1,
    null_argument       = 2,
    version_mismatch    = 3,   // host/plugin API versions incompatible
    not_initialized     = 4,
    already_active      = 5,
    not_active          = 6,
    load_failed         = 7,   // OS could not load the module
    entry_point_missing = 8,   // module did not export the factory symbol
    plugin_rejected     = 9,   // plugin refused negotiation / init
};

// Helper kept header-only and inline so it does not become part of the ABI.
inline bool bim_succeeded(bim_result r) noexcept {
    return r == bim_result::ok;
}

}  // namespace bimsdk
