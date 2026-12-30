#include "desktop_install.h"
#include "launcher.h"
#include "../features/settings/settings_open.h"
#include "../features/options/bindings_launcher.h"
#include "../sdl/app_identity.h"
#include "imgui.h"

#include <SDL3/SDL.h>
#include <algorithm>
#include <cerrno>
#include <csignal>
#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <filesystem>
#include <fstream>
#include <string>
#include <sys/stat.h>
#include <vector>

// Windows' part of the settings file, as old_path.h declares it there (configure_pc.py compiles this program's user_config.c with
// PC_OLD_PATH_TEST). Its real pc_old_page() calls the system, which may leave any errno behind: this one leaves `left_errno`.
extern "C" {
#define PC_OLD_PATH_TEST
#include "../game/old_path.h"
static int left_errno = -1; // -1: errno stays as it was
static int old_page_calls;
static unsigned old_page = PC_PAGE_NONE;

unsigned pc_old_page(void)
{
    old_page_calls++;
    if (left_errno >= 0)
        errno = left_errno;
    return old_page;
}
int pc_old_name(unsigned, const char *, char *, size_t) { return -1; }
PcPathThere pc_path_there(const char *) { return PC_PATH_UNKNOWN; }
}

// Only the demo links this observer. A successful click on the centre does not prove the whole button fits.
struct ButtonRect {
    std::string label;
    ImVec2 min, max, window;
    float text_width, font;
    int frame;
};
static std::vector<ButtonRect> footer;

void pc_launcher_test_button(const char *label)
{
    if (SDL_getenv("MML_LAUNCHER_PREVIEW_MIN"))
        footer.push_back({label, ImGui::GetItemRectMin(), ImGui::GetItemRectMax(), ImGui::GetIO().DisplaySize,
                          ImGui::CalcTextSize(label).x, ImGui::GetFontSize(), ImGui::GetFrameCount()});
}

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

// Rows are PC_PAD_ bit numbers: 0 SELECT, 1 L3, 3 START, 4 UP, 8 L2, 12 TRIANGLE, 13 CIRCLE, 14 CROSS.
bool label_is(PcUserConfig &config, int row, int gamepad, const char *expected)
{
    pc_bindings_open(&config);
    const char *label = pc_bindings_shown(row, gamepad);
    if (std::strcmp(label, expected) == 0)
        return true;
    std::fprintf(stderr, "pc-launcher-demo: binding %d/%d shows \"%s\", expected \"%s\"\n", row, gamepad, label, expected);
    return false;
}

// A button without a line shows its default input, or what is left of it when another button's line takes that input.
bool test_labels()
{
    PcUserConfig config;
    pc_user_config_init(&config);
    if (!label_is(config, 4, 0, "Up") || !label_is(config, 3, 0, "Return, Keypad Enter") || !label_is(config, 1, 0, "None") ||
        !label_is(config, 14, 1, "a") || !label_is(config, 8, 1, "left_trigger") || !label_is(config, 3, 1, "start"))
        return false;
    std::strcpy(config.keyboard[14], "X");
    if (!label_is(config, 14, 0, "X") || !label_is(config, 13, 0, "Z"))
        return false;
    return pc_bindings_put_back(14, 0) == 0 && label_is(config, 14, 0, "Z") && label_is(config, 13, 0, "X");
}

// A player who has not chosen a scheme sees 2.0's keys; the one who chose 1.0 sees 1.0's.
bool test_player_labels()
{
    PcUserConfig config;
    pc_user_config_init(&config);
    pc_option_player_start(1);
    bool ok = label_is(config, 4, 0, "W") && label_is(config, 14, 0, "Space") && label_is(config, 13, 0, "Left Shift") &&
              label_is(config, 15, 0, "F") && label_is(config, 14, 1, "a");
    config.options[PC_OPT_SCHEME] = 0;
    ok = ok && label_is(config, 4, 0, "Up") && label_is(config, 14, 0, "Z");
    pc_option_player_start(0);
    return ok;
}

// The Controls page as the window drew it for a settings file: "message=TEXT", then "keyboard.BUTTON=TEXT" and
// "gamepad.BUTTON=TEXT" (tests/test_pc_bindings.py compares them with the inputs that press each button).
const char *drawn_bindings()
{
    const char *drawn = SDL_getenv("MML_LAUNCHER_TEST_BINDINGS");
    return drawn ? drawn : "";
}

