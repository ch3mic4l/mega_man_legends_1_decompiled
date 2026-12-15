/* The renderer-neutral GPU front end (gpu_front.h): GP0 command decode, GP0/GP1 state, VRAM scale limits and the
 * active-backend router. Written from the same psx-spx rules as gpu_soft.c; no rasterization here. */
#include "gpu_front.h"

#include "flicker.h"
#include "gpu_classic.h"
#include "gpu_soft.h"

#include <stdio.h>
#include <string.h>

static s32 sext11(u32 v) {
    return (s32)((v & 0x7FFu) ^ 0x400u) - 0x400u;
}

static u32 cmd_len(const u32 *w, u32 avail, u32 cmd, GpuFrontGp0Kind *kind) {
    switch (cmd >> 5) {
    case 0:
        *kind = cmd == 0x02u ? GPU_FRONT_GP0_FILL : cmd == 0x1Fu ? GPU_FRONT_GP0_IRQ : cmd == 0x03u ? GPU_FRONT_GP0_UNKNOWN
                                                                                                      : GPU_FRONT_GP0_NOP;
        return cmd == 0x02u ? 3u : 1u;
    case 1: {
        u32 nv = (cmd & 0x08u) ? 4u : 3u;
        u32 tex = (cmd >> 2) & 1u;
        u32 shaded = (cmd >> 4) & 1u;

        *kind = GPU_FRONT_GP0_POLYGON;
        return 1u + nv * (1u + tex) + (nv - 1u) * shaded;
    }
    case 2: {
        if (cmd & 0x08u) {
            u32 step = ((cmd >> 4) & 1u) ? 2u : 1u;
            u32 idx = step == 2u ? 4u : 3u;

            *kind = GPU_FRONT_GP0_POLYLINE;
            for (;;) {
                if (idx >= avail) return 0;   /* overrun: no terminator in the call */
                if ((w[idx] & 0xF000F000u) == 0x50005000u) return idx + 1u;
                idx += step;
                if (idx > avail) return 0;
            }
        }
        *kind = GPU_FRONT_GP0_LINE;
        return (cmd & 0x10u) ? 4u : 3u;
    }
    case 3:
        *kind = GPU_FRONT_GP0_RECT;
        return 2u + ((cmd >> 2) & 1u) + (((cmd >> 3) & 3u) == 0 ? 1u : 0u);
    case 4:
        *kind = GPU_FRONT_GP0_COPY;
        return 4u;
    case 5:
        *kind = GPU_FRONT_GP0_UPLOAD;
        return 3u;
    case 6:
        *kind = GPU_FRONT_GP0_READ;
        return 3u;
    default:
        if (cmd >= 0xE1u && cmd <= 0xE6u) *kind = GPU_FRONT_GP0_ENV;
        else if (cmd == 0xE0u || cmd <= 0xEFu) *kind = GPU_FRONT_GP0_NOP;
        else *kind = GPU_FRONT_GP0_UNKNOWN;
        return 1u;
    }
}

static u32 copy_w(u32 size_word) {
    return (((size_word & 0xFFFFu) - 1u) & 0x3FFu) + 1u;
}

static u32 copy_h(u32 size_word) {
    return (((size_word >> 16) - 1u) & 0x1FFu) + 1u;
}

