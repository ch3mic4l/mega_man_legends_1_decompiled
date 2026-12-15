/* Objective-C++ Metal presenter for the software GPU picture (metal_presenter.h). */
#import <Foundation/Foundation.h>
#import <Metal/Metal.h>
#import <MetalFX/MetalFX.h>
#import <QuartzCore/CAMetalLayer.h>

#include <SDL3/SDL.h>
#include <SDL3/SDL_filesystem.h>
#include <SDL3/SDL_metal.h>

#include "metal_presenter.h"

#include <stdarg.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

/* Exact copy of presenter.metal (used when the precompiled presenter.metallib is absent; test_pc_metal_macos checks sync). */
static const char kMetalShaderSource[] =
    "#include <metal_stdlib>\n"
    "using namespace metal;\n"
    "\n"
    "struct PresenterRect {\n"
    "    float x0, y0, x1, y1; /* NDC corners: (x0,y0) bottom-left, (x1,y1) top-right */\n"
    "};\n"
    "\n"
    "struct PresenterVertex {\n"
    "    float4 position [[position]];\n"
    "    float2 ndc;\n"
    "};\n"
    "\n"
    "vertex PresenterVertex pc_presenter_vertex(uint vid [[vertex_id]]) {\n"
    "    /* Fullscreen triangle; the fragment shader maps NDC through PresenterRect into the picture and blacks the bars. */\n"
    "    float2 p = float2((vid << 1) & 2, vid & 2);\n"
    "    PresenterVertex out;\n"
    "    out.position = float4(p * 2.0 - 1.0, 0.0, 1.0);\n"
    "    out.ndc = out.position.xy;\n"
    "    return out;\n"
    "}\n"
    "\n"
    "fragment float4 pc_presenter_fragment(PresenterVertex in [[stage_in]],\n"
    "                                      constant PresenterRect &rect [[buffer(1)]],\n"
    "                                      texture2d<float> picture [[texture(0)]],\n"
    "                                      sampler filter [[sampler(0)]]) {\n"
    "    float2 span = float2(rect.x1 - rect.x0, rect.y1 - rect.y0);\n"
    "    if (span.x <= 0.0 || span.y <= 0.0) {\n"
    "        return float4(0.0, 0.0, 0.0, 1.0);\n"
    "    }\n"
    "    float2 t = (in.ndc - float2(rect.x0, rect.y0)) / span;\n"
    "    if (t.x < 0.0 || t.x > 1.0 || t.y < 0.0 || t.y > 1.0) {\n"
    "        return float4(0.0, 0.0, 0.0, 1.0);\n"
    "    }\n"
    "    return float4(picture.sample(filter, float2(t.x, 1.0 - t.y)).rgb, 1.0);\n"
    "}\n"
    "\n"
    "/* R1 GPU display pass: sample the scaled VRAM display area (color texture holds expanded 15-bit RGB; raw texture\n"
    " * holds the 16-bit halfwords for 24-bit packed display modes, same RGBA8 encoding as gpu.metal). */\n"
    "struct GpuDisplayParams {\n"
    "    float uv0_x, uv0_y, uv1_x, uv1_y;\n"
    "    uint start_x, start_y, area_w, area_h;\n"
    "    uint blank, depth24;\n"
    "};\n"
    "\n"
    "static uint pc_presenter_fetch_hw(texture2d<float> raw, uint x, uint y) {\n"
    "    constexpr sampler s(coord::normalized, address::clamp_to_edge, filter::nearest);\n"
    "    float2 p = (float2(float(x & 1023u), float(y & 511u)) + 0.5) / float2(1024.0, 512.0);\n"
    "    float4 v = raw.sample(s, p);\n"
    "    return uint(round(v.r * 255.0)) | (uint(round(v.g * 255.0)) << 8);\n"
    "}\n"
    "\n"
    "fragment float4 pc_presenter_gpu_fragment(PresenterVertex in [[stage_in]],\n"
    "                                          constant PresenterRect &rect [[buffer(1)]],\n"
    "                                          constant GpuDisplayParams &info [[buffer(2)]],\n"
    "                                          texture2d<float> color [[texture(0)]],\n"
    "                                          texture2d<float> raw [[texture(1)]],\n"
    "                                          sampler filter [[sampler(0)]]) {\n"
    "    float2 span = float2(rect.x1 - rect.x0, rect.y1 - rect.y0);\n"
    "    if (span.x <= 0.0 || span.y <= 0.0) {\n"
    "        return float4(0.0, 0.0, 0.0, 1.0);\n"
    "    }\n"
    "    float2 t = (in.ndc - float2(rect.x0, rect.y0)) / span;\n"
    "    if (t.x < 0.0 || t.x > 1.0 || t.y < 0.0 || t.y > 1.0) {\n"
    "        return float4(0.0, 0.0, 0.0, 1.0);\n"
    "    }\n"
    "    if (info.blank != 0u) {\n"
    "        return float4(0.0, 0.0, 0.0, 1.0);\n"
    "    }\n"
    "    float2 up = float2(t.x, 1.0 - t.y);\n"
    "    if (info.depth24 != 0u && info.area_w != 0u && info.area_h != 0u) {\n"
    "        uint col = min(uint(floor(up.x * float(info.area_w))), info.area_w - 1u);\n"
    "        uint row = min(uint(floor(up.y * float(info.area_h))), info.area_h - 1u);\n"
    "        uint bi0 = col * 3u;\n"
    "        uint bi1 = bi0 + 1u;\n"
    "        uint bi2 = bi0 + 2u;\n"
    "        uint hw0 = pc_presenter_fetch_hw(raw, info.start_x + bi0 / 2u, info.start_y + row);\n"
    "        uint hw1 = pc_presenter_fetch_hw(raw, info.start_x + bi1 / 2u, info.start_y + row);\n"
    "        uint hw2 = pc_presenter_fetch_hw(raw, info.start_x + bi2 / 2u, info.start_y + row);\n"
    "        uint b0 = (bi0 & 1u) != 0u ? hw0 >> 8 : hw0 & 0xFFu;\n"
    "        uint b1 = (bi1 & 1u) != 0u ? hw1 >> 8 : hw1 & 0xFFu;\n"
    "        uint b2 = (bi2 & 1u) != 0u ? hw2 >> 8 : hw2 & 0xFFu;\n"
    "        return float4(float(b0) / 255.0, float(b1) / 255.0, float(b2) / 255.0, 1.0);\n"
    "    }\n"
    "    float2 uv = float2(info.uv0_x, info.uv0_y) + up * float2(info.uv1_x, info.uv1_y);\n"
    "    float3 c = color.sample(filter, uv).rgb;\n"
    "    return float4(c, 1.0);\n"
    "}\n"
