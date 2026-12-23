/* V14. Count actual API calls in the renderer translation unit only. */
#include "vk_device.h"
#include <time.h>
#include <stdlib.h>
typedef struct {
    unsigned passes, pipelines, sets, barriers, copies, blits, submits, waits, reads;
    unsigned long long pixels, bytes, wait_ns;
} VkCost;
extern VkCost cost;

static inline unsigned long long cpu_ns(void) {
    struct timespec ts;
    if (clock_gettime(CLOCK_THREAD_CPUTIME_ID, &ts)) abort();
    return ts.tv_sec * 1000000000ull + ts.tv_nsec;
}
#ifdef VK_COST_RECORD
#define vkCmdBeginRenderPass(...) (++cost.passes, vkCmdBeginRenderPass(__VA_ARGS__))
#define vkCmdBindPipeline(...) (++cost.pipelines, vkCmdBindPipeline(__VA_ARGS__))
#define vkCmdBindDescriptorSets(...) (++cost.sets, vkCmdBindDescriptorSets(__VA_ARGS__))
#define vkCmdPipelineBarrier(...) (++cost.barriers, vkCmdPipelineBarrier(__VA_ARGS__))
#define vkCmdBlitImage(...) (++cost.blits, vkCmdBlitImage(__VA_ARGS__))
#define vkCmdCopyImageToBuffer(...) (++cost.reads, vkCmdCopyImageToBuffer(__VA_ARGS__))
#define vkCmdCopyBufferToImage(cmd,b,i,l,k,r) \
    (cost.bytes += 4ull*(r)->imageExtent.width*(r)->imageExtent.height, vkCmdCopyBufferToImage(cmd,b,i,l,k,r))
#define vkCmdCopyImage(cmd,s,sl,d,dl,k,r) do { \
    ++cost.copies; \
    for (u32 j_ = 0; j_ < (k); ++j_) cost.pixels += (r)[j_].extent.width*(r)[j_].extent.height; \
    vkCmdCopyImage(cmd,s,sl,d,dl,k,r); \
} while (0)
#define vkCmdDraw(cmd,count,...) (cost.bytes += (g.scale == 1 || push.scale != 1) ? (count)*sizeof(Vertex) : 0, vkCmdDraw(cmd,count,__VA_ARGS__))
#define vkQueueSubmit(...) (++cost.submits, vkQueueSubmit(__VA_ARGS__))
#define vkWaitForFences(...) ({ unsigned long long t_ = cpu_ns(); ++cost.waits; \
    VkResult result_ = vkWaitForFences(__VA_ARGS__); cost.wait_ns += cpu_ns()-t_; result_; })
#endif
