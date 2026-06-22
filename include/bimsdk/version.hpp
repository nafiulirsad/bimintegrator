#pragma once

#include <cstdint>

#include "bimsdk/export.hpp"

// ---------------------------------------------------------------------------
// Requirement (1): Versioned API contracts + host<->plugin negotiation.
//
// The SDK uses semantic-style versioning. Major bumps are ABI-breaking; minor
// bumps are additive/compatible. The host and plugin exchange bim_api_version
// values and the host decides whether to accept the plugin.
// ---------------------------------------------------------------------------

namespace bimsdk {

// POD so it crosses the boundary safely (no STL, trivially copyable).
struct bim_api_version {
    std::uint16_t major;
    std::uint16_t minor;
};

// The version this SDK build implements.
inline constexpr bim_api_version BIM_API_VERSION{1, 0};

// Compatibility rule: same major, plugin minor <= host minor.
constexpr bool bim_versions_compatible(bim_api_version host,
                                       bim_api_version plugin) noexcept {
    return host.major == plugin.major && plugin.minor <= host.minor;
}

// Exported accessor so consumers can query the version of the loaded DLL at
// runtime (the value compiled into the binary, not their headers).
extern "C" BIMSDK_API bim_api_version BIMSDK_CALL bim_sdk_version() noexcept;

}  // namespace bimsdk
