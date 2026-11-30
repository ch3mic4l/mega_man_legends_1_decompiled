// pc_desktop_entry OUTDIR EXEC: writes the desktop entry and icons a Linux desktop (GNOME's dock, the app grid)
// matches to the launcher window, all named after PC_APP_ID (app_identity.h), into OUTDIR:
//   OUTDIR/applications/<id>.desktop             Exec=EXEC --launcher (EXEC must be absolute)
//   OUTDIR/icons/hicolor/<N>x<N>/apps/<id>.png   N = 48, 128, 256: the window icon (pc_app_icon_create_size)
// The build runs it into build/pc/desktop/; `make install-desktop` (tools/pc/install_desktop.py) copies the
// result into the user's own data directory. It installs nothing itself.
#include "../sdl/app_identity.h"

#include <SDL3/SDL.h>
#include <cstdio>
#include <filesystem>
#include <fstream>
#include <string>

namespace {
namespace fs = std::filesystem;

// EXEC as one Exec= argument (Desktop Entry Specification, "The Exec key"): quoted when it holds a reserved
// character, with ", `, $ and \ escaped inside the quotes, then every \ doubled for the string value and
// every % doubled (a field code otherwise).
std::string exec_argument(const std::string &path)
{
    bool quote = false;
    for (char c : path)
        quote = quote || std::string(" \t\n\"'\\><~|&;$*?#()`").find(c) != std::string::npos;
    std::string argument = quote ? "\"" : "";
    for (char c : path) {
        if (quote && (c == '"' || c == '`' || c == '$' || c == '\\'))
            argument += '\\';
        argument += c;
    }
    if (quote)
        argument += '"';
    std::string value;
    for (char c : argument) {
        if (c == '\\')
            value += "\\\\";
        else if (c == '%')
            value += "%%";
        else
            value += c;
    }
    return value;
}

bool write_icon(const fs::path &root, int size)
{
    const fs::path directory = root / "icons/hicolor" / (std::to_string(size) + "x" + std::to_string(size)) / "apps";
    std::error_code error;
    fs::create_directories(directory, error);
    SDL_Surface *icon = pc_app_icon_create_size(size);
    const fs::path path = directory / (std::string(PC_APP_ID) + ".png");
    const bool saved = icon && SDL_SavePNG(icon, path.c_str());
    SDL_DestroySurface(icon);
    if (!saved)
        std::fprintf(stderr, "pc_desktop_entry: %s: %s\n", path.c_str(), SDL_GetError());
    return saved;
}
} // namespace

int main(int argc, char **argv)
{
    if (argc != 3 || !fs::path(argv[2]).is_absolute()) {
        std::fprintf(stderr, "usage: pc_desktop_entry OUTDIR /absolute/path/to/pc_game\n");
        return 2;
    }
    const fs::path root = argv[1];
    std::error_code error;
    fs::create_directories(root / "applications", error);
    const fs::path entry = root / "applications" / (std::string(PC_APP_ID) + ".desktop");
    std::ofstream out(entry, std::ios::binary | std::ios::trunc);
    out << "[Desktop Entry]\n"
           "Type=Application\n"
           "Name=" PC_APP_NAME "\n"
           "Comment=Start " PC_APP_NAME " from your own disc image\n"
           "Exec=" << exec_argument(argv[2]) << " --launcher\n"
           "Icon=" PC_APP_ID "\n"
           "StartupWMClass=" PC_APP_ID "\n"
           "Terminal=false\n"
           "Categories=Game;\n";
    out.close();
    if (!out) {
        std::fprintf(stderr, "pc_desktop_entry: cannot write %s\n", entry.c_str());
        return 1;
    }
    for (int size : {48, 128, 256})
        if (!write_icon(root, size))
            return 1;
    return 0;
}
