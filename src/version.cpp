#include "bimsdk/version.hpp"

namespace bimsdk {

// Returns the version compiled into this SDK binary.
extern "C" BIMSDK_API bim_api_version BIMSDK_CALL bim_sdk_version() noexcept {
    return BIM_API_VERSION;
}

}  // namespace bimsdk