u32 gpu_front_step_gp0(GpuFrontXfer *x, const u32 *words, u32 count, GpuFrontStep *out) {
    memset(out, 0, sizeof(*out));
    if (count == 0) {
        out->kind = GPU_FRONT_GP0_NOP;
        return 0;
    }
    if (x->wr_active) {
        u32 total = x->wr_w * x->wr_h;
        u32 left = total > x->wr_idx ? total - x->wr_idx : 0;
        u32 need = (left + 1u) / 2u;
        u32 used = need < count ? need : count;

        out->kind = GPU_FRONT_GP0_UPLOAD_DATA;
        out->words = words;
        out->nwords = used;
        x->wr_idx += (used * 2u > left) ? left : used * 2u;
        if (x->wr_idx >= total) x->wr_active = 0;
        out->pending_after = x->wr_active;
        return used;
    }
    {
        u32 cmd = words[0] >> 24;
        GpuFrontGp0Kind kind = GPU_FRONT_GP0_NOP;
        u32 need = cmd_len(words, count, cmd, &kind);

        if (need == 0 || need > count) {
            out->kind = GPU_FRONT_GP0_OVERRUN;
            out->code = cmd;
            out->nwords = count;
            return count;
        }
        out->kind = kind;
        out->words = words;
        out->nwords = need;
        out->code = cmd;
        out->r = (u8)(words[0] & 0xFFu);
        out->g = (u8)((words[0] >> 8) & 0xFFu);
        out->b = (u8)((words[0] >> 16) & 0xFFu);
        switch (kind) {
        case GPU_FRONT_GP0_POLYGON:
            out->gouraud = (u8)((cmd >> 4) & 1u);
            out->quad = (u8)((cmd >> 3) & 1u);
            out->textured = (u8)((cmd >> 2) & 1u);
            out->semi = (u8)((cmd >> 1) & 1u);
            out->raw = (u8)(cmd & 1u);
            break;
        case GPU_FRONT_GP0_LINE:
        case GPU_FRONT_GP0_POLYLINE:
            out->gouraud = (u8)((cmd >> 4) & 1u);
            out->polyline = (u8)((cmd >> 3) & 1u);
            out->semi = (u8)((cmd >> 1) & 1u);
            break;
        case GPU_FRONT_GP0_RECT:
            out->rect_size = (u8)((cmd >> 3) & 3u);
            out->textured = (u8)((cmd >> 2) & 1u);
            out->semi = (u8)((cmd >> 1) & 1u);
            break;
        case GPU_FRONT_GP0_FILL:
            out->color = words[0] & ((1u << 24) - 1u);
            out->x = words[1] & 0x3F0u;
            out->y = (words[1] >> 16) & 0x1FFu;
            out->w = ((words[2] & 0x3FFu) + 0xFu) & ~0xFu;
            out->h = (words[2] >> 16) & 0x1FFu;
            break;
        case GPU_FRONT_GP0_COPY:
            out->x = words[1] & 0x3FFu;
            out->y = (words[1] >> 16) & 0x1FFu;
            out->w = words[2] & 0x3FFu;
            out->h = (words[2] >> 16) & 0x1FFu;
            /* keep the copy rectangle in x..w / y..h fields below via separate raw fields? The backend parses COPY
             * from out->words directly; expose sizes through the struct's masked fields only where unambiguous. */
            break;
        case GPU_FRONT_GP0_UPLOAD:
        case GPU_FRONT_GP0_READ:
            out->x = words[1] & 0x3FFu;
            out->y = (words[1] >> 16) & 0x1FFu;
            out->w = copy_w(words[2]);
            out->h = copy_h(words[2]);
            if (kind == GPU_FRONT_GP0_UPLOAD) {
                x->wr_x = out->x;
                x->wr_y = out->y;
                x->wr_w = out->w;
                x->wr_h = out->h;
                x->wr_idx = 0;
                x->wr_active = 1;
                out->pending_after = 1;
            }
            break;
        default:
            break;
        }
        return need;
    }
}

/* ---- state -------------------------------------------------------------------------------------------------- */

void gpu_front_state_gp1_reset(GpuFrontState *s) {
    s->draw_mode = 0;
    s->tex_window = 0;
    s->area_tl = s->area_br = 0;
    s->area_x1 = s->area_y1 = s->area_x2 = s->area_y2 = 0;
    s->offset_raw = 0;
    s->off_x = s->off_y = 0;
    s->mask_set = s->mask_check = 0;
    s->start_x = s->start_y = 0;
    s->hrange_x1 = 0x200;
    s->hrange_x2 = 0x200 + 256 * 10;
    s->vrange_y1 = 0x10;
    s->vrange_y2 = 0x10 + 240;
    s->mode = 0;
    s->display_off = 1;
    s->dma_dir = 0;
    s->irq = 0;
}

void gpu_front_state_init(GpuFrontState *s) {
    memset(s, 0, sizeof(*s));
    gpu_front_state_gp1_reset(s);
}

int gpu_front_state_gp0_env(GpuFrontState *s, u32 w) {
    switch (w >> 24) {
    case 0xE1:
        s->draw_mode = w & 0x3FFFu;
        return 1;
    case 0xE2:
        s->tex_window = w & 0xFFFFFu;
        return 1;
    case 0xE3:
        s->area_tl = w & 0xFFFFFu;
        s->area_x1 = (s32)(w & 0x3FFu);
        s->area_y1 = (s32)((w >> 10) & 0x3FFu);
        return 1;
    case 0xE4:
        s->area_br = w & 0xFFFFFu;
        s->area_x2 = (s32)(w & 0x3FFu);
        s->area_y2 = (s32)((w >> 10) & 0x3FFu);
        return 1;
    case 0xE5:
        s->offset_raw = w & 0x3FFFFFu;
        s->off_x = sext11(w);
        s->off_y = sext11(w >> 11);
        return 1;
    case 0xE6:
        s->mask_set = w & 1u;
        s->mask_check = (w >> 1) & 1u;
        return 1;
    default:
        return 0;
    }
}

