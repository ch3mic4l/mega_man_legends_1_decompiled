#include "desktop_install.h"
#include "launcher.h"
#include "../sdl/app_identity.h"

#include <SDL3/SDL.h>
#include <algorithm>
#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <filesystem>
#include <fstream>
#include <string>

namespace {
namespace fs = std::filesystem;

bool set_environment(const char *key, const char *value)
{
    if (SDL_SetEnvironmentVariable(SDL_GetEnvironment(), key, value, true))
        return true;
    std::fprintf(stderr, "pc-launcher-demo: setting %s: %s\n", key, SDL_GetError());
    return false;
}

std::string contents(const fs::path &path)
{
    std::ifstream file(path, std::ios::binary);
    return {std::istreambuf_iterator<char>(file), std::istreambuf_iterator<char>()};
}

bool test_entry()
{
    return pc_launcher_should_open(PC_LAUNCHER_AUTO, 0, 0, 0) &&
           !pc_launcher_should_open(PC_LAUNCHER_AUTO, 1, 0, 0) &&
           !pc_launcher_should_open(PC_LAUNCHER_AUTO, 0, 1, 0) &&
           pc_launcher_should_open(PC_LAUNCHER_AUTO, 1, 1, 1) &&
           pc_launcher_should_open(PC_LAUNCHER_FORCE, 1, 1, 0) &&
           !pc_launcher_should_open(PC_LAUNCHER_BYPASS, 0, 0, 1);
}

bool label_is(const PcUserConfig &config, int row, int gamepad, const char *expected)
{
    const char *label = pc_launcher_binding_label(&config, row, gamepad);
    if (std::strcmp(label, expected) == 0)
        return true;
    std::fprintf(stderr, "pc-launcher-demo: binding %d/%d shows \"%s\", expected \"%s\"\n", row, gamepad, label, expected);
    return false;
}

// Rows are PC_PAD_ bit numbers: 1 L3, 3 START, 4 UP, 8 L2, 14 CROSS. An empty slot shows its default input.
bool test_labels()
{
    PcUserConfig config;
    pc_user_config_init(&config);
    if (!label_is(config, 4, 0, "Up") || !label_is(config, 3, 0, "Return") || !label_is(config, 1, 0, "None") ||
        !label_is(config, 14, 1, "a") || !label_is(config, 8, 1, "left_trigger") || !label_is(config, 3, 1, "start"))
        return false;
    std::strcpy(config.keyboard[14], "K");
    if (!label_is(config, 14, 0, "K"))
        return false;
    config.keyboard[14][0] = 0;    // what the row's Reset button does
    return label_is(config, 14, 0, "Z");
}

// The window icon: a blue square with white MML centred (the letters' bounding box).
bool test_icon()
{
    SDL_Surface *icon = pc_app_icon_create();
    if (!icon || icon->w != 128 || icon->h != 128) {
        std::fprintf(stderr, "pc-launcher-demo: icon: %s\n", icon ? "not 128x128" : SDL_GetError());
        SDL_DestroySurface(icon);
        return false;
    }
    int left = icon->w, right = -1, top = icon->h, bottom = -1;
    bool colours = true;
    for (int y = 0; y < icon->h; ++y) {
        for (int x = 0; x < icon->w; ++x) {
            Uint8 r = 0, g = 0, b = 0, a = 0;
            colours = SDL_ReadSurfacePixel(icon, x, y, &r, &g, &b, &a) && a == 255 && colours;
            if (r == 255 && g == 255 && b == 255) {
                left = std::min(left, x), right = std::max(right, x), top = std::min(top, y), bottom = std::max(bottom, y);
            } else if (b <= r || b <= g) {
                colours = false;    // neither white nor blue
            }
        }
    }
    SDL_DestroySurface(icon);
    if (colours && right > left && std::abs(left - (127 - right)) <= 1 && std::abs(top - (127 - bottom)) <= 1 &&
        right - left > 100)
        return true;
    std::fprintf(stderr, "pc-launcher-demo: icon text box %d..%d x %d..%d (colours %d)\n", left, right, top, bottom, colours);
    return false;
}

bool test_identity()
{
    const char *name = SDL_GetAppMetadataProperty(SDL_PROP_APP_METADATA_NAME_STRING);
    const char *id = SDL_GetAppMetadataProperty(SDL_PROP_APP_METADATA_IDENTIFIER_STRING);
    // The reverse-DNS id the desktop entry is named after (pc_desktop_entry), not the display name.
    if (name && id && !std::strcmp(name, "Mega Man Legends") && !std::strcmp(id, "org.mml1.MegaManLegends") &&
        !std::strcmp(id, PC_APP_ID))
        return true;
    std::fprintf(stderr, "pc-launcher-demo: app name \"%s\", id \"%s\"\n", name ? name : "", id ? id : "");
    return false;
}

// A 16x4 synthetic PNG and a corrupt file for the banner (the real banner is only decoded, not compared).
bool write_banners(const fs::path &png, const fs::path &corrupt)
{
    SDL_Surface *surface = SDL_CreateSurface(16, 4, SDL_PIXELFORMAT_RGBA32);
    const bool saved = surface && SDL_FillSurfaceRect(surface, nullptr, SDL_MapSurfaceRGBA(surface, 200, 40, 10, 255)) &&
                       SDL_SavePNG(surface, png.c_str());
    SDL_DestroySurface(surface);
    return saved && std::ofstream(corrupt, std::ios::binary) << "\x89PNG but not an image";
}

bool test_banner_decode(const fs::path &png)
{
    size_t size = 0;
    void *bytes = SDL_LoadFile(png.c_str(), &size);
    SDL_Surface *image = bytes ? pc_launcher_image_decode(bytes, size) : nullptr;
    SDL_free(bytes);
    Uint8 r = 0, g = 0, b = 0, a = 0;
    const bool synthetic = image && image->w == 16 && image->h == 4 && SDL_ReadSurfacePixel(image, 15, 3, &r, &g, &b, &a) &&
                           r == 200 && g == 40 && b == 10 && a == 255;
    SDL_DestroySurface(image);
    static const char junk[] = "neither PNG nor JPEG";
    image = pc_launcher_image_decode(pc_launcher_banner_jpg, pc_launcher_banner_jpg_size);
    const bool embedded = image && image->w > 0 && image->h > 0;
    SDL_DestroySurface(image);
    SDL_Surface *truncated = pc_launcher_image_decode(pc_launcher_banner_jpg, 600);
    SDL_Surface *other = pc_launcher_image_decode(junk, sizeof(junk));
    const bool rejected = !truncated && !other;
    SDL_DestroySurface(truncated);
    SDL_DestroySurface(other);
    if (synthetic && embedded && rejected)
        return true;
    std::fprintf(stderr, "pc-launcher-demo: banner decode synthetic=%d embedded=%d rejected=%d: %s\n", synthetic, embedded,
                 rejected, SDL_GetError());
    return false;
}

// A drawn banner spans the window width at the image's aspect ("banner WxH drawn DWxDH window WW").
bool test_banner_width(const std::string &heading)
{
    int w = 0, h = 0, dw = 0, dh = 0, window = 0;
    if (heading == "text" ||
        (std::sscanf(heading.c_str(), "banner %dx%d drawn %dx%d window %d", &w, &h, &dw, &dh, &window) == 5 && w > 0 &&
         dw == window && std::abs(dh - window * h / w) <= 1))
        return true;
    std::fprintf(stderr, "pc-launcher-demo: banner heading \"%s\" does not span the window width\n", heading.c_str());
    return false;
}

// The app menu button, three clicks a run: an entry of another program is updated, then removed, then added (the desktop
// shortcut with it); with a file in the data directory's place every click fails and says why.
bool test_app_menu(const fs::path &directory)
{
    const auto data = directory / "data", blocked = directory / "blocked";
    const auto entry = data / "applications/" PC_APP_ID ".desktop";
    // the desktop shortcut goes to a desktop folder of the test's own, never the user's
    const auto desktop = directory / "desktop", shortcut = desktop / PC_APP_NAME ".desktop";
    std::error_code ec;
    fs::create_directories(entry.parent_path(), ec);
    fs::create_directories(desktop, ec);
    if (!(std::ofstream(entry) << "[Desktop Entry]\nExec=/elsewhere/pc_game --launcher\n") || !std::ofstream(blocked).put('x'))
        return false;
    const std::string installed = "Installed. Restart the game if the dock still shows the old icon.\n";
    for (const auto &root : {data, blocked}) {
        char err[512]{};
        PcUserConfig config;
        pc_user_config_init(&config);
        if (!set_environment("XDG_DATA_HOME", root.c_str()) || !set_environment("XDG_DESKTOP_DIR", desktop.c_str()) ||
            !set_environment("MML_LAUNCHER_TEST", "app-menu") ||
            !set_environment("MML_LAUNCHER_TEST_APP_MENU", ""))
            return false;
        const int result = pc_launcher_run(&config, nullptr, err, sizeof(err));
        const std::string log = SDL_getenv("MML_LAUNCHER_TEST_APP_MENU");
        const bool expected = root == data
            ? log == "Update app menu and desktop: " + installed +
                         "Remove from app menu and desktop: Removed from the app menu and the desktop.\n" +
                         "Add to app menu and desktop: " + installed && pc_desktop_state() == PC_DESKTOP_THIS &&
                  contents(shortcut).find("\nName=" PC_APP_NAME "\n") != std::string::npos
            : log.rfind("Add to app menu and desktop: Failed: " + blocked.string(), 0) == 0 &&
                  pc_desktop_state() == PC_DESKTOP_ABSENT;
        if (result != PC_LAUNCHER_QUIT || !expected) {
            std::fprintf(stderr, "pc-launcher-demo: app menu result=%d: %s\n%s", result, err, log.c_str());
            return false;
        }
    }
    return true;
}

int run_smoke(const fs::path &directory)
{
    // The launcher looks for an installed desktop entry: never the user's own.
    if (!set_environment("XDG_DATA_HOME", (directory / "data").c_str()))
        return 1;
    const auto disc = directory / "sample##disc.CUE";
    const auto banner_png = directory / "banner.png";
    const auto banner_bad = directory / "banner-corrupt.png";
    if (!write_banners(banner_png, banner_bad) || !test_banner_decode(banner_png))
        return 1;
    const auto bad = directory / "wrong.txt";
    const auto config_path = directory / "settings.ini";
    if (!std::ofstream(disc).put('x') || !std::ofstream(bad) || !test_entry() || !test_labels() || !test_icon())
        return 1;

    struct Case {
        const char *script;
        int result;
        bool fallback = false;
        const char *banner = "";    // "" the embedded banner, else "png" or "corrupt"
        const char *heading = "banner";    // the heading drawn: a banner (any size) or the text
    };
    const Case cases[] = {
        {"all-pages", PC_LAUNCHER_START, true}, {"browse-start", PC_LAUNCHER_START},
        {"keyboard", PC_LAUNCHER_START}, {"gamepad", PC_LAUNCHER_START},
        {"bad-disc", PC_LAUNCHER_QUIT}, {"quit", PC_LAUNCHER_QUIT},
        {"escape", PC_LAUNCHER_QUIT}, {"pending-dialog", PC_LAUNCHER_QUIT},
        {"pending-dialog-quit", PC_LAUNCHER_QUIT},
        {"quit", PC_LAUNCHER_QUIT, false, "png", "banner 16x4"}, {"quit", PC_LAUNCHER_QUIT, false, "corrupt", "text"},
    };
    for (const auto &test : cases) {
        const std::string mode = test.script;
        const bool invalid_disc = mode == "bad-disc";
        const bool needs_picker = mode == "all-pages" || mode == "browse-start";
        const std::string initial_disc = needs_picker ? "" : (invalid_disc ? bad : disc).string();
        const std::string initial = "# settings kept verbatim\n[game]\nscale=999\n[audio]\nvolume=36\n"
                                    "[keyboard]\nstart=Return\n[gamepad]\nstart=south\n"
                                    "[game]\ndisc=" + initial_disc + "\n";
        if (!(std::ofstream(config_path, std::ios::binary) << initial) ||
            !set_environment("MML_LAUNCHER_TEST", test.script) ||
            !set_environment("MML_LAUNCHER_FALLBACK", test.fallback ? "1" : "0") ||
            !set_environment("MML_LAUNCHER_TEST_DISC", disc.c_str()) ||
            !set_environment("MML_LAUNCHER_TEST_EXPECT_BAD", invalid_disc ? "1" : "") ||
            !set_environment("MML_LAUNCHER_TEST_SAW_BAD", "") ||
            !set_environment("MML_LAUNCHER_TEST_DIALOG_RELEASED", "") ||
            !set_environment("MML_LAUNCHER_TEST_HEADING", "") ||
            !set_environment("MML_LAUNCHER_TEST_OVERFLOW", "") ||
            !set_environment("MML_LAUNCHER_TEST_BANNER", !std::strcmp(test.banner, "png") ? banner_png.c_str()
                                                         : !std::strcmp(test.banner, "corrupt") ? banner_bad.c_str() : ""))
            return 1;
        char err[512]{};
        PcUserConfig config;
        if (pc_user_config_load(config_path.c_str(), &config, nullptr, err, sizeof(err)) != 0 || config.scale != 2)
            return 1;
        const int result = pc_launcher_run(&config, config_path.c_str(), err, sizeof(err));
        if (result != test.result ||
            (result == PC_LAUNCHER_QUIT && contents(config_path) != initial) ||
            (invalid_disc && std::strcmp(SDL_getenv("MML_LAUNCHER_TEST_SAW_BAD"), "1")) ||
            (mode == "pending-dialog" && std::strcmp(SDL_getenv("MML_LAUNCHER_TEST_DIALOG_RELEASED"), "1"))) {
            std::fprintf(stderr, "pc-launcher-demo: %s result=%d: %s\n", test.script, result, err);
            return 1;
        }
        const std::string heading = SDL_getenv("MML_LAUNCHER_TEST_HEADING");
        if (heading.rfind(test.heading, 0) != 0) {
            std::fprintf(stderr, "pc-launcher-demo: %s banner=%s drew heading \"%s\"\n", test.script, test.banner, heading.c_str());
            return 1;
        }
        if (!test_banner_width(heading))
            return 1;
        // The default 800x660 window shows every page under the full-width banner without scrolling.
        const char *overflow = SDL_getenv("MML_LAUNCHER_TEST_OVERFLOW");
        if (mode == "all-pages" && (!overflow || std::strcmp(overflow, "0"))) {
            std::fprintf(stderr, "pc-launcher-demo: a page overflows the default window by %s px\n", overflow ? overflow : "?");
            return 1;
        }
        if (!test_identity())
            return 1;
        if (mode == "all-pages") {
            // Reset all cleared the saved START bindings (Return, south): their buttons show the defaults.
            if (!label_is(config, 0, 0, "K") || !label_is(config, 3, 0, "Return") || !label_is(config, 3, 1, "start"))
                return 1;
            const std::string bytes = contents(config_path);
            PcUserConfig saved;
            if (pc_user_config_load(config_path.c_str(), &saved, nullptr, err, sizeof(err)) != 0 ||
                saved.disc != disc || saved.recent[0] != disc || saved.scale != 3 || !saved.fullscreen ||
                saved.filter != PC_USER_FILTER_LINEAR || saved.fit != PC_USER_FIT_INTEGER || saved.monitor != 1 ||
                saved.audio_latency != 20 || saved.volume != 37 || !saved.mute ||
                std::strcmp(saved.keyboard[0], "K") || std::strcmp(saved.gamepad[0], SDL_GetGamepadStringForButton(SDL_GAMEPAD_BUTTON_NORTH)) ||
                saved.keyboard[3][0] || saved.gamepad[3][0] || !saved.card2 ||
                saved.card1 != directory / "first.mcd" || saved.card2_path != directory / "second.mcd" ||
                std::strcmp(saved.renderer, "software") || !saved.skip ||
                bytes.find("# settings kept verbatim\n") != 0 ||
                pc_user_config_save(config_path.c_str(), &saved, err, sizeof(err)) != 0 || contents(config_path) != bytes) {
                std::fprintf(stderr, "pc-launcher-demo: pages round trip failed: %s\n%s\n", err, bytes.c_str());
                return 1;
            }
        }
    }
    if (!test_app_menu(directory))
        return 1;
    std::puts("pc-launcher-demo: PASS (app menu, pages, config, disc gating, picker, entry, capture, binding labels, icon, app name, banner, keyboard, gamepad and Quit)");
    return 0;
}

int test_launcher()
{
    if (!set_environment("SDL_VIDEODRIVER", "dummy") ||
        !set_environment("SDL_RENDER_DRIVER", "software") ||
        // Allow background events because the dummy driver has no focused window for the virtual gamepad.
        !set_environment(SDL_HINT_JOYSTICK_ALLOW_BACKGROUND_EVENTS, "1") ||
        !set_environment("SDL_FILE_DIALOG_DRIVER", "unavailable") ||
        !set_environment("MML_LAUNCHER_SCREENSHOT", ""))
        return 1;
    std::error_code ec;
    const auto base = fs::temp_directory_path(ec);
    if (ec) {
        std::fprintf(stderr, "pc-launcher-demo: cannot find temporary directory: %s\n", ec.message().c_str());
        return 1;
    }
    std::string pattern = (base / "launcher-XXXXXX").string();
    if (!mkdtemp(pattern.data())) {
        std::perror("pc-launcher-demo: mkdtemp");
        return 1;
    }
    const int result = run_smoke(pattern);
    fs::remove_all(pattern, ec);
    if (ec) {
        std::fprintf(stderr, "pc-launcher-demo: cannot remove fixture: %s\n", ec.message().c_str());
        return 1;
    }
    return result;
}
} // namespace

int main(int argc, char **argv)
{
    if (argc == 2 && std::strcmp(argv[1], "--test") == 0)
        return test_launcher();
    if (argc == 3 && std::strcmp(argv[1], "--screenshot") == 0) {
        if (!set_environment("SDL_RENDER_DRIVER", "software") ||
            !set_environment("MML_LAUNCHER_SCREENSHOT", argv[2]))
            return 1;
    } else if (argc != 1) {
        std::fprintf(stderr, "usage: %s [--test | --screenshot FILE.bmp]\n", argv[0]);
        return 2;
    }

    PcUserConfig config;
    pc_user_config_init(&config);
    char err[256];
    const int result = pc_launcher_run(&config, nullptr, err, sizeof(err));
    if (result < 0) {
        std::fprintf(stderr, "pc-launcher-demo: %s\n", err);
        return 1;
    }
    std::printf("pc-launcher-demo: %s (disc=%s, scale=%d, fullscreen=%d)\n",
                result == PC_LAUNCHER_START ? "Start" : "Quit", config.disc, config.scale, config.fullscreen);
    return 0;
}