int print_bindings(int count, char **files)
{
    if (!set_environment("SDL_VIDEODRIVER", "dummy") || !set_environment("SDL_RENDER_DRIVER", "software") ||
        !set_environment("MML_LAUNCHER_TEST", "bindings") || !set_environment("MML_LAUNCHER_SCREENSHOT", ""))
        return 1;
    pc_option_player_start(1);  // the launcher is a player's start
    for (int i = 0; i < count; i++) {
        PcUserConfig config;
        char err[512]{};
        if (!set_environment("MML_LAUNCHER_TEST_BINDINGS", ""))
            return 1;
        if (pc_user_config_load(files[i], &config, nullptr, err, sizeof(err)) != 0 ||
            pc_launcher_run(&config, files[i], 3, err, sizeof(err)) != PC_LAUNCHER_QUIT || !*drawn_bindings()) {
            std::fprintf(stderr, "pc-launcher-demo: %s: no Controls page: %s\n", files[i], err);
            return 1;
        }
        std::printf("FILE %s\n%s", files[i], drawn_bindings());
    }
    return 0;
}

// A change on the Controls page made with the mouse and a key press, and the lines it leaves in the settings file.
bool test_changes(const fs::path &directory, const fs::path &disc)
{
    struct Change {
        const char *script, *before, *after;    // the bindings of the settings file
        std::vector<const char *> drawn;        // lines of the page at the end
    };
    const Change changes[] = {
        // SELECT gets Circle's key and Triangle's gamepad button: both change places, and the bad line stays
        {"swap", "[keyboard]\ncircle=K\nl3=nothing-like-it\n", "[keyboard]\ncircle=Right Shift\nl3=nothing-like-it\nselect=K\n"
         "[gamepad]\nselect=y\ntriangle=back\n",
         {"message=Triangle had this input and now has: back.", "keyboard.select=K", "keyboard.circle=Right Shift",
          "gamepad.select=y", "gamepad.triangle=back", "keyboard.l3=None"}},
        {"swap-reset", "[keyboard]\ncircle=K\n", "[keyboard]\ncircle=K\n",
         {"message=Circle had this input and now has: K.", "keyboard.select=Right Shift", "keyboard.circle=K"}},
        {"refused", "[keyboard]\nselect=J\ncross=X\n", "[keyboard]\nselect=J\ncross=X\n",
         {"message=This key turns full screen on and off.", "keyboard.select=J", "keyboard.cross=X", "keyboard.circle=Z"}},
    };
    const auto path = directory / "changes.ini", wanted_path = directory / "wanted.ini";
    for (const auto &change : changes) {
        PcUserConfig config, saved, wanted;
        char err[512]{};
        if (!(std::ofstream(path, std::ios::binary | std::ios::trunc) << "[game]\ndisc=" << disc.string() << "\n" << change.before) ||
            !(std::ofstream(wanted_path, std::ios::binary | std::ios::trunc) << change.after)) {
            std::fprintf(stderr, "pc-launcher-demo: %s: cannot write the settings files\n", change.script);
            return false;
        }
        // a statement of its own: the files above are closed only at the end of theirs
        if (!set_environment("MML_LAUNCHER_TEST", change.script) ||
            pc_user_config_load(path.c_str(), &config, nullptr, err, sizeof(err)) != 0 ||
            pc_launcher_run(&config, path.c_str(), 3, err, sizeof(err)) != PC_LAUNCHER_START ||
            pc_user_config_load(path.c_str(), &saved, nullptr, err, sizeof(err)) != 0 ||
            pc_user_config_load(wanted_path.c_str(), &wanted, nullptr, err, sizeof(err)) != 0) {
            std::fprintf(stderr, "pc-launcher-demo: %s: %s\n", change.script, err);
            return false;
        }
        const std::string drawn = std::string("\n") + drawn_bindings();
        bool ok = std::memcmp(saved.keyboard, wanted.keyboard, sizeof(saved.keyboard)) == 0 &&
                  std::memcmp(saved.gamepad, wanted.gamepad, sizeof(saved.gamepad)) == 0;
        for (const char *line : change.drawn)
            ok = ok && drawn.find("\n" + std::string(line) + "\n") != std::string::npos;
        if (!ok) {
            std::fprintf(stderr, "pc-launcher-demo: %s left\n%sand drew%s", change.script, contents(path).c_str(), drawn.c_str());
            return false;
        }
    }
    return true;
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

// The desktop icon: a cyan rounded square, transparent outside the corners (from 32 pixels; a 16-pixel corner is
// partly covered), with white MML1 centred across 78% of the width; every pixel cyan, white or a blend of the two.
bool test_desktop_icon()
{
    for (int size : {16, 48, 256}) {
        SDL_Surface *icon = pc_desktop_icon_create_size(size);
        if (!icon || icon->w != size || icon->h != size) {
            std::fprintf(stderr, "pc-launcher-demo: desktop icon %d: %s\n", size, icon ? "wrong size" : SDL_GetError());
            SDL_DestroySurface(icon);
            return false;
        }
        int left = size, right = -1, top = size, bottom = -1;
        bool colours = true;
        for (int y = 0; y < size; ++y) {
            for (int x = 0; x < size; ++x) {
                Uint8 r = 0, g = 0, b = 0, a = 0;
                colours = SDL_ReadSurfacePixel(icon, x, y, &r, &g, &b, &a) && b == 255 && g >= 0xE5 && colours;
                if (r >= 128 && a == 255)    // mostly white: the text
                    left = std::min(left, x), right = std::max(right, x), top = std::min(top, y), bottom = std::max(bottom, y);
            }
        }
        Uint8 r = 0, g = 0, b = 0, corner = 255, edge = 0;
        SDL_ReadSurfacePixel(icon, 0, 0, &r, &g, &b, &corner);
        SDL_ReadSurfacePixel(icon, size / 2, 0, &r, &g, &b, &edge);
        const bool edge_cyan = r == 0 && g == 0xE5 && b == 0xFF && edge == 255;
        SDL_DestroySurface(icon);
        const double width = right - left + 1;
        if (size >= 48 && !(std::abs(left - (size - 1 - right)) <= 1 && std::abs(top - (size - 1 - bottom)) <= 1 &&
                            width >= 0.74 * size && width <= 0.82 * size))
            colours = false;
        if (!colours || corner > (size >= 32 ? 0 : 254) || !edge_cyan || right < left) {
            std::fprintf(stderr, "pc-launcher-demo: desktop icon %d: text box %d..%d x %d..%d, corner alpha %d, edge %d\n",
                         size, left, right, top, bottom, corner, edge_cyan);
            return false;
        }
    }
    return true;
}

bool write_script(const fs::path &path, const std::string &text)
{
    if (!(std::ofstream(path, std::ios::binary | std::ios::trunc) << text))
        return false;
    return chmod(path.c_str(), 0755) == 0;
}

// Files' icon on the program file (pc_desktop_file_icon_at) with stand-in gio programs (shell builtins only: PATH holds
// just their folder) on PATH: one that keeps the
// attribute like GVfs and logs its arguments, one that always fails, none. The 256-pixel icon is written (and a stale
// one replaced), gio set runs only while gio info does not report the URI yet, and a failing or missing gio changes
// nothing else. pc_desktop_file_icon itself does nothing under MML_LAUNCHER_TEST.
bool test_file_icon(const fs::path &smoke_directory)
{
    // its own folder: the smoke's file browser cases list smoke_directory
    const auto directory = smoke_directory / "file-icon";
    const auto root = directory / "icon-data", program = directory / "my games/Mega Man Legends";
    const auto good = directory / "gio-good", failing = directory / "gio-failing", none = directory / "gio-none";
    const auto log = directory / "gio.log", state = directory / "gio.state";
    const auto icon = root / "icons/hicolor/256x256/apps/" PC_APP_ID ".png";
    const auto small = root / "icons/hicolor/48x48/apps/" PC_APP_ID ".png";
    const char *saved_path = SDL_getenv("PATH");
    const std::string old_path = saved_path ? saved_path : "";
    std::error_code ec;
    for (const auto &folder : {good, failing, none, program.parent_path()})
        fs::create_directories(folder, ec);
    const std::string quoted_log = "'" + log.string() + "'", quoted_state = "'" + state.string() + "'";
    if (!std::ofstream(program).put('x') ||
        !write_script(good / "gio", "#!/bin/sh\necho \"$*\" >> " + quoted_log + "\ncase \"$1\" in\n"
                      "info) if [ -f " + quoted_state + " ]; then IFS= read -r v < " + quoted_state +
                      " || true; printf '  metadata::custom-icon: %s\\n' \"$v\"; fi;;\n"
                      "set) printf %s \"$4\" > " + quoted_state + ";;\nesac\nexit 0\n") ||
        !write_script(failing / "gio", "#!/bin/sh\necho \"fail $*\" >> " + quoted_log + "\nexit 1\n"))
        return false;
    const std::string info = "info -a metadata::custom-icon " + program.string() + "\n";
    const auto step = [&](const fs::path &tools, int expected, const std::string &log_after, const char *what) {
        if (!set_environment("PATH", tools.c_str()))
            return false;
        const int result = pc_desktop_file_icon_at(root.c_str(), program.c_str());
        const std::string png = contents(icon);
        const bool ok = result == expected && contents(log) == log_after && png.compare(1, 3, "PNG") == 0 &&
                        !fs::exists(small, ec) && contents(program) == "x";
        if (!ok)
            std::fprintf(stderr, "pc-launcher-demo: file icon (%s): result %d, log:\n%s", what, result, contents(log).c_str());
        return ok;
    };
    const std::string uri_end = "/icon-data/icons/hicolor/256x256/apps/" PC_APP_ID ".png";
    if (!set_environment("PATH", good.c_str()))
        return false;
    const int first = pc_desktop_file_icon_at(root.c_str(), program.c_str());
    const std::string uri = contents(state);
    std::string expected_log = info + "set " + program.string() + " metadata::custom-icon " + uri + "\n";
    bool ok = first == 1 && uri.rfind("file://", 0) == 0 && uri.size() > uri_end.size() &&
              uri.compare(uri.size() - uri_end.size(), uri_end.size(), uri_end) == 0 && contents(log) == expected_log &&
              contents(icon).compare(1, 3, "PNG") == 0 && !fs::exists(small, ec);
    if (!ok)
        std::fprintf(stderr, "pc-launcher-demo: file icon (first): result %d, stored \"%s\", log:\n%s", first, uri.c_str(),
                     contents(log).c_str());
    const std::string fresh = contents(icon);
    ok = ok && step(good, 0, expected_log += info, "already set");
    if (ok) {
        std::ofstream stale(icon, std::ios::binary | std::ios::trunc);
        ok = static_cast<bool>(stale.write("\x89PNG old", 8));
    }
    ok = ok && step(good, 0, expected_log += info, "stale icon") && contents(icon) == fresh;
    ok = ok && fs::remove(state, ec) && step(failing, 1, expected_log += "fail " + info + "fail set " + program.string() +
                                                          " metadata::custom-icon " + uri + "\n", "failing gio");
    ok = ok && step(none, 0, expected_log, "no gio") && contents(icon) == fresh;
    // A gio that stalls in info, or in set (it records its pid, then blocks opening a FIFO nobody writes): the call
    // returns soon after the deadline, with the stalled gio killed and reaped (its pid gone, not a zombie).
    const auto stall_info = directory / "gio-stall-info", stall_set = directory / "gio-stall-set";
    const auto fifo = directory / "gio.fifo", pid_file = directory / "gio.pid";
    for (const auto &folder : {stall_info, stall_set})
        fs::create_directories(folder, ec);
    fs::remove(fifo, ec);
    const std::string quoted_fifo = "'" + fifo.string() + "'", quoted_pid = "'" + pid_file.string() + "'";
    const std::string stall = "echo $$ > " + quoted_pid + "; read -r v < " + quoted_fifo;
    ok = ok && mkfifo(fifo.c_str(), 0600) == 0 &&
         write_script(stall_info / "gio", "#!/bin/sh\ncase \"$1\" in\ninfo) " + stall + ";;\nesac\nexit 0\n") &&
         write_script(stall_set / "gio", "#!/bin/sh\ncase \"$1\" in\nset) " + stall + ";;\nesac\nexit 0\n");
    const auto stalled = [&](const fs::path &tools, int expected, const char *what, bool start_path) {
        fs::remove(pid_file, ec);
        if (!set_environment("PATH", tools.c_str()))
            return false;
        const Uint64 start = SDL_GetTicks();
        const int result = start_path ? expected : pc_desktop_file_icon_at(root.c_str(), program.c_str());
        if (start_path)
            pc_desktop_file_icon();
        const Uint64 elapsed = SDL_GetTicks() - start;
        std::ifstream pid_in(pid_file);
        long pid = 0;
        const bool have_pid = static_cast<bool>(pid_in >> pid) && pid > 0;
        const bool gone = have_pid && kill(static_cast<pid_t>(pid), 0) != 0 && errno == ESRCH;
        const bool fine = result == expected && elapsed < PC_DESKTOP_GIO_DEADLINE_MS + 1500 && gone && contents(program) == "x";
        if (!fine)
            std::fprintf(stderr, "pc-launcher-demo: file icon (%s): result %d, %llu ms, pid %ld %s\n", what, result,
                         static_cast<unsigned long long>(elapsed), pid, gone ? "reaped" : "still there or never ran");
        return fine;
    };
    ok = ok && stalled(stall_info, 0, "gio info stalls", false) && stalled(stall_set, 1, "gio set stalls", false);
    if (ok) {
        // The launcher start path itself (pc_desktop_file_icon, as pc_main.c calls it before pc_launcher_run), made to
        // run here: an interactive-looking session, its data directory inside the test folder.
        const char *keys[] = {"MML_LAUNCHER_TEST", "SDL_VIDEO_DRIVER", "DISPLAY", "XDG_DATA_HOME"};
        std::string saved[4];
        bool had[4];
        for (int i = 0; i < 4; i++) {
            const char *value = SDL_getenv(keys[i]);
            had[i] = value != nullptr;
            saved[i] = value ? value : "";
        }
        const auto start_data = directory / "start-data";
        ok = SDL_UnsetEnvironmentVariable(SDL_GetEnvironment(), "MML_LAUNCHER_TEST") &&
             set_environment("SDL_VIDEO_DRIVER", "x11") && set_environment("DISPLAY", had[2] ? saved[2].c_str() : ":0") &&
             set_environment("XDG_DATA_HOME", start_data.c_str()) &&
             stalled(stall_info, 0, "launcher start, gio info stalls", true) &&
             fs::exists(start_data / "icons/hicolor/256x256/apps/" PC_APP_ID ".png", ec);
        for (int i = 0; i < 4; i++)
            ok = (had[i] ? set_environment(keys[i], saved[i].c_str())
                         : SDL_UnsetEnvironmentVariable(SDL_GetEnvironment(), keys[i])) && ok;
    }
    const auto other = directory / "icon-data-other";
    ok = ok && set_environment("PATH", good.c_str()) && set_environment("MML_LAUNCHER_TEST", "quit") &&
         set_environment("XDG_DATA_HOME", other.c_str());
    if (ok) {
        pc_desktop_file_icon();
        ok = !fs::exists(other, ec) && contents(log) == expected_log;
        if (!ok)
            std::fprintf(stderr, "pc-launcher-demo: file icon ran under MML_LAUNCHER_TEST\n");
    }
    return set_environment("PATH", old_path.c_str()) &&
           set_environment("XDG_DATA_HOME", (smoke_directory / "data").c_str()) && ok;
}

bool test_identity()
{
    const char *name = SDL_GetAppMetadataProperty(SDL_PROP_APP_METADATA_NAME_STRING);
    const char *id = SDL_GetAppMetadataProperty(SDL_PROP_APP_METADATA_IDENTIFIER_STRING);
    // The reverse-DNS id the desktop entry is named after (pc_desktop_entry), not the display name.
    if (name && id && !std::strcmp(name, "Mega Man Legends 2.0") && !std::strcmp(id, "org.mml1.MegaManLegends20") &&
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

// A new Windows player: no settings folder and no file. Browse, the disc, Start: the file is written and the game starts, whatever
// errno the system's calls leave behind (m7-inierr20a: "cannot open config ...: No error" kept such players out).
bool test_first_start(const fs::path &directory, const fs::path &disc)
{
    const fs::path before = fs::current_path();
    bool ok = true;
    if (!set_environment("MML_LAUNCHER_TEST", "browse-start") || !set_environment("MML_LAUNCHER_FALLBACK", "0") ||
        !set_environment("MML_LAUNCHER_TEST_DISC", disc.c_str()) || !set_environment("MML_LAUNCHER_TEST_WINDOWS", "") ||
        !set_environment("MML_LAUNCHER_TEST_BANNER", ""))
        return false;
    fs::current_path(directory); // without a settings folder the launcher browses from here
    old_page = 1252;
    for (const int left : {-1, 0, EACCES, EEXIST, ENOENT}) {
        const fs::path root = directory / ("first-start" + std::to_string(left));
        const fs::path file = root / "mml-pc/config-2.0.ini";
        PcUserConfig config, saved;
        char err[512]{};
        int result = -1;
        bool written = false;
        ok = ok && set_environment("MML_LAUNCHER_TEST_SAVE_ERROR", "");
        if (!fs::exists(root) && pc_user_config_load(file.c_str(), &config, nullptr, err, sizeof(err)) == 0 && !fs::exists(root)) {
            old_page_calls = 0;
            left_errno = left;
            result = pc_launcher_run(&config, file.c_str(), 3, err, sizeof(err));
            left_errno = -1;
            written = old_page_calls > 0 && fs::is_regular_file(file) &&
                      std::distance(fs::directory_iterator(file.parent_path()), fs::directory_iterator()) == 1 &&
                      pc_user_config_load(file.c_str(), &saved, nullptr, err, sizeof(err)) == 0 && saved.disc == disc &&
                      saved.recent[0] == disc;
        }
        fs::remove_all(root); // the file browser lists folders first: old ones would push the disc out of its view
        if (result == PC_LAUNCHER_START && written)
            continue;
        const char *shown = SDL_getenv("MML_LAUNCHER_TEST_SAVE_ERROR");
        std::fprintf(stderr, "pc-launcher-demo: first Start, errno %d left behind: result=%d, file %s, shown \"%s\" %s\n", left, result,
                     written ? "written" : "not written", shown ? shown : "", err);
        ok = false;
    }
    old_page = PC_PAGE_NONE;
    fs::current_path(before);
    return ok;
}

bool test_refusal_footer(const fs::path &directory)
{
    const auto unknown = directory / "unknown.cue";
    const auto missing_bin = directory / "missing-bin.cue";
    const auto wrapped = directory / "wrapped.cue";
    // A name with several long words wraps onto more lines than one long word.
    const char *track = "\" BINARY\nTRACK 01 MODE2/2352\nINDEX 01 00:00:00\n";
    if (!(std::ofstream(unknown) << "UNKNOWN command with a long line to show in the refusal\n" << std::flush) ||
        !(std::ofstream(missing_bin) << "FILE \"" << std::string(60, 'W') << ".bin" << track << std::flush) ||
        !(std::ofstream(wrapped) << "FILE \"0123456789abcde 0123456789abcde 0123456789abcde.bin" << track << std::flush) ||
        !set_environment("MML_LAUNCHER_TEST", "bad-disc") || !set_environment("MML_LAUNCHER_PREVIEW_MIN", "1"))
        return false;
    bool ok = true;
    for (int scale : {1, 2}) {
        if (scale == 2 && !set_environment("MML_LAUNCHER_PREVIEW_DOUBLE", "1"))
            return false;
        for (const auto &path : {directory / "missing.cue", unknown, missing_bin, wrapped}) {
            PcUserConfig config;
            pc_user_config_init(&config);
            if (SDL_strlcpy(config.disc, path.c_str(), sizeof(config.disc)) >= sizeof(config.disc))
                return false;
            char err[512]{};
            footer.clear();
            const int result = pc_launcher_run(&config, nullptr, 0, err, sizeof(err));
            bool fits = result == PC_LAUNCHER_QUIT && !footer.empty() && footer.size() % 3 == 0;
            const char *labels[] = {"Browse", "Start", "Quit"};
            for (size_t i = 0; fits && i < footer.size(); ++i) {
                const auto &b = footer[i];
                fits = b.window.x == 560 && b.window.y == 390 && b.font == 17 * scale && b.label == labels[i % 3] &&
                       b.min.x >= 0 && b.min.y >= 0 && b.max.x <= b.window.x && b.max.y <= b.window.y &&
                       b.max.x - b.min.x >= b.text_width && b.max.y - b.min.y >= b.font &&
                       b.frame == static_cast<int>(i / 3 + 1) &&
                       (i % 3 == 0 || (footer[i - 1].min.y == b.min.y && footer[i - 1].max.x <= b.min.x));
            }
            std::fprintf(stderr, "pc-launcher-demo: %s 560x390 x%d %zu buttons %s %s\n", path.filename().c_str(), scale,
                         footer.size(), fits ? "fit" : "do not fit", err);
            for (size_t i = 0; i < std::min<size_t>(3, footer.size()); ++i) {
                const auto &b = footer[i];
                std::fprintf(stderr, "  %s (%.0f,%.0f)-(%.0f,%.0f)\n", b.label.c_str(), b.min.x, b.min.y, b.max.x, b.max.y);
            }
            ok = ok && fits;
        }
    }
    return SDL_UnsetEnvironmentVariable(SDL_GetEnvironment(), "MML_LAUNCHER_PREVIEW_MIN") &&
           SDL_UnsetEnvironmentVariable(SDL_GetEnvironment(), "MML_LAUNCHER_PREVIEW_DOUBLE") && ok;
}

int run_smoke(const fs::path &directory)
{
    // Icons go to a data directory of the test's own, never the user's.
    if (!set_environment("XDG_DATA_HOME", (directory / "data").c_str()))
        return 1;
    const auto disc = directory / "sample##disc.CUE";
    const auto banner_png = directory / "banner.png";
    const auto banner_bad = directory / "banner-corrupt.png";
    if (!write_banners(banner_png, banner_bad) || !test_banner_decode(banner_png))
        return 1;
    const auto bad = directory / "wrong.txt";
    const auto config_path = directory / "settings.ini";
    // Two PBPs in a folder of their own, so that the file browser of the other cases still finds the CUE first.
    const auto pbp_directory = directory / "data/pbp";
    const auto pbp = pbp_directory / "sample.PBP", encrypted = directory / "data/encrypted.pbp";
    fs::create_directories(pbp_directory);
    std::string header("\0PBP\0\0\1\0", 8);
    for (int i = 0; i < 8; ++i)
        header.append("\x28\0\0\0", 4);
    header.append("\0PGD", 4).append(8, '\0');
    if (!std::ofstream(pbp).put('x') || !(std::ofstream(encrypted, std::ios::binary) << header))
        return 1;
    if (!std::ofstream(disc).put('x') || !std::ofstream(bad) || !test_entry() || !test_labels() || !test_player_labels() || !test_icon() ||
        !test_desktop_icon() || !test_file_icon(directory))
        return 1;

    struct Case {
        const char *script;
        int result;
        bool fallback = false;
        const char *banner = "";    // "" the embedded banner, else "png" or "corrupt"
        const char *heading = "banner";    // the heading drawn: a banner (any size) or the text
        const char *card1 = nullptr;    // a drive without a folder, as Windows settings can hold
        unsigned used = 3;    // the cards taken from the settings
        bool encrypted = false;    // the refused disc is an encrypted PBP, not an empty file
    };
    const Case cases[] = {
        {"all-pages", PC_LAUNCHER_START, true}, {"browse-start", PC_LAUNCHER_START},
        {"keyboard", PC_LAUNCHER_START}, {"gamepad", PC_LAUNCHER_START},
        {"bad-disc", PC_LAUNCHER_QUIT}, {"bad-disc", PC_LAUNCHER_QUIT, false, "", "banner", nullptr, 3, true}, {"quit", PC_LAUNCHER_QUIT},
        {"escape", PC_LAUNCHER_QUIT}, {"pending-dialog", PC_LAUNCHER_QUIT},
        {"pending-dialog-quit", PC_LAUNCHER_QUIT},
        {"quit", PC_LAUNCHER_QUIT, false, "png", "banner 16x4"}, {"quit", PC_LAUNCHER_QUIT, false, "corrupt", "text"},
        // Start stays off until the card is repaired; a card the run does not use blocks nothing.
        {"repair-card", PC_LAUNCHER_START, false, "", "banner", "D:my.mcd"},
        {"start", PC_LAUNCHER_START, false, "", "banner", "D:my.mcd", 2},
    };
    for (const auto &test : cases) {
        const std::string mode = test.script;
        const bool invalid_disc = mode == "bad-disc";
        const bool needs_picker = mode == "all-pages" || mode == "browse-start";
        const std::string initial_disc = needs_picker ? "" : (test.encrypted ? encrypted : invalid_disc ? bad : disc).string();
        const std::string initial = "# settings kept verbatim\n[game]\nscale=999\n[audio]\nvolume=36\n"
                                    "[keyboard]\nstart=Return\n[gamepad]\nstart=south\n"
                                    "[game]\ndisc=" + initial_disc + "\n";
        if (!(std::ofstream(config_path, std::ios::binary) << initial) ||
            !set_environment("MML_LAUNCHER_TEST", test.script) ||
            !set_environment("MML_LAUNCHER_FALLBACK", test.fallback ? "1" : "0") ||
            !set_environment("MML_LAUNCHER_TEST_DISC", disc.c_str()) ||
            !set_environment("MML_LAUNCHER_TEST_EXPECT_BAD",
                             test.encrypted ? "PBP: This game cannot read encrypted PBP files. Use a CHD or CUE instead."
                             : invalid_disc ? "Empty file." : "") ||
            !set_environment("MML_LAUNCHER_TEST_SAW_BAD", "") ||
            !set_environment("MML_LAUNCHER_TEST_WINDOWS", test.card1 ? "1" : "") ||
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
        if (test.card1)
            std::strcpy(config.card1, test.card1);
        const int result = pc_launcher_run(&config, config_path.c_str(), test.used, err, sizeof(err));
        if (result != test.result ||
            (result == PC_LAUNCHER_QUIT && contents(config_path) != initial) ||
            (test.card1 && config.card1 != (mode == "repair-card" ? (directory / "first.mcd").string() : test.card1)) ||
            ((invalid_disc || mode == "repair-card") && std::strcmp(SDL_getenv("MML_LAUNCHER_TEST_SAW_BAD"), "1")) ||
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
            if (!label_is(config, 0, 0, "K") || !label_is(config, 3, 0, "Return, Keypad Enter") || !label_is(config, 3, 1, "start"))
                return 1;
            const std::string bytes = contents(config_path);
            PcUserConfig saved;
            if (pc_user_config_load(config_path.c_str(), &saved, nullptr, err, sizeof(err)) != 0 ||
                saved.disc != disc || saved.recent[0] != disc || saved.scale != 3 || !saved.fullscreen ||
                saved.filter != PC_USER_FILTER_LINEAR || saved.fit != PC_USER_FIT_INTEGER || saved.monitor != 1 ||
                saved.audio_latency != 20 || saved.volume != 37 || !saved.mute ||
                std::strcmp(saved.keyboard[0], "K") || std::strcmp(saved.gamepad[0], SDL_GetGamepadStringForButton(SDL_GAMEPAD_BUTTON_NORTH)) ||
                std::strcmp(saved.gamepad[12], "back") ||    // SELECT took Triangle's button, and Triangle got SELECT's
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
    if (!test_changes(directory, disc) || !test_first_start(pbp_directory, pbp))
        return 1;
    if (!test_refusal_footer(directory))
        return 1;
    std::puts("pc-launcher-demo: PASS (pages, config, first Start, disc and card gating, picker, entry, capture, binding labels and swaps, icon, desktop icon, file icon, app name, banner, keyboard, gamepad and Quit)");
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
// A player's start up to the launcher's answer, with the calls pc_main.c makes in that order: the settings are opened (never a
// refusal: settings_open.h), what that has to say goes to stderr and to the launcher, and the launcher runs SCRIPT (an MML_LAUNCHER_TEST
// script; Browse uses the built-in file list). The folders come from HOME / XDG_CONFIG_HOME as in the game. One `key=value` line per
// fact on stdout, for tools/pc/start_cases.py. With a FILE the launcher's first picture is saved there instead (BMP); for a
// `steps:` walk, the picture of the page as the walk left it.
int player_start(const char *script, const char *screenshot)
{
    PcUserPaths paths;
    static PcUserConfig config;
    static char err[PC_USER_PATH_MAX + 512], notice[2 * PC_USER_PATH_MAX + 512];
    int imported = 0;
    const char *keys[] = {"MML_LAUNCHER_TEST_UNSAVED", "MML_LAUNCHER_TEST_NOTICE", "MML_LAUNCHER_TEST_DISC_STATUS", "MML_LAUNCHER_TEST_START",
                          "MML_LAUNCHER_TEST_SAID", "MML_LAUNCHER_TEST_NOTE1", "MML_LAUNCHER_TEST_NOTE2", "MML_LAUNCHER_TEST_CARD_MESSAGE"};
    for (const char *key : keys)
        if (!set_environment(key, ""))
            return 1;
    if (!set_environment("MML_LAUNCHER_TEST", script) || !set_environment("MML_LAUNCHER_FALLBACK", "1") ||
        !set_environment("SDL_RENDER_DRIVER", "software") || !set_environment("MML_LAUNCHER_SCREENSHOT", screenshot ? screenshot : ""))
        return 1;
    pc_option_player_start(1);
    if (pc_user_paths(&paths, err, sizeof(err)) != 0) {
        std::printf("refused=%s\n", err);
        return 2;
    }
    const int unsaved = pc_settings_open(&paths, &config, nullptr, &imported, err, sizeof(err), notice, sizeof(notice));
    std::printf("open=%d\nimported=%d\nnotice=%s\n", unsaved, imported, notice);
    if (*notice) {
        std::fprintf(stderr, "pc_game: %s\n", notice);
        pc_launcher_notice(notice);
    }
    std::printf("loaded_disc=%s\nloaded_volume=%d\n", config.disc, config.volume);
    // the cards the start takes from the settings (pc_main.c: card 1 always, card 2 too unless the command line names it): 1, or
    // MML_LAUNCHER_TEST_USED=3 for both
    const char *used = SDL_getenv("MML_LAUNCHER_TEST_USED");
    const int result = pc_launcher_run(&config, paths.config, used && !std::strcmp(used, "3") ? 3 : 1, err, sizeof(err));
    const char *shown = SDL_getenv("MML_LAUNCHER_TEST_NOTICE"), *said = SDL_getenv("MML_LAUNCHER_TEST_UNSAVED");
    // the Memory cards page: both fields as the window left them, and the line under each ("refused: " before a card that cannot be used)
    const char *note1 = SDL_getenv("MML_LAUNCHER_TEST_NOTE1"), *note2 = SDL_getenv("MML_LAUNCHER_TEST_NOTE2");
    const char *card_message = SDL_getenv("MML_LAUNCHER_TEST_CARD_MESSAGE");
    std::printf("card1=%s\ncard2=%s\ncard2_on=%d\nnote1=%s\nnote2=%s\ncard_message=%s\n", config.card1, config.card2_path, config.card2,
                note1 ? note1 : "", note2 ? note2 : "", card_message ? card_message : "");
    std::printf("shown=%s\nunsaved=%s\n", shown ? shown : "", said ? said : "");
    const char *status = SDL_getenv("MML_LAUNCHER_TEST_DISC_STATUS");
    const char *start = SDL_getenv("MML_LAUNCHER_TEST_START"), *under = SDL_getenv("MML_LAUNCHER_TEST_SAID");
    std::printf("disc_status=%s\nstart=%s\nsaid=%s\n", status ? status : "", start ? start : "", under ? under : "");
    if (result < 0) {
        std::printf("result=error: %s\n", err);
        return 1;
    }
    std::printf("result=%s\ndisc=%s\n", result == PC_LAUNCHER_START ? "Start" : "Quit", config.disc);
    return 0;
}
} // namespace

int main(int argc, char **argv)
{
    if (argc == 2 && std::strcmp(argv[1], "--test") == 0)
        return test_launcher();
    if ((argc == 3 || argc == 4) && std::strcmp(argv[1], "--player") == 0)
        return player_start(argv[2], argc == 4 ? argv[3] : nullptr);
    if (argc > 2 && std::strcmp(argv[1], "--bindings") == 0)
        return print_bindings(argc - 2, argv + 2);
    if (argc == 3 && std::strcmp(argv[1], "--screenshot") == 0) {
        if (!set_environment("SDL_RENDER_DRIVER", "software") ||
            !set_environment("MML_LAUNCHER_SCREENSHOT", argv[2]))
            return 1;
    } else if (argc != 1) {
        std::fprintf(stderr, "usage: %s [--test | --screenshot FILE.bmp | --bindings SETTINGS... | --player SCRIPT [FILE.bmp]]\n", argv[0]);
        return 2;
    }

    PcUserConfig config;
    pc_option_player_start(1);
    pc_user_config_init(&config);
    if (argc == 3) {
        if (const char *path = SDL_getenv("MML_LAUNCHER_PREVIEW_DISC"))
            SDL_strlcpy(config.disc, path, sizeof(config.disc));
    }
    char err[256];
    const int result = pc_launcher_run(&config, nullptr, 3, err, sizeof(err));
    if (result < 0) {
        std::fprintf(stderr, "pc-launcher-demo: %s\n", err);
        return 1;
    }
    std::printf("pc-launcher-demo: %s (disc=%s, scale=%d, fullscreen=%d)\n",
                result == PC_LAUNCHER_START ? "Start" : "Quit", config.disc, config.scale, config.fullscreen);
    return 0;
}
