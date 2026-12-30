/* pc_screencap.exe: a part of the screen as the display gets it, into a 24-bit BMP (m7-winfull20a; tools/pc/win/vk_run.ps1).
 *
 *   pc_screencap OUT.bmp X Y W H
 *
 * Desktop Duplication hands out the picture of one display after the window manager and after any picture a full-screen window flips
 * straight to the display, which a copy from the screen's device context (CopyFromScreen) can miss. X, Y, W, H are screen pixels and
 * must lie on one display. Prints one line, "screencap: WxH colours=N": N is how many colours a grid of 64 x 48 points holds.
 * Exit 0 written; 2 usage; 3 anything it could not do (it says what): no picture is written then.
 * dxgi.dll and d3d11.dll are opened at run time, from the system folder only: the Windows build's check lets a program import only the
 * DLLs every Windows has had from the start (tools/pc/win/win_compile.py, win_check.sh). */
#define COBJMACROS
#include <windows.h>
#include <d3d11.h>
#include <dxgi1_2.h>

#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <wchar.h>

#define FIRST_FRAME_MS 2000u    /* a duplication's first picture is the whole display as it is; a still screen sends no second one */
#define GRID_W 64
#define GRID_H 48

static int fail(const char *what, HRESULT hr) {
    fprintf(stderr, "screencap: %s (0x%08lx)\n", what, (unsigned long)hr);
    return 3;
}

/* a function of a DLL in Windows' own folder; NULL when the DLL or the name is not there */
static FARPROC system_function(const wchar_t *dll, const char *name) {
    HMODULE module = LoadLibraryExW(dll, NULL, LOAD_LIBRARY_SEARCH_SYSTEM32);

    return module != NULL ? GetProcAddress(module, name) : NULL;
}

typedef HRESULT (WINAPI *CreateFactoryFn)(REFIID, void **);
typedef HRESULT (WINAPI *CreateDeviceFn)(IDXGIAdapter *, D3D_DRIVER_TYPE, HMODULE, UINT, const D3D_FEATURE_LEVEL *, UINT, UINT, ID3D11Device **,
                                         D3D_FEATURE_LEVEL *, ID3D11DeviceContext **);

/* the display that holds the whole rectangle, and the adapter it hangs on */
static IDXGIOutput1 *find_output(const RECT *want, IDXGIAdapter1 **adapter_out, DXGI_OUTPUT_DESC *desc) {
    IDXGIFactory1 *factory = NULL;
    IDXGIOutput1 *found = NULL;
    UINT a, o;
    CreateFactoryFn create = (CreateFactoryFn)(void (*)(void))system_function(L"dxgi.dll", "CreateDXGIFactory1");

    if (create == NULL || FAILED(create(&IID_IDXGIFactory1, (void **)&factory))) {
        return NULL;
    }
    for (a = 0; found == NULL; a++) {
        IDXGIAdapter1 *adapter = NULL;

        if (IDXGIFactory1_EnumAdapters1(factory, a, &adapter) != S_OK) {
            break;
        }
        for (o = 0; found == NULL; o++) {
            IDXGIOutput *output = NULL;

            if (IDXGIAdapter1_EnumOutputs(adapter, o, &output) != S_OK) {
                break;
            }
            if (SUCCEEDED(IDXGIOutput_GetDesc(output, desc)) && desc->AttachedToDesktop &&
                want->left >= desc->DesktopCoordinates.left && want->top >= desc->DesktopCoordinates.top &&
                want->right <= desc->DesktopCoordinates.right && want->bottom <= desc->DesktopCoordinates.bottom) {
                if (FAILED(IDXGIOutput_QueryInterface(output, &IID_IDXGIOutput1, (void **)&found))) {
                    found = NULL;
                }
            }
            IDXGIOutput_Release(output);
        }
        if (found != NULL) {
            *adapter_out = adapter;
        } else {
            IDXGIAdapter1_Release(adapter);
        }
    }
    IDXGIFactory1_Release(factory);
    return found;
}

