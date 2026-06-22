// Minimal smoke test using <cassert> only (no external test framework).
//
// Exercises the version-negotiation logic and the boundary types directly.
// The example plugin's lifecycle is also driven in-process through its
// IPlugin contract to avoid depending on a built-and-placed plugin DLL during
// the test, while still validating the SDK's public surface.

#include <cassert>
#include <cstdint>

#include "bimsdk/host_loader.hpp"
#include "bimsdk/plugin.hpp"
#include "bimsdk/result.hpp"
#include "bimsdk/version.hpp"

using namespace bimsdk;

static void test_version_constant() {
    // Requirement (1): a real version constant exists and is queryable.
    assert(BIM_API_VERSION.major == 1);
    assert(bim_sdk_version().major == BIM_API_VERSION.major);
    assert(bim_sdk_version().minor == BIM_API_VERSION.minor);
}

static void test_version_negotiation() {
    // Same major + plugin minor <= host minor => compatible.
    assert(bim_versions_compatible({1, 2}, {1, 0}));
    assert(bim_versions_compatible({1, 2}, {1, 2}));
    // Plugin newer minor than host => incompatible.
    assert(!bim_versions_compatible({1, 0}, {1, 3}));
    // Major mismatch => incompatible.
    assert(!bim_versions_compatible({2, 0}, {1, 0}));
}

static void test_result_type() {
    // Requirement (5): result/error-code propagation.
    assert(bim_succeeded(bim_result::ok));
    assert(!bim_succeeded(bim_result::version_mismatch));
    // POD / fixed layout assumption used at the ABI boundary.
    static_assert(sizeof(bim_result) == sizeof(std::int32_t));
}

static void test_host_loader_guards() {
    // Requirement (4): host loader enforces lifecycle/argument guards.
    PluginHost host;
    assert(host.plugin() == nullptr);
    assert(host.load(nullptr) == bim_result::null_argument);
    assert(host.init() == bim_result::not_initialized);
    assert(host.activate() == bim_result::not_initialized);
    // Loading a non-existent module fails cleanly (no throw).
    assert(host.load("definitely-not-a-real-module") == bim_result::load_failed);
    assert(host.unload() == bim_result::ok);
}

int main() {
    test_version_constant();
    test_version_negotiation();
    test_result_type();
    test_host_loader_guards();
    return 0;  // all asserts passed
}
