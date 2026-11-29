#include "launcher.h"

#include <SDL3/SDL.h>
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

int run_smoke(const fs::path &directory)
{
    // These are invented paths and an empty fixture. The shell only chooses a path.
    const auto disc = directory / "sample##disc.CUE";
    const auto config_path = directory / "settings.ini";
    if (!std::ofstream(disc) || !std::ofstream(directory / "skip.txt")) {
        std::fprintf(stderr, "pc-launcher-demo: cannot create fixture in %s\n", directory.c_str());
        return 1;
    }

    struct Case {
        const char *label;
        const char *script;
        int result, scale, fullscreen;
        std::string disc;
        bool force_fallback = false;
    };
    const Case cases[] = {
        {"display-start", "display-start", PC_LAUNCHER_START, 3, 1, "original.chd"},
        {"forced fallback", "browse-start", PC_LAUNCHER_START, 2, 0, disc.string(), true},
        {"unavailable picker", "browse-start", PC_LAUNCHER_START, 2, 0, disc.string()},
        {"escape", "escape", PC_LAUNCHER_QUIT, 2, 0, "original.chd"},
    };
    for (const auto &test : cases) {
        PcUserConfig config{};
        std::strcpy(config.disc, "original.chd");
        config.scale = 2;
        config.audio_latency = 67;
        std::strcpy(config.keyboard[0], "Return");
        std::strcpy(config.gamepad[0], "south");
        if (!set_environment("MML_LAUNCHER_TEST", test.script) ||
            !set_environment("MML_LAUNCHER_FALLBACK", test.force_fallback ? "1" : "0"))
            return 1;
        char err[256];
        const int result = pc_launcher_run(&config, config_path.c_str(), err, sizeof(err));
        if (result != test.result || config.scale != test.scale || config.fullscreen != test.fullscreen ||
            config.disc != test.disc || config.audio_latency != 67 ||
            std::strcmp(config.keyboard[0], "Return") || std::strcmp(config.gamepad[0], "south") ||
            fs::exists(config_path)) {
            std::fprintf(stderr, "pc-launcher-demo: %s failed (result=%d, scale=%d, fullscreen=%d, disc=%s) %s\n",
                         test.label, result, config.scale, config.fullscreen, config.disc, err);
            return 1;
        }
    }
    std::puts("pc-launcher-demo: PASS (Display and Start, forced and unavailable-picker CHD/CUE fallback, Esc and Quit)");
    return 0;
}

int test_launcher()
{
    if (!set_environment("SDL_VIDEODRIVER", "dummy") ||
        !set_environment("SDL_RENDER_DRIVER", "software") ||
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

    PcUserConfig config{};
    config.scale = 2;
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