static int write_bmp(const wchar_t *path, const unsigned char *bgra, UINT pitch, int w, int h, unsigned *colours) {
    const DWORD row = ((DWORD)w * 3u + 3u) & ~3u;
    BITMAPFILEHEADER fh;
    BITMAPINFOHEADER ih;
    unsigned char *line = calloc(row, 1);
    unsigned seen[GRID_W * GRID_H];
    unsigned n = 0, i;
    FILE *f;
    int x, y, ok;

    if (line == NULL) {
        return 0;
    }
    for (y = 0; y < GRID_H; y++) {
        for (x = 0; x < GRID_W; x++) {
            const unsigned char *px = bgra + (size_t)(((2 * y + 1) * h) / (2 * GRID_H)) * pitch + (size_t)(((2 * x + 1) * w) / (2 * GRID_W)) * 4u;
            const unsigned c = (unsigned)px[0] | (unsigned)px[1] << 8 | (unsigned)px[2] << 16;

            for (i = 0; i < n && seen[i] != c; i++) {
            }
            if (i == n) {
                seen[n++] = c;
            }
        }
    }
    *colours = n;
    f = _wfopen(path, L"wb");
    if (f == NULL) {
        free(line);
        return 0;
    }
    memset(&fh, 0, sizeof(fh));
    memset(&ih, 0, sizeof(ih));
    fh.bfType = 0x4D42;
    fh.bfOffBits = sizeof(fh) + sizeof(ih);
    fh.bfSize = fh.bfOffBits + row * (DWORD)h;
    ih.biSize = sizeof(ih);
    ih.biWidth = w;
    ih.biHeight = -h;       /* top line first */
    ih.biPlanes = 1;
    ih.biBitCount = 24;
    ih.biSizeImage = row * (DWORD)h;
    ok = fwrite(&fh, sizeof(fh), 1, f) == 1 && fwrite(&ih, sizeof(ih), 1, f) == 1;
    for (y = 0; ok && y < h; y++) {
        const unsigned char *in = bgra + (size_t)y * pitch;

        for (x = 0; x < w; x++) {
            line[x * 3] = in[x * 4];
            line[x * 3 + 1] = in[x * 4 + 1];
            line[x * 3 + 2] = in[x * 4 + 2];
        }
        ok = fwrite(line, row, 1, f) == 1;
    }
    ok = fclose(f) == 0 && ok;
    free(line);
    if (!ok) {
        _wremove(path);
    }
    return ok;
}

