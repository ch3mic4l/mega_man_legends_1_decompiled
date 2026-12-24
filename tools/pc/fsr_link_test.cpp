// Link probe only. The game never asks the kit for a context.
#include <cstdio>
#include <cstdlib>
#include <cstring>
extern "C" {
#include "vk_device.h"
#include "ffx_loader.h"
}
#include "ffx_api.h"
#include "ffx_upscale.h"
#include "vk/ffx_api_vk.h"

#define REQUIRE(x) do { if (!(x)) { std::fprintf(stderr, "FSR link failed: %s\n", #x); std::exit(1); } } while (0)

static void exercise(VkDev &dev) {
    VkDeviceContext device{dev.device, dev.physical, mml_ffx_vkGetDeviceProcAddr};
    uint64_t count = 0, ids[2] = {};
    const char *names[2] = {};
    ffxQueryDescGetVersions q{};
    q.header.type = FFX_API_QUERY_DESC_TYPE_GET_VERSIONS;
    q.createDescType = FFX_API_CREATE_CONTEXT_DESC_TYPE_UPSCALE;
    q.device = &device;
    q.outputCount = &count;
    REQUIRE(ffxQuery(nullptr, &q.header) == FFX_API_RETURN_OK && count == 2);
    q.versionIds = ids;
    q.versionNames = names;
    REQUIRE(ffxQuery(nullptr, &q.header) == FFX_API_RETURN_OK && count == 2 && ids[0] != ids[1]);
    const char *order[] = {"3.1.", "2.3.", "2.3.", "3.1.", "3.1.", "2.3."};
    for (auto prefix : order) {
        int i = names[0] && !std::strncmp(names[0], prefix, 4) ? 0 : 1;
        REQUIRE(names[i] && !std::strncmp(names[i], prefix, 4));
        ffxCreateBackendVKDesc backend{};
        backend.header.type = FFX_API_CREATE_CONTEXT_DESC_TYPE_BACKEND_VK;
        backend.deviceContext = device;
        ffxOverrideVersion version{};
        version.header.type = FFX_API_DESC_TYPE_OVERRIDE_VERSION;
        version.versionId = ids[i];
        ffxCreateContextDescUpscale create{};
        create.header.type = FFX_API_CREATE_CONTEXT_DESC_TYPE_UPSCALE;
        create.maxRenderSize = {320, 240};
        create.maxUpscaleSize = {640, 480};
        create.header.pNext = &backend.header;
        backend.header.pNext = &version.header;
        ffxContext ctx = nullptr;
        REQUIRE(ffxCreateContext(&ctx, &create.header, nullptr) == FFX_API_RETURN_OK && ctx);
        REQUIRE(ffxDestroyContext(&ctx, nullptr) == FFX_API_RETURN_OK);
        REQUIRE(ffx_loader_ready());
        std::printf("created and destroyed %s\n", names[i]);
    }
}

static bool lost;
static VKAPI_ATTR VkResult VKAPI_CALL lose(VkDevice) {
    lost = true;
    return VK_ERROR_DEVICE_LOST;
}

static VKAPI_ATTR PFN_vkVoidFunction VKAPI_CALL missing(VkInstance, const char *) {
    return nullptr;
}

static void disconnected() {
    REQUIRE(!ffx_loader_ready());
    REQUIRE(!mml_ffx_vkGetDeviceProcAddr(VK_NULL_HANDLE, "vkCreateBuffer"));
    REQUIRE(ffx_loader_error() == VK_ERROR_INITIALIZATION_FAILED);
}

int main() {
    disconnected();
    ffx_loader_open(reinterpret_cast<VkInstance>(1), missing);
    disconnected();
    for (int pass = 0; pass < 2; ++pass) {
        VkDev dev{};
        char err[512] = {};
        if (vkdev_open(&dev, VK_FORMAT_R8G8B8A8_UNORM, nullptr, err, sizeof(err))) {
            std::fprintf(stderr, "%s\n", err);
            return 1;
        }
        REQUIRE(dev.props.deviceType == VK_PHYSICAL_DEVICE_TYPE_CPU);
        std::printf("CPU %s, after loss %d\n", dev.props.deviceName, pass);
        REQUIRE(ffx_loader_ready());
        VkDev other{};
        REQUIRE(!vkdev_open(&other, VK_FORMAT_R8G8B8A8_UNORM, nullptr, err, sizeof(err)));
        if (pass) { VkDev tmp = dev; dev = other; other = tmp; }
        vkdev_close(&other);
        REQUIRE(ffx_loader_ready());
        exercise(dev);
        if (!pass) vkDeviceWaitIdle = lose;
        vkdev_close(&dev);
        REQUIRE(lost);
        disconnected();
    }
}
