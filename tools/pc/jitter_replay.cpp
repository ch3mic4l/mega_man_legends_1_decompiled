// Exercise the library through the same renderer device as the module.
#include <cstdio>
#include <cstdlib>
#include <cstring>
extern "C" {
#include "vk_device.h"
#include "ffx_loader.h"
}
#include "upscale.h"
#define MML_UPSCALE_TEST
#include "fsr/fsrtest.cpp"
#define REQUIRE(x) do { if (!(x)) { std::fprintf(stderr, "FSR link failed: %s\n", #x); std::exit(1); } } while (0)

// Each frame is the actual draw rectangle, before the next OT. Compare
// two histories ending with identical input. Invert only the earlier RGB.
static std::vector<uint8_t> replay(VkDev &dev, UpscaleVersion version, bool invert, bool omit) {
    constexpr unsigned w=640, h=480, W=1280, H=960;
    FILE *file = fopen("build/pc/cut.bin","rb");
    REQUIRE(file);
    std::vector<uint8_t> rgba(w*h*4);
    std::vector<uint16_t> pixels(w*h);
    std::vector<float> depthIn(w*h), velocity(w*h*4), xy(w*h*2);
    Gpu g{};
    g.dev = dev.device;
    g.mem = dev.memory;
    g.queue = dev.queue;
    VkCommandPoolCreateInfo pool{VK_STRUCTURE_TYPE_COMMAND_POOL_CREATE_INFO};
    pool.flags = VK_COMMAND_POOL_CREATE_RESET_COMMAND_BUFFER_BIT;
    pool.queueFamilyIndex = dev.queue_family;
    vk_ok(vkCreateCommandPool(g.dev, &pool, nullptr, &g.pool), "pool");
    VkCommandBufferAllocateInfo alloc{VK_STRUCTURE_TYPE_COMMAND_BUFFER_ALLOCATE_INFO};
    alloc.commandPool = g.pool;
    alloc.commandBufferCount = 1;
    vk_ok(vkAllocateCommandBuffers(g.dev, &alloc, &g.cmd), "commands");
    VkFenceCreateInfo fence{VK_STRUCTURE_TYPE_FENCE_CREATE_INFO};
    vk_ok(vkCreateFence(g.dev, &fence, nullptr, &g.fence), "fence");
    begin(g);
    const auto usage = VK_IMAGE_USAGE_SAMPLED_BIT | VK_IMAGE_USAGE_TRANSFER_DST_BIT;
    auto color = make_image(g, w, h, VK_FORMAT_R8G8B8A8_UNORM, usage);
    auto depth = make_image(g, w, h, VK_FORMAT_R32_SFLOAT, usage);
    auto motion = make_image(g, w, h, VK_FORMAT_R32G32_SFLOAT, usage);
    auto output = make_image(g, W, H, VK_FORMAT_R8G8B8A8_UNORM,
                             VK_IMAGE_USAGE_STORAGE_BIT | VK_IMAGE_USAGE_SAMPLED_BIT | VK_IMAGE_USAGE_TRANSFER_SRC_BIT);
    auto c = make_buffer(g, w*h*4), z = make_buffer(g, w*h*4), m = make_buffer(g, w*h*8);
    auto read = make_buffer(g, W*H*4);
    to_layout(g, output, VK_IMAGE_LAYOUT_GENERAL);
    REQUIRE(!upscale_open(&dev, version, {w,h,W,H}));
    for (int i=0; i<5; ++i) {
        float info[3];
        REQUIRE(fread(info,sizeof info,1,file)==1);
        REQUIRE(info[2] == (i==4));
        REQUIRE(fread(pixels.data(),2,w*h,file)==w*h);
        REQUIRE(fread(depthIn.data(),4,w*h,file)==w*h);
        REQUIRE(fread(velocity.data(),16,w*h,file)==w*h);
        for (unsigned p=0;p<w*h;++p) {
            for (unsigned k=0;k<3;++k) {
                int value = (pixels[p] >> (5*k) & 31) * 255 / 31;
                rgba[4*p+k] = invert && i<4 ? 255-value : value;
            }
            rgba[4*p+3] = 255;
            xy[2*p] = velocity[4*p];
            xy[2*p+1] = velocity[4*p+1];
        }
        upload(g,color,c,rgba.data(),w*h*4);
        upload(g,depth,z,depthIn.data(),w*h*4);
        upload(g,motion,m,xy.data(),w*h*8);
        submit(g);
        UpscaleFrame frame{g.cmd,color.image,depth.image,motion.image,output.image,
                           info[0],info[1],33,320,int(info[2] && !omit)};
        REQUIRE(!upscale_run(&frame));
        VkMemoryBarrier barrier{VK_STRUCTURE_TYPE_MEMORY_BARRIER};
        barrier.srcAccessMask = VK_ACCESS_SHADER_WRITE_BIT;
        barrier.dstAccessMask = VK_ACCESS_TRANSFER_READ_BIT;
        vkCmdPipelineBarrier(g.cmd, VK_PIPELINE_STAGE_COMPUTE_SHADER_BIT, VK_PIPELINE_STAGE_TRANSFER_BIT,
                             0, 1, &barrier, 0, nullptr, 0, nullptr);
        VkBufferImageCopy copy{};
        copy.imageSubresource = {VK_IMAGE_ASPECT_COLOR_BIT, 0, 0, 1};
        copy.imageExtent = output.info.extent;
        vkCmdCopyImageToBuffer(g.cmd, output.image, VK_IMAGE_LAYOUT_GENERAL, read.buffer, 1, &copy);
        submit(g);
    }
    REQUIRE(fgetc(file)==EOF && !ferror(file) && !fclose(file));
    auto pixelsOut = static_cast<uint8_t *>(read.map);
    std::vector<uint8_t> result(pixelsOut,pixelsOut+W*H*4);
    REQUIRE(!upscale_close());
    vkDestroyCommandPool(g.dev, g.pool, nullptr);
    vkDestroyFence(g.dev, g.fence, nullptr);
    destroy(g, color); destroy(g, depth); destroy(g, motion); destroy(g, output);
    destroy(g, c); destroy(g, z); destroy(g, m); destroy(g, read);
    return result;
}

int main() {
    VkDev dev{};
    char error[512]{};
    REQUIRE(!vkdev_open(&dev,VK_FORMAT_R8G8B8A8_UNORM,nullptr,error,sizeof error));
    REQUIRE(dev.props.deviceType==VK_PHYSICAL_DEVICE_TYPE_DISCRETE_GPU ||
            dev.props.deviceType==VK_PHYSICAL_DEVICE_TYPE_INTEGRATED_GPU);
    for (auto v : {UPSCALE_23, UPSCALE_31}) {
        for (bool omit : {false,true}) {
            auto a=replay(dev,v,false,omit), b=replay(dev,v,true,omit);
            unsigned changed=0;
            for (size_t i=0;i<a.size();i+=4) changed += !!memcmp(&a[i],&b[i],3);
            printf("FSR %d prior history changed %u cut pixels %s\n",v==UPSCALE_23?23:31,
                   changed,omit?"without reset":"with reset");
            REQUIRE((changed!=0)==omit);
        }
    }
    vkdev_close(&dev);
}