;

struct PcMetalPresenter {
    SDL_Window *window;
    SDL_MetalView view;
    CAMetalLayer *layer;
    id<MTLDevice> device;
    id<MTLCommandQueue> queue;
    id<MTLRenderPipelineState> pipeline;
    id<MTLRenderPipelineState> gpu_pipeline;
    id<MTLSamplerState> sampler;
    id<MTLTexture> texture;
    u32 tex_w, tex_h;
    u8 *rgba;
    size_t rgba_size;
    PcPresenterConfig config;
    u32 drawable_w, drawable_h;
    id<MTLCommandBuffer> pending;
    id<CAMetalDrawable> pending_drawable;
};

struct PcMetalRect {
    float x0, y0, x1, y1;
};

struct PcMetalGpuDisplayParams {
    float uv0_x, uv0_y, uv1_x, uv1_y;
    u32 start_x, start_y, area_w, area_h;
    u32 blank, depth24;
};

static void set_err(char *err, size_t n, const char *fmt, ...) {
    va_list ap;

    if (err != NULL && n != 0) {
        va_start(ap, fmt);
        vsnprintf(err, n, fmt, ap);
        va_end(ap);
    }
}

static const char *ns_error(NSError *e, char *buf, size_t n) {
    const char *text = e != nil ? [[e localizedDescription] UTF8String] : "unknown error";

    if (text == NULL) text = "unknown error";
    snprintf(buf, n, "%s", text);
    return buf;
}

static void sync_drawable_size(PcMetalPresenter *p) {
    int w = 0, h = 0;

    if (p == NULL || p->layer == nil) return;
    if (SDL_GetWindowSizeInPixels(p->window, &w, &h) && w > 0 && h > 0) {
        if ((u32)w != p->drawable_w || (u32)h != p->drawable_h) {
            p->drawable_w = (u32)w;
            p->drawable_h = (u32)h;
            p->layer.drawableSize = CGSizeMake((CGFloat)w, (CGFloat)h);
        }
    }
}

