// Linux link test only. Observe the actual loader below the module, including
// cleanup calls that bypass the kit. The fixture owns no objects here.
#include <set>
#include <tuple>
#include <type_traits>
#include <string>

extern "C" decltype(mml_ffx_vkGetDeviceProcAddr) __real_mml_ffx_vkGetDeviceProcAddr;
static std::set<void *> objects;
static std::map<std::string, int> calls;
static bool clearTestMemory = true;
static bool probing, armed, injected;
static int failFrame, ordinal;
static std::string target;
static VkResult refusal = VK_ERROR_OUT_OF_DEVICE_MEMORY;

static void checkRefusal(const char *error) {
    armed = false;
    REQUIRE(injected && error);
    printf("%s %d frame=%d: %s, %llu bytes %zu objects\n", target.c_str(), ordinal, failFrame, error,
           (unsigned long long)bytes, objects.size());
    REQUIRE(!strcmp(error, refusal == VK_ERROR_DEVICE_LOST ? "Upscaler device lost" : "Not enough memory for upscaling"));
}

template<class Tag, class Fn> struct Trace;
template<class Tag, class R, class... Args>
struct Trace<Tag, R (VKAPI_PTR *)(VkDevice, Args...)> {
    static VKAPI_ATTR R VKAPI_CALL call(VkDevice d, Args... args) {
        auto real = reinterpret_cast<R (VKAPI_PTR *)(VkDevice, Args...)>(
            __real_mml_ffx_vkGetDeviceProcAddr(d, Tag::name));
        auto tuple = std::tie(args...);
        if constexpr (std::is_void_v<R>) {
            auto handle = std::get<0>(tuple);
            if (handle) {
                REQUIRE(objects.erase(handle) == 1);
                if constexpr (std::is_same_v<decltype(handle), VkDeviceMemory>) {
                    bytes -= live.at(handle);
                    live.erase(handle);
                }
            }
            real(d, args...);
        } else {
            if (armed && ++calls[Tag::name] == ordinal && target == Tag::name) {
                REQUIRE(!injected);
                injected = true;
                if constexpr (Tag::creates) *std::get<sizeof...(Args)-1>(tuple) = VK_NULL_HANDLE;
                return refusal;
            }
            auto result = real(d, args...);
            if constexpr (Tag::creates) {
                if (result == VK_SUCCESS) {
                    auto handle = *std::get<sizeof...(Args)-1>(tuple);
                    REQUIRE(handle && objects.insert(handle).second);
                    if constexpr (std::is_same_v<decltype(handle), VkDeviceMemory>) {
                        auto size = std::get<0>(tuple)->allocationSize;
                        REQUIRE(live.emplace(handle, size).second);
                        bytes += size;
                        if (!clearTestMemory) return result;
                        // Fresh CPU-driver memory has unspecified contents.
                        void *addr = nullptr;
                        REQUIRE(vkMapMemory(d, handle, 0, VK_WHOLE_SIZE, 0, &addr) == VK_SUCCESS);
                        memset(addr, 0, size);
                        reinterpret_cast<PFN_vkUnmapMemory>(__real_mml_ffx_vkGetDeviceProcAddr(d, "vkUnmapMemory"))(d, handle);
                    }
                }
            }
            return result;
        }
    }
};

// Descriptor sets are children of the pool and die with it.
#define TRACE_LIST(X) \
    X(CreateDescriptorPool, true) X(CreateBuffer, true) X(CreateImage, true) X(CreateImageView, true) \
    X(CreateSampler, true) X(CreateDescriptorSetLayout, true) X(CreatePipelineLayout, true) \
    X(CreateShaderModule, true) X(CreateComputePipelines, true) X(AllocateMemory, true) \
    X(DestroyDescriptorPool, false) X(DestroyBuffer, false) X(DestroyImage, false) X(DestroyImageView, false) \
    X(DestroySampler, false) X(DestroyDescriptorSetLayout, false) X(DestroyPipelineLayout, false) \
    X(DestroyShaderModule, false) X(DestroyPipeline, false) X(FreeMemory, false) \
    X(BindBufferMemory, false) X(BindImageMemory, false) X(MapMemory, false) X(AllocateDescriptorSets, false) \
    X(FreeDescriptorSets, false) X(FlushMappedMemoryRanges, false)

#define TAG(fn, createsObject) struct Trace##fn { static constexpr auto name = "vk" #fn; static constexpr bool creates = createsObject; };
TRACE_LIST(TAG)
#undef TAG
extern "C" VKAPI_ATTR PFN_vkVoidFunction VKAPI_CALL __wrap_mml_ffx_vkGetDeviceProcAddr(VkDevice d, const char *name) {
    auto fn = __real_mml_ffx_vkGetDeviceProcAddr(d, name);
    if (!fn) return nullptr;
#define ROUTE(f, ignored) if (!strcmp(name, "vk" #f)) return reinterpret_cast<PFN_vkVoidFunction>(Trace<Trace##f, PFN_vk##f>::call);
    TRACE_LIST(ROUTE)
#undef ROUTE
    return fn;
}
#undef TRACE_LIST

// Recorded 64x64 -> 128x128 control, pinned kit on lavapipe. Comparing
// the whole map catches added calls as well as a shortened exercise.
static std::map<std::string, int> expectedOpen(UpscaleVersion v) {
    bool old = v == UPSCALE_23;
    int pipelines = old ? 9 : 11;
    int buffers = old ? 6 : 5, images = old ? 27 : 22;
    return {{"vkAllocateDescriptorSets", pipelines * 40}, {"vkAllocateMemory", buffers + images},
            {"vkBindBufferMemory", buffers}, {"vkBindImageMemory", images}, {"vkCreateBuffer", buffers},
            {"vkCreateComputePipelines", pipelines}, {"vkCreateDescriptorPool", 1},
            {"vkCreateDescriptorSetLayout", pipelines}, {"vkCreateImage", images},
            {"vkCreateImageView", old ? 55 : 46}, {"vkCreatePipelineLayout", pipelines},
            {"vkCreateSampler", pipelines * 2}, {"vkCreateShaderModule", pipelines}, {"vkMapMemory", buffers}};
}

static int number(const char *s) {
    int n = std::stoi(s);
    REQUIRE(std::to_string(n) == s);
    return n;
}