void gpu_front_state_polygon_tpage(GpuFrontState *s, u32 attr) {
    s->draw_mode = (s->draw_mode & ~0x9FFu) | (attr & 0x9FFu);
}

void gpu_front_state_gp1(GpuFrontState *s, u32 word) {
    u32 cmd = (word >> 24) & 0x3Fu;

    switch (cmd) {
    case 0x00:
        gpu_front_state_gp1_reset(s);
        break;
    case 0x01:
        break;
    case 0x02:
        s->irq = 0;
        break;
    case 0x03:
        s->display_off = (u8)(word & 1u);
        break;
    case 0x04:
        s->dma_dir = (u8)(word & 3u);
        break;
    case 0x05:
        s->start_x = (u16)(word & 0x3FFu);
        s->start_y = (u16)((word >> 10) & 0x1FFu);
        break;
    case 0x06:
        s->hrange_x1 = (u16)(word & 0xFFFu);
        s->hrange_x2 = (u16)((word >> 12) & 0xFFFu);
        break;
    case 0x07:
        s->vrange_y1 = (u16)(word & 0x3FFu);
        s->vrange_y2 = (u16)((word >> 10) & 0x3FFu);
        break;
    case 0x08:
        s->mode = (u8)(word & 0x7Fu);
        break;
    default:
        if ((cmd & 0x30u) == 0x10u) {
            switch (word & 0xFu) {
            case 2: s->gpuread = s->tex_window; break;
            case 3: s->gpuread = s->area_tl; break;
            case 4: s->gpuread = s->area_br; break;
            case 5: s->gpuread = s->offset_raw; break;
            case 7: s->gpuread = 2; break;
            case 8: s->gpuread = 0; break;
            default: break;
            }
        }
        break;
    }
}

u32 gpu_front_state_status(const GpuFrontState *s) {
    u32 st = s->draw_mode & 0x7FFu;
    u32 dreq;

    st |= s->mask_set << 11;
    st |= s->mask_check << 12;
    if ((s->mode & 0x20u) == 0) st |= 1u << 13;
    st |= ((s->draw_mode >> 11) & 1u) << 15;
    st |= (u32)((s->mode >> 6) & 1u) << 16;
    st |= (u32)(s->mode & 3u) << 17;
    st |= (u32)((s->mode >> 2) & 1u) << 19;
    st |= (u32)((s->mode >> 3) & 1u) << 20;
    st |= (u32)((s->mode >> 4) & 1u) << 21;
    st |= (u32)((s->mode >> 5) & 1u) << 22;
    st |= (u32)s->display_off << 23;
    st |= (u32)s->irq << 24;
    dreq = s->dma_dir == 0 ? 0u : s->dma_dir == 3 ? 0u : 1u;
    st |= dreq << 25;
    st |= 1u << 26;
    st |= 1u << 28;
    st |= (u32)s->dma_dir << 29;
    return st;
}

void gpu_front_state_env_words(const GpuFrontState *s, u32 e[6]) {
    e[0] = 0xE1000000u | (s->draw_mode & 0x3FFFu);
    e[1] = 0xE2000000u | (s->tex_window & 0xFFFFFu);
    e[2] = 0xE3000000u | (s->area_tl & 0xFFFFFu);
    e[3] = 0xE4000000u | (s->area_br & 0xFFFFFu);
    e[4] = 0xE5000000u | (s->offset_raw & 0x3FFFFFu);
    e[5] = 0xE6000000u | (s->mask_set & 1u) | ((s->mask_check & 1u) << 1);
}

/* ---- VRAM scaling ------------------------------------------------------------------------------------------- */

u32 gpu_front_scale_w(int n) {
    return GPU_FRONT_VRAM_W * (u32)n;
}

u32 gpu_front_scale_h(int n) {
    return GPU_FRONT_VRAM_H * (u32)n;
}

uint64_t gpu_front_scale_bytes(int n, u32 bytes_per_pixel) {
    return (uint64_t)GPU_FRONT_VRAM_W * GPU_FRONT_VRAM_H * (uint64_t)n * (uint64_t)n * (uint64_t)bytes_per_pixel;
}