static void query_family(id<MTLDevice> device, char *out, size_t n) {
    if (@available(macOS 26.0, *)) {
        if ([device supportsFamily:MTLGPUFamilyMetal4]) {
            snprintf(out, n, "metal4");
            return;
        }
    }
    if (@available(macOS 13.0, *)) {
        if ([device supportsFamily:MTLGPUFamilyMetal3]) {
            snprintf(out, n, "metal3");
            return;
        }
    }
    if ([device supportsFamily:MTLGPUFamilyApple9]) {
        snprintf(out, n, "apple9");
    } else if ([device supportsFamily:MTLGPUFamilyApple8]) {
        snprintf(out, n, "apple8");
    } else if ([device supportsFamily:MTLGPUFamilyApple7]) {
        snprintf(out, n, "apple7");
    } else if ([device supportsFamily:MTLGPUFamilyMac2]) {
        snprintf(out, n, "mac2");
    } else {
        snprintf(out, n, "common");
    }
}

void pc_metal_query_caps(PcMetalCaps *out) {
    if (out == NULL) return;
    memset(out, 0, sizeof(*out));
    @autoreleasepool {
        id<MTLDevice> device = MTLCreateSystemDefaultDevice();

        if (device == nil) {
            snprintf(out->reason, sizeof(out->reason), "no Metal device");
            return;
        }
        out->available = 1;
        {
            const char *name = [[device name] UTF8String];
            snprintf(out->device_name, sizeof(out->device_name), "%s", name != NULL ? name : "Metal device");
        }
        query_family(device, out->family, sizeof(out->family));
        if (@available(macOS 13.0, *)) {
            out->metal_fx_spatial = [MTLFXSpatialScalerDescriptor supportsDevice:device] ? 1 : 0;
            out->metal_fx_temporal = [MTLFXTemporalScalerDescriptor supportsDevice:device] ? 1 : 0;
            if (!out->metal_fx_spatial || !out->metal_fx_temporal) {
                snprintf(out->reason, sizeof(out->reason), "MetalFX is not supported by this device");
            }
        } else {
            snprintf(out->reason, sizeof(out->reason), "MetalFX needs macOS 13 or later");
        }
        [device release];
    }
}

int pc_metal_available(void) {
    int available = 0;
    @autoreleasepool {
        id<MTLDevice> device = MTLCreateSystemDefaultDevice();
        if (device != nil) {
            available = 1;
            [device release];
        }
    }
    return available;
}

static id<MTLLibrary> make_library(PcMetalPresenter *p, char *err, size_t err_size) {
    id<MTLLibrary> library = nil;
    NSError *e = nil;
    char base_buf[4096];

    base_buf[0] = 0;
    const char *base = SDL_GetBasePath();
    if (base != NULL) {
        snprintf(base_buf, sizeof(base_buf), "%s", base);
        SDL_free((void *)base);
    }
    if (base_buf[0] != 0) {
        const char *suffixes[] = {"presenter.metallib", "../presenter.metallib", "../Resources/presenter.metallib"};
        for (size_t i = 0; i < sizeof(suffixes) / sizeof(suffixes[0]) && library == nil; i++) {
            char path[4096];
            snprintf(path, sizeof(path), "%s%s", base_buf, suffixes[i]);
            NSString *file = [NSString stringWithUTF8String:path];
            if (file != nil && [[NSFileManager defaultManager] fileExistsAtPath:file]) {
                library = [p->device newLibraryWithURL:[NSURL fileURLWithPath:file] error:&e];
            }
        }
    }
    if (library == nil) {
        e = nil;
        library = [p->device newLibraryWithSource:[NSString stringWithUTF8String:kMetalShaderSource] options:nil error:&e];
    }
    if (library == nil) {
        char why[256];
        set_err(err, err_size, "cannot compile the Metal shader: %s", ns_error(e, why, sizeof(why)));
    }
    return library;
}