int wmain(int argc, wchar_t **argv) {
    static const D3D_FEATURE_LEVEL levels[] = { D3D_FEATURE_LEVEL_11_0, D3D_FEATURE_LEVEL_10_1, D3D_FEATURE_LEVEL_10_0 };
    IDXGIAdapter1 *adapter = NULL;
    IDXGIOutput1 *output;
    CreateDeviceFn create_device;
    IDXGIOutputDuplication *dup = NULL;
    IDXGIResource *resource = NULL;
    ID3D11Device *device = NULL;
    ID3D11DeviceContext *context = NULL;
    ID3D11Texture2D *frame = NULL, *copy = NULL;
    D3D11_TEXTURE2D_DESC td;
    D3D11_MAPPED_SUBRESOURCE map;
    D3D11_BOX box;
    DXGI_OUTPUT_DESC od;
    DXGI_OUTDUPL_DESC dd;
    DXGI_OUTDUPL_FRAME_INFO info;
    RECT want;
    HRESULT hr;
    unsigned colours = 0;
    long v[4];
    int i, w, h, rc = 3;

    if (argc != 6) {
        fprintf(stderr, "usage: pc_screencap OUT.bmp X Y W H\n");
        return 2;
    }
    for (i = 0; i < 4; i++) {
        wchar_t *end;

        v[i] = wcstol(argv[2 + i], &end, 10);
        if (*argv[2 + i] == L'\0' || *end != L'\0' || v[i] < -100000 || v[i] > 100000) {
            fprintf(stderr, "usage: pc_screencap OUT.bmp X Y W H\n");
            return 2;
        }
    }
    if (v[2] < 1 || v[3] < 1) {
        fprintf(stderr, "screencap: nothing to take: %ldx%ld\n", v[2], v[3]);
        return 3;
    }
    _wremove(argv[1]);  /* an older picture must not pass for this one */
    w = (int)v[2];
    h = (int)v[3];
    want.left = v[0];
    want.top = v[1];
    want.right = v[0] + v[2];
    want.bottom = v[1] + v[3];
    output = find_output(&want, &adapter, &od);
    if (output == NULL) {
        fprintf(stderr, "screencap: no display holds %ldx%ld at %ld,%ld\n", v[2], v[3], v[0], v[1]);
        return 3;
    }
    create_device = (CreateDeviceFn)(void (*)(void))system_function(L"d3d11.dll", "D3D11CreateDevice");
    if (create_device == NULL) {
        return fail("no D3D11CreateDevice in the system's d3d11.dll", HRESULT_FROM_WIN32(GetLastError()));
    }
    hr = create_device((IDXGIAdapter *)adapter, D3D_DRIVER_TYPE_UNKNOWN, NULL, 0, levels, 3, D3D11_SDK_VERSION, &device, NULL, &context);
    if (FAILED(hr)) {
        return fail("no Direct3D device on the display's adapter", hr);
    }
    hr = IDXGIOutput1_DuplicateOutput(output, (IUnknown *)device, &dup);
    if (FAILED(hr)) {
        return fail("the display cannot be duplicated", hr);
    }
    IDXGIOutputDuplication_GetDesc(dup, &dd);
    if (dd.Rotation != DXGI_MODE_ROTATION_IDENTITY && dd.Rotation != DXGI_MODE_ROTATION_UNSPECIFIED) {
        fprintf(stderr, "screencap: a turned display is not handled\n");
        return 3;
    }
    /* the first frame that carries a picture: one with only the pointer in it has LastPresentTime 0 */
    {
        const DWORD until = GetTickCount() + FIRST_FRAME_MS;

        for (;;) {
            hr = IDXGIOutputDuplication_AcquireNextFrame(dup, 250, &info, &resource);
            if (hr == S_OK && info.LastPresentTime.QuadPart != 0) {
                break;
            }
            if (hr == S_OK) {
                IDXGIResource_Release(resource);
                resource = NULL;
                IDXGIOutputDuplication_ReleaseFrame(dup);
            } else if (hr != DXGI_ERROR_WAIT_TIMEOUT) {
                return fail("no picture from the display", hr);
            }
            if ((LONG)(GetTickCount() - until) >= 0) {
                fprintf(stderr, "screencap: no picture from the display in %u ms\n", FIRST_FRAME_MS);
                return 3;
            }
        }
    }
    hr = IDXGIResource_QueryInterface(resource, &IID_ID3D11Texture2D, (void **)&frame);
    if (FAILED(hr)) {
        return fail("the display's picture is no texture", hr);
    }
    ID3D11Texture2D_GetDesc(frame, &td);
    if (td.Format != DXGI_FORMAT_B8G8R8A8_UNORM && td.Format != DXGI_FORMAT_B8G8R8A8_UNORM_SRGB) {
        fprintf(stderr, "screencap: the display's picture has format %u, not 8-bit BGRA\n", (unsigned)td.Format);
        return 3;
    }
    box.left = (UINT)(want.left - od.DesktopCoordinates.left);
    box.top = (UINT)(want.top - od.DesktopCoordinates.top);
    box.right = box.left + (UINT)w;
    box.bottom = box.top + (UINT)h;
    box.front = 0;
    box.back = 1;
    if (box.right > td.Width || box.bottom > td.Height) {
        fprintf(stderr, "screencap: the display's picture is %ux%u, smaller than the display\n", td.Width, td.Height);
        return 3;
    }
    td.Width = (UINT)w;
    td.Height = (UINT)h;
    td.MipLevels = td.ArraySize = 1;
    td.SampleDesc.Count = 1;
    td.SampleDesc.Quality = 0;
    td.Usage = D3D11_USAGE_STAGING;
    td.BindFlags = 0;
    td.CPUAccessFlags = D3D11_CPU_ACCESS_READ;
    td.MiscFlags = 0;
    hr = ID3D11Device_CreateTexture2D(device, &td, NULL, &copy);
    if (FAILED(hr)) {
        return fail("no memory for the copy", hr);
    }
    ID3D11DeviceContext_CopySubresourceRegion(context, (ID3D11Resource *)copy, 0, 0, 0, 0, (ID3D11Resource *)frame, 0, &box);
    hr = ID3D11DeviceContext_Map(context, (ID3D11Resource *)copy, 0, D3D11_MAP_READ, 0, &map);
    if (FAILED(hr)) {
        return fail("the copy cannot be read", hr);
    }
    if (write_bmp(argv[1], map.pData, map.RowPitch, w, h, &colours)) {
        printf("screencap: %dx%d colours=%u\n", w, h, colours);
        rc = 0;
    } else {
        fprintf(stderr, "screencap: cannot write %ls\n", argv[1]);
    }
    ID3D11DeviceContext_Unmap(context, (ID3D11Resource *)copy, 0);
    IDXGIOutputDuplication_ReleaseFrame(dup);
    /* the process ends here: Windows releases the rest */
    return rc;
}