int gpu_front_scale_clamp(int requested, u32 max_dim, uint64_t budget_bytes, u32 bytes_per_pixel,
                          char *why, size_t why_size) {
    int n = requested;
    const char *reason = NULL;

    if (why != NULL && why_size != 0) why[0] = 0;
    if (n < GPU_FRONT_SCALE_MIN) n = GPU_FRONT_SCALE_MIN;
    if (n > GPU_FRONT_SCALE_MAX) {
        n = GPU_FRONT_SCALE_MAX;
        reason = "8x maximum";
    }
    while (n > GPU_FRONT_SCALE_MIN && max_dim != 0 && (gpu_front_scale_w(n) > max_dim || gpu_front_scale_h(n) > max_dim)) {
        n--;
        reason = "device texture limit";
    }
    while (n > GPU_FRONT_SCALE_MIN && budget_bytes != 0 && gpu_front_scale_bytes(n, bytes_per_pixel) > budget_bytes) {
        n--;
        reason = "memory budget";
    }
    if (n != requested && why != NULL && why_size != 0 && reason != NULL) {
        snprintf(why, why_size, "%s", reason);
    }
    return n;
}

/* ---- renderer option ---------------------------------------------------------------------------------------- */

int pc_gpu_renderer_parse(const char *text, PcGpuRendererKind *out) {
    if (text == NULL) return -1;
    if (strcmp(text, "auto") == 0 || strcmp(text, "soft") == 0 || strcmp(text, "default") == 0) {
        if (out != NULL) *out = PC_GPU_RENDERER_SOFT;
        return 0;
    }
    if (strcmp(text, "metal") == 0) {
        if (out != NULL) *out = PC_GPU_RENDERER_METAL;
        return 0;
    }
    return -1;
}

const char *pc_gpu_renderer_name(PcGpuRendererKind kind) {
    return kind == PC_GPU_RENDERER_METAL ? "metal" : "soft";
}

PcGpuRendererKind pc_gpu_renderer_select(const char *config_value, const char *cli_value) {
    PcGpuRendererKind kind = PC_GPU_RENDERER_SOFT;

    if (cli_value != NULL && *cli_value != 0) {
        return pc_gpu_renderer_parse(cli_value, &kind) == 0 ? kind : PC_GPU_RENDERER_SOFT;
    }
    if (config_value != NULL && *config_value != 0) {
        return pc_gpu_renderer_parse(config_value, &kind) == 0 ? kind : PC_GPU_RENDERER_SOFT;
    }
    return PC_GPU_RENDERER_SOFT;
}

int pc_gpu_renderer_supported(PcGpuRendererKind kind) {
    if (kind == PC_GPU_RENDERER_METAL) {
#ifdef __APPLE__
        return 1;
#else
        return 0;
#endif
    }
    return kind == PC_GPU_RENDERER_SOFT;
}

/* ---- the active backend router ------------------------------------------------------------------------------ */

static GpuFrontBackend g_backend;
static void *g_backend_user;
static int g_backend_active;

void gpu_front_set_backend(const GpuFrontBackend *backend, void *user) {
    if (backend == NULL) {
        memset(&g_backend, 0, sizeof(g_backend));
        g_backend_user = NULL;
        g_backend_active = 0;
        return;
    }
    g_backend = *backend;
    g_backend_user = user;
    g_backend_active = 1;
}

int gpu_front_backend_active(void) {
    return g_backend_active;
}

void gpu_front_reset(void) {
    pc_flicker_clear_captures();
    gpu_soft_reset();
    if (g_backend_active && g_backend.reset != NULL) {
        g_backend.reset(g_backend_user);
    }
}

u32 gpu_front_gp0(const u32 *words, u32 count) {
    u32 n = gpu_soft_gp0(words, count);

    if (g_backend_active && g_backend.gp0 != NULL && count != 0) {
        g_backend.gp0(words, count, g_backend_user);
    }
    return n;
}

void gpu_front_gp1(u32 word) {
    gpu_soft_gp1(word);
    if (g_backend_active && g_backend.gp1 != NULL) {
        g_backend.gp1(word, g_backend_user);
    }
}

void gpu_front_ot_end(void) {
    if (g_backend_active && g_backend.ot_end != NULL) {
        g_backend.ot_end(g_backend_user);
    }
}

u32 gpu_front_gpuread(void) {
    return gpu_soft_gpuread();
}

u32 gpu_front_status(void) {
    return gpu_soft_status();
}

void gpu_front_sink(const u32 *words, u32 count, void *user) {
    (void)user;
    /* gpu_soft_sink emits the OT_PACKET tap metadata that --dump-gpu-at records, then executes on the software GPU. */
    gpu_soft_sink(words, count, NULL);
    if (g_backend_active && g_backend.gp0 != NULL && count != 0) {
        g_backend.gp0(words, count, g_backend_user);
    }
}

void gpu_front_install(void) {
    gpu_set_prim_sink(gpu_front_sink, NULL);
}