PcMetalPresenter *pc_metal_presenter_create(void *sdl_window, const PcPresenterConfig *config, char *err, size_t err_size) {
    PcMetalPresenter *p = (PcMetalPresenter *)calloc(1, sizeof(*p));
    char why[256];

    if (p == NULL) {
        set_err(err, err_size, "out of memory");
        return NULL;
    }
    if (sdl_window == NULL) {
        set_err(err, err_size, "no SDL window");
        free(p);
        return NULL;
    }
    if (config != NULL) p->config = *config;
    if (p->config.kind == PC_PRESENTER_AUTO) p->config.kind = PC_PRESENTER_METAL;
    p->window = (SDL_Window *)sdl_window;
    @autoreleasepool {
        p->device = MTLCreateSystemDefaultDevice();
        if (p->device == nil) {
            set_err(err, err_size, "no Metal device");
            free(p);
            return NULL;
        }
        p->view = SDL_Metal_CreateView(p->window);
        if (p->view == NULL) {
            set_err(err, err_size, "SDL_Metal_CreateView: %s", SDL_GetError());
            [p->device release];
            free(p);
            return NULL;
        }
        p->layer = (CAMetalLayer *)SDL_Metal_GetLayer(p->view);
        if (p->layer == nil) {
            set_err(err, err_size, "SDL_Metal_GetLayer: %s", SDL_GetError());
            SDL_Metal_DestroyView(p->view);
            [p->device release];
            free(p);
            return NULL;
        }
        p->layer.device = p->device;
        p->layer.pixelFormat = MTLPixelFormatBGRA8Unorm;
        p->layer.framebufferOnly = YES;
        p->queue = [p->device newCommandQueue];
        if (p->queue == nil) {
            set_err(err, err_size, "cannot create the Metal command queue");
            goto fail;
        }
        {
            id<MTLLibrary> library = make_library(p, err, err_size);
            if (library == nil) goto fail;
            id<MTLFunction> vs = [library newFunctionWithName:@"pc_presenter_vertex"];
            id<MTLFunction> fs = [library newFunctionWithName:@"pc_presenter_fragment"];
            if (vs == nil || fs == nil) {
                set_err(err, err_size, "the Metal shader has no presenter entry points");
                if (vs != nil) [vs release];
                if (fs != nil) [fs release];
                [library release];
                goto fail;
            }
            MTLRenderPipelineDescriptor *pd = [[MTLRenderPipelineDescriptor alloc] init];
            pd.vertexFunction = vs;
            pd.fragmentFunction = fs;
            pd.colorAttachments[0].pixelFormat = MTLPixelFormatBGRA8Unorm;
            NSError *pe = nil;
            p->pipeline = [p->device newRenderPipelineStateWithDescriptor:pd error:&pe];
            [pd release];
            [vs release];
            [fs release];
            if (p->pipeline == nil) {
                [library release];
                set_err(err, err_size, "cannot create the Metal presenter pipeline: %s", ns_error(pe, why, sizeof(why)));
                goto fail;
            }
            {
                id<MTLFunction> vs2 = [library newFunctionWithName:@"pc_presenter_vertex"];
                id<MTLFunction> fs2 = [library newFunctionWithName:@"pc_presenter_gpu_fragment"];
                if (vs2 == nil || fs2 == nil) {
                    set_err(err, err_size, "the Metal shader has no GPU display entry points");
                    if (vs2 != nil) [vs2 release];
                    if (fs2 != nil) [fs2 release];
                    [library release];
                    goto fail;
                }
                MTLRenderPipelineDescriptor *pd2 = [[MTLRenderPipelineDescriptor alloc] init];
                pd2.vertexFunction = vs2;
                pd2.fragmentFunction = fs2;
                pd2.colorAttachments[0].pixelFormat = MTLPixelFormatBGRA8Unorm;
                NSError *pe2 = nil;
                p->gpu_pipeline = [p->device newRenderPipelineStateWithDescriptor:pd2 error:&pe2];
                [pd2 release];
                [vs2 release];
                [fs2 release];
                [library release];
                if (p->gpu_pipeline == nil) {
                    set_err(err, err_size, "cannot create the Metal GPU display pipeline: %s", ns_error(pe2, why, sizeof(why)));
                    goto fail;
                }
            }
        }
        {
            MTLSamplerDescriptor *sd = [[MTLSamplerDescriptor alloc] init];
            BOOL linear = p->config.filter == PC_PRESENTER_FILTER_LINEAR;
            sd.minFilter = linear ? MTLSamplerMinMagFilterLinear : MTLSamplerMinMagFilterNearest;
            sd.magFilter = linear ? MTLSamplerMinMagFilterLinear : MTLSamplerMinMagFilterNearest;
            sd.mipFilter = MTLSamplerMipFilterNotMipmapped;
            sd.sAddressMode = MTLSamplerAddressModeClampToEdge;
            sd.tAddressMode = MTLSamplerAddressModeClampToEdge;
            p->sampler = [p->device newSamplerStateWithDescriptor:sd];
            [sd release];
            if (p->sampler == nil) {
                set_err(err, err_size, "cannot create the Metal sampler state");
                goto fail;
            }
        }
        {
            int w = 0, h = 0;
            if (SDL_GetWindowSizeInPixels(p->window, &w, &h) && w > 0 && h > 0) {
                p->drawable_w = (u32)w;
                p->drawable_h = (u32)h;
                p->layer.drawableSize = CGSizeMake((CGFloat)w, (CGFloat)h);
            }
        }
        return p;
fail:
        if (p->pending_drawable != nil) [p->pending_drawable release];
        if (p->pending != nil) [p->pending release];
        p->pending = nil;
        p->pending_drawable = nil;
        if (p->texture != nil) [p->texture release];
        if (p->sampler != nil) [p->sampler release];
        if (p->pipeline != nil) [p->pipeline release];
        if (p->gpu_pipeline != nil) [p->gpu_pipeline release];
        if (p->queue != nil) [p->queue release];
        SDL_Metal_DestroyView(p->view);
        [p->device release];
        free(p->rgba);
        free(p);
        return NULL;
    }
}

int pc_metal_presenter_resize(PcMetalPresenter *p, u32 width, u32 height, char *err, size_t err_size) {
    if (p == NULL || p->layer == nil) {
        set_err(err, err_size, "no Metal presenter");
        return -1;
    }
    if (width == 0 || height == 0) {
        set_err(err, err_size, "an empty drawable size");
        return -1;
    }
    p->drawable_w = width;
    p->drawable_h = height;
    p->layer.drawableSize = CGSizeMake((CGFloat)width, (CGFloat)height);
    return 0;
}

int pc_metal_presenter_set_fullscreen(PcMetalPresenter *p, int fullscreen, char *err, size_t err_size) {
    if (p == NULL) {
        set_err(err, err_size, "no Metal presenter");
        return -1;
    }
    if (!SDL_SetWindowFullscreen(p->window, fullscreen != 0)) {
        set_err(err, err_size, "cannot change fullscreen: %s", SDL_GetError());
        return -1;
    }
    sync_drawable_size(p);
    return 0;
}

static int ensure_texture(PcMetalPresenter *p, u32 w, u32 h, char *err, size_t err_size) {
    if (p->texture != nil && p->tex_w == w && p->tex_h == h) return 0;
    if (p->texture != nil) {
        [p->texture release];
        p->texture = nil;
        p->tex_w = p->tex_h = 0;
    }
    MTLTextureDescriptor *td = [MTLTextureDescriptor texture2DDescriptorWithPixelFormat:MTLPixelFormatRGBA8Unorm
                                                                                 width:w
                                                                                height:h
                                                                             mipmapped:NO];
    td.usage = MTLTextureUsageShaderRead;
    td.storageMode = MTLStorageModeShared;
    p->texture = [p->device newTextureWithDescriptor:td];
    if (p->texture == nil) {
        set_err(err, err_size, "cannot create the %ux%u Metal texture", w, h);
        return -1;
    }
    p->tex_w = w;
    p->tex_h = h;
    return 0;
}

int pc_metal_presenter_render(PcMetalPresenter *p, const u8 *rgb, u32 w, u32 h, char *err, size_t err_size) {
    if (p == NULL) {
        set_err(err, err_size, "no Metal presenter");
        return -1;
    }
    if (rgb == NULL || w == 0 || h == 0) {
        set_err(err, err_size, "an empty picture");
        return -1;
    }
    @autoreleasepool {
        if (w > SIZE_MAX / 4u / h) {
            set_err(err, err_size, "the picture is too large");
            return -1;
        }
        size_t bytes = (size_t)w * h * 4u;
        if (p->rgba_size < bytes) {
            u8 *copy = (u8 *)realloc(p->rgba, bytes);
            if (copy == NULL) {
                set_err(err, err_size, "out of memory");
                return -1;
            }
            p->rgba = copy;
            p->rgba_size = bytes;
        }
        if (pc_presenter_pack_rgba(rgb, w, h, p->rgba, p->rgba_size) == 0) {
            set_err(err, err_size, "cannot pack the picture for Metal");
            return -1;
        }
        if (ensure_texture(p, w, h, err, err_size) != 0) return -1;
        [p->texture replaceRegion:MTLRegionMake2D(0, 0, w, h)
                      mipmapLevel:0
                        withBytes:p->rgba
                      bytesPerRow:(NSUInteger)w * 4u];
        sync_drawable_size(p);
        if (p->pending != nil) {
            if (p->pending_drawable != nil) {
                [p->pending_drawable release];
                p->pending_drawable = nil;
            }
            [p->pending release];
            p->pending = nil;
        }
        id<CAMetalDrawable> drawable = [p->layer nextDrawable];
        if (drawable == nil) return 0;  /* occluded/minimised: no frame to present */
        id<MTLCommandBuffer> cmd = [p->queue commandBuffer];
        if (cmd == nil) {
            set_err(err, err_size, "cannot create a Metal command buffer");
            return -1;
        }
        MTLRenderPassDescriptor *pass = [MTLRenderPassDescriptor renderPassDescriptor];
        pass.colorAttachments[0].texture = drawable.texture;
        pass.colorAttachments[0].loadAction = MTLLoadActionClear;
        pass.colorAttachments[0].storeAction = MTLStoreActionStore;
        pass.colorAttachments[0].clearColor = MTLClearColorMake(0.0, 0.0, 0.0, 1.0);
        id<MTLRenderCommandEncoder> encoder = [cmd renderCommandEncoderWithDescriptor:pass];
        if (encoder == nil) {
            set_err(err, err_size, "cannot encode the Metal presenter pass");
            return -1;
        }
        PcPresenterRect r = pc_presenter_fit_rect(p->tex_w, p->tex_h, (u32)drawable.texture.width, (u32)drawable.texture.height,
                                                  p->config.fit);
        float dw = (float)drawable.texture.width, dh = (float)drawable.texture.height;
        PcMetalRect u;
        u.x0 = -1.0f + 2.0f * (float)r.x / dw;
        u.x1 = -1.0f + 2.0f * (float)(r.x + r.w) / dw;
        u.y1 = 1.0f - 2.0f * (float)r.y / dh;
        u.y0 = 1.0f - 2.0f * (float)(r.y + r.h) / dh;
        [encoder setRenderPipelineState:p->pipeline];
        [encoder setFragmentBytes:&u length:sizeof(u) atIndex:1];
        [encoder setFragmentTexture:p->texture atIndex:0];
        [encoder setFragmentSamplerState:p->sampler atIndex:0];
        [encoder drawPrimitives:MTLPrimitiveTypeTriangle vertexStart:0 vertexCount:3];
        [encoder endEncoding];
        p->pending = cmd;
        p->pending_drawable = drawable;
        [cmd retain];
        [drawable retain];
        return 0;
    }
}

int pc_metal_presenter_render_gpu(PcMetalPresenter *p, void *color_texture, void *raw_texture, const PcDisplayArea *area,
                                  char *err, size_t err_size) {
    if (p == NULL) {
        set_err(err, err_size, "no Metal presenter");
        return -1;
    }
    if (color_texture == NULL || raw_texture == NULL || area == NULL || area->w == 0 || area->h == 0) {
        set_err(err, err_size, "an empty GPU display area");
        return -1;
    }
    @autoreleasepool {
        sync_drawable_size(p);
        if (p->pending != nil) {
            if (p->pending_drawable != nil) {
                [p->pending_drawable release];
                p->pending_drawable = nil;
            }
            [p->pending release];
            p->pending = nil;
        }
        id<CAMetalDrawable> drawable = [p->layer nextDrawable];
        if (drawable == nil) return 0;
        id<MTLCommandBuffer> cmd = [p->queue commandBuffer];
        if (cmd == nil) {
            set_err(err, err_size, "cannot create a Metal command buffer");
            return -1;
        }
        MTLRenderPassDescriptor *pass = [MTLRenderPassDescriptor renderPassDescriptor];
        pass.colorAttachments[0].texture = drawable.texture;
        pass.colorAttachments[0].loadAction = MTLLoadActionClear;
        pass.colorAttachments[0].storeAction = MTLStoreActionStore;
        pass.colorAttachments[0].clearColor = MTLClearColorMake(0.0, 0.0, 0.0, 1.0);
        id<MTLRenderCommandEncoder> encoder = [cmd renderCommandEncoderWithDescriptor:pass];
        if (encoder == nil) {
            set_err(err, err_size, "cannot encode the Metal GPU display pass");
            return -1;
        }
        PcPresenterRect r = pc_presenter_fit_rect(area->w, area->h, (u32)drawable.texture.width,
                                                  (u32)drawable.texture.height, p->config.fit);
        float dw = (float)drawable.texture.width, dh = (float)drawable.texture.height;
        PcMetalRect u;
        PcMetalGpuDisplayParams info;
        u.x0 = -1.0f + 2.0f * (float)r.x / dw;
        u.x1 = -1.0f + 2.0f * (float)(r.x + r.w) / dw;
        u.y1 = 1.0f - 2.0f * (float)r.y / dh;
        u.y0 = 1.0f - 2.0f * (float)(r.y + r.h) / dh;
        info.uv0_x = (float)area->x / 1024.0f;
        info.uv0_y = (float)area->y / 512.0f;
        info.uv1_x = (float)area->w / 1024.0f;
        info.uv1_y = (float)area->h / 512.0f;
        info.start_x = area->x;
        info.start_y = area->y;
        info.area_w = area->w;
        info.area_h = area->h;
        info.blank = area->blank ? 1u : 0u;
        info.depth24 = area->depth24 ? 1u : 0u;
        [encoder setRenderPipelineState:p->gpu_pipeline];
        [encoder setFragmentBytes:&u length:sizeof(u) atIndex:1];
        [encoder setFragmentBytes:&info length:sizeof(info) atIndex:2];
        [encoder setFragmentTexture:(id<MTLTexture>)color_texture atIndex:0];
        [encoder setFragmentTexture:(id<MTLTexture>)raw_texture atIndex:1];
        [encoder setFragmentSamplerState:p->sampler atIndex:0];
        [encoder drawPrimitives:MTLPrimitiveTypeTriangle vertexStart:0 vertexCount:3];
        [encoder endEncoding];
        p->pending = cmd;
        p->pending_drawable = drawable;
        [cmd retain];
        [drawable retain];
        return 0;
    }
}

int pc_metal_presenter_present(PcMetalPresenter *p, char *err, size_t err_size) {
    int failed = 0;

    if (p == NULL) {
        set_err(err, err_size, "no Metal presenter");
        return -1;
    }
    if (p->pending == nil) return 0;
    @autoreleasepool {
        id<MTLCommandBuffer> cmd = p->pending;
        id<CAMetalDrawable> drawable = p->pending_drawable;
        p->pending = nil;
        p->pending_drawable = nil;
        [cmd presentDrawable:drawable];
        [cmd commit];
        [cmd waitUntilScheduled];
        if ([cmd status] == MTLCommandBufferStatusError) {
            char why[256];
            set_err(err, err_size, "presenting the picture: %s", ns_error([cmd error], why, sizeof(why)));
            failed = 1;
        }
        [drawable release];
        [cmd release];
    }
    return failed ? -1 : 0;
}

const char *pc_metal_presenter_device(const PcMetalPresenter *p) {
    if (p == NULL || p->device == nil) return "";
    const char *name = [[p->device name] UTF8String];
    return name != NULL ? name : "";
}

void *pc_metal_presenter_device_handle(PcMetalPresenter *p) {
    return p != NULL ? (void *)p->device : NULL;
}

void *pc_metal_presenter_queue_handle(PcMetalPresenter *p) {
    return p != NULL ? (void *)p->queue : NULL;
}

void pc_metal_presenter_close(PcMetalPresenter *p) {
    if (p == NULL) return;
    @autoreleasepool {
        if (p->pending != nil) {
            if (p->pending_drawable != nil) [p->pending_drawable release];
            [p->pending release];
            p->pending = nil;
            p->pending_drawable = nil;
        }
        if (p->texture != nil) [p->texture release];
        if (p->sampler != nil) [p->sampler release];
        if (p->pipeline != nil) [p->pipeline release];
        if (p->gpu_pipeline != nil) [p->gpu_pipeline release];
        if (p->queue != nil) [p->queue release];
        if (p->view != NULL) {
            SDL_Metal_DestroyView(p->view);
            p->view = NULL;
        }
        if (p->device != nil) [p->device release];
    }
    free(p->rgba);
    free(p);
}
