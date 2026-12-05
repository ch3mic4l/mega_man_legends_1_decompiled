#include "desktop_install.h"
#include "../sdl/app_identity.h"

#include <SDL3/SDL.h>
#include <cctype>
#include <cerrno>
#include <cstdio>
#include <cstring>
#include <filesystem>
#include <fstream>
#include <iterator>
#include <string>
#include <vector>

namespace {
namespace fs = std::filesystem;

constexpr int icon_sizes[] = {48, 128, 256};

int fail(char *err, size_t size, const std::string &message)
{
    if (err && size)
        std::snprintf(err, size, "%s", message.c_str());
    return -1;
}

// PATH as one Exec= argument (Desktop Entry Specification, "The Exec key"): quoted when it holds a reserved
// character, with ", `, $ and \ escaped inside the quotes, then every \ doubled for the string value and
// every % doubled (a field code otherwise).
std::string exec_argument(const std::string &path)
{
    const bool quote = path.find_first_of(" \t\n\"'\\><~|&;$*?#()`") != std::string::npos;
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
        else if (c == '\n')
            value += "\\n";    // a raw newline would end the key
        else
            value += c;
    }
    return value;
}

std::string exec_line(const std::string &program)
{
    return "Exec=" + exec_argument(program) + " --launcher\n";
}

// The entry's text: the app menu's and the desktop shortcut's are the same.
std::string entry_text(const std::string &program)
{
    return "[Desktop Entry]\n"
           "Type=Application\n"
           "Name=" PC_APP_NAME "\n"
           "Comment=Start " PC_APP_NAME " from your own disc image\n" +
           exec_line(program) +
           "Icon=" PC_APP_ID "\n"
           "StartupWMClass=" PC_APP_ID "\n"
           "Terminal=false\n"
           "Categories=Game;\n";
}

// A file URI for an absolute path (RFC 8089): every byte but the unreserved ones and / percent-encoded.
std::string file_uri(const std::string &path)
{
    static const char hex[] = "0123456789ABCDEF";
    std::string uri = "file://";
    for (unsigned char c : path) {
        if (std::isalnum(c) || c == '/' || c == '-' || c == '.' || c == '_' || c == '~') {
            uri += static_cast<char>(c);
        } else {
            uri += '%';
            uri += hex[c >> 4];
            uri += hex[c & 15];
        }
    }
    return uri;
}

fs::path entry_path(const fs::path &root)
{
    return root / "applications" / (std::string(PC_APP_ID) + ".desktop");
}

fs::path icon_path(const fs::path &root, int size)
{
    const std::string pixels = std::to_string(size);
    return root / "icons/hicolor" / (pixels + "x" + pixels) / "apps" / (std::string(PC_APP_ID) + ".png");
}

std::vector<fs::path> desktop_files(const fs::path &root)
{
    std::vector<fs::path> files;
    for (int size : icon_sizes)
        files.push_back(icon_path(root, size));
    files.push_back(entry_path(root));
    return files;
}

// Writes path through a temporary file beside it: write(temporary) returns "" or what went wrong.
template <typename Write> std::string replace_file(const fs::path &path, Write write)
{
    std::error_code error;
    fs::create_directories(path.parent_path(), error);
    if (error)
        return path.parent_path().string() + ": " + error.message();
    const fs::path temporary = path.string() + ".tmp";
    std::string problem = write(temporary);
    if (problem.empty()) {
        fs::rename(temporary, path, error);
        if (!error)
            return "";
        problem = error.message();
    }
    fs::remove(temporary, error);
    return path.string() + ": " + problem;
}

// HOME when it is absolute, else empty.
fs::path home_dir()
{
    const char *home = SDL_getenv("HOME");
    return home && home[0] == '/' ? fs::path(home) : fs::path();
}

// The user's desktop folder as xdg-user-dir DESKTOP finds it: $XDG_DESKTOP_DIR when absolute, else XDG_DESKTOP_DIR in
// user-dirs.dirs ($XDG_CONFIG_HOME when absolute, else $HOME/.config; "$HOME/..." or an absolute path), else $HOME/Desktop.
// Empty when there is none: no absolute HOME, or the folder set to HOME itself (the XDG way to turn the desktop off).
fs::path desktop_dir()
{
    const char *env = SDL_getenv("XDG_DESKTOP_DIR"), *config = SDL_getenv("XDG_CONFIG_HOME");
    if (env && env[0] == '/')
        return env;
    const fs::path home = home_dir();
    if (home.empty())
        return {};
    fs::path desktop = home / "Desktop";
    std::ifstream dirs((config && config[0] == '/' ? fs::path(config) : home / ".config") / "user-dirs.dirs");
    for (std::string line; std::getline(dirs, line);) {
        const size_t start = line.find_first_not_of(" \t");
        if (start == std::string::npos || line.compare(start, 17, "XDG_DESKTOP_DIR=\"") != 0)
            continue;
        const size_t end = line.find('"', start + 17);
        if (end == std::string::npos)
            continue;
        const std::string value = line.substr(start + 17, end - start - 17);
        if (value.rfind("$HOME", 0) == 0 && (value.size() == 5 || value[5] == '/'))
            desktop = home / (value.size() > 6 ? value.substr(6) : "");
        else if (!value.empty() && value[0] == '/')
            desktop = value;
    }
    return (desktop / "").lexically_normal() == (home / "").lexically_normal() ? fs::path() : desktop;
}

fs::path shortcut_path(const fs::path &desktop)
{
    return desktop / PC_APP_NAME ".desktop";
}

// Empty when neither variable holds an absolute path (the XDG specification ignores a relative one).
fs::path data_home()
{
    const char *xdg = SDL_getenv("XDG_DATA_HOME"), *home = SDL_getenv("HOME");
    if (xdg && xdg[0] == '/')
        return xdg;
    if (home && home[0] == '/')
        return fs::path(home) / ".local/share";
    return {};
}

constexpr char no_data_home[] = "neither an absolute XDG_DATA_HOME nor HOME is set";

// Runs a desktop helper (found on PATH) to its end, output discarded: a missing or failing tool changes nothing.
void run_quietly(const char **args)
{
    const SDL_PropertiesID options = SDL_CreateProperties();
    SDL_SetPointerProperty(options, SDL_PROP_PROCESS_CREATE_ARGS_POINTER, args);
    SDL_SetNumberProperty(options, SDL_PROP_PROCESS_CREATE_STDOUT_NUMBER, SDL_PROCESS_STDIO_NULL);
    SDL_SetNumberProperty(options, SDL_PROP_PROCESS_CREATE_STDERR_NUMBER, SDL_PROCESS_STDIO_NULL);
    SDL_Process *process = SDL_CreateProcessWithProperties(options);
    SDL_DestroyProperties(options);
    if (process) {
        SDL_WaitProcess(process, true, nullptr);
        SDL_DestroyProcess(process);
    }
}

// The desktop's caches, when their tools are installed.
void refresh_caches(const fs::path &root)
{
    const std::string applications = (root / "applications").string(), icons = (root / "icons/hicolor").string();
    const char *database[] = {"update-desktop-database", applications.c_str(), nullptr};
    const char *icon_cache[] = {"gtk-update-icon-cache", "-f", "-t", "-q", icons.c_str(), nullptr};
    run_quietly(database);
    run_quietly(icon_cache);
}

// The shortcut on the user's desktop (an ELF file carries no icon of its own): the app menu entry's text, executable, marked
// trusted for GNOME's desktop (gio, best effort; without it GNOME shows the shortcut greyed until "Allow Launching"). The
// program file itself gets the 256-pixel icon as its custom icon (gio, best effort), for a file manager or desktop that shows
// custom icons. No desktop folder is a printed skip, not an error.
std::string install_shortcut(const fs::path &root, const fs::path &program)
{
    const fs::path desktop = desktop_dir();
    std::error_code error;
    if (desktop.empty()) {
        std::printf("desktop shortcut skipped: no desktop folder (HOME is not absolute or XDG_DESKTOP_DIR is HOME)\n");
        return "";
    }
    if (!fs::is_directory(desktop, error)) {
        std::printf("desktop shortcut skipped: %s does not exist\n", desktop.c_str());
        return "";
    }
    const fs::path shortcut = shortcut_path(desktop);
    const std::string problem = replace_file(shortcut, [&program](const fs::path &path) -> std::string {
        errno = 0;
        std::ofstream out(path, std::ios::binary | std::ios::trunc);
        out << entry_text(program);
        out.close();
        if (!out)
            return errno ? std::strerror(errno) : "cannot write";
        std::error_code mode_error;
        fs::permissions(path, fs::perms(0755), mode_error);
        return mode_error ? mode_error.message() : "";
    });
    if (!problem.empty())
        return problem;
    std::printf("wrote %s\n", shortcut.c_str());
    const std::string shortcut_name = shortcut.string(), program_name = program.string();
    const std::string icon = file_uri(icon_path(root, 256).string());
    const char *trusted[] = {"gio", "set", shortcut_name.c_str(), "metadata::trusted", "true", nullptr};
    const char *custom_icon[] = {"gio", "set", program_name.c_str(), "metadata::custom-icon", icon.c_str(), nullptr};
    run_quietly(trusted);
    run_quietly(custom_icon);
    return "";
}
} // namespace

int pc_desktop_write(const char *root, const char *program, char *err, size_t size)
{
    // The entry comes last, so it never names icons that could not be written.
    for (int pixels : icon_sizes) {
        const std::string problem = replace_file(icon_path(root, pixels), [pixels](const fs::path &path) -> std::string {
            SDL_Surface *icon = pc_app_icon_create_size(pixels);
            const bool saved = icon && SDL_SavePNG(icon, path.c_str());
            SDL_DestroySurface(icon);
            return saved ? "" : SDL_GetError();
        });
        if (!problem.empty())
            return fail(err, size, problem);
    }
    const std::string problem = replace_file(entry_path(root), [program](const fs::path &path) -> std::string {
        errno = 0;
        std::ofstream out(path, std::ios::binary | std::ios::trunc);
        out << entry_text(program);
        out.close();
        return out ? "" : errno ? std::strerror(errno) : "cannot write";
    });
    return problem.empty() ? 0 : fail(err, size, problem);
}

int pc_desktop_install(char *err, size_t size)
{
    const fs::path root = data_home();
    if (root.empty())
        return fail(err, size, no_data_home);
    std::error_code error;
    const fs::path program = fs::read_symlink("/proc/self/exe", error);
    if (error)
        return fail(err, size, "/proc/self/exe: " + error.message());
    if (!fs::exists(program, error))
        return fail(err, size, program.string() + ": the program was moved or replaced; start it again");
    if (pc_desktop_write(root.c_str(), program.c_str(), err, size) != 0)
        return -1;
    for (const auto &path : desktop_files(root))
        std::printf("wrote %s\n", path.c_str());
    refresh_caches(root);
    const std::string problem = install_shortcut(root, program);
    return problem.empty() ? 0 : fail(err, size, problem);
}

int pc_desktop_uninstall(char *err, size_t size)
{
    const fs::path root = data_home();
    if (root.empty())
        return fail(err, size, no_data_home);
    std::string problem;
    std::vector<fs::path> files = desktop_files(root);
    const fs::path desktop = desktop_dir();
    if (!desktop.empty())
        files.push_back(shortcut_path(desktop));
    for (const auto &path : files) {
        std::error_code error;
        if (fs::remove(path, error))
            std::printf("removed %s\n", path.c_str());
        else if (error && problem.empty())
            problem = path.string() + ": " + error.message();
    }
    refresh_caches(root);
    std::error_code error;
    const fs::path program = fs::read_symlink("/proc/self/exe", error);
    if (!error) {
        const std::string program_name = program.string();
        const char *custom_icon[] = {"gio", "set", "-t", "unset", program_name.c_str(), "metadata::custom-icon", nullptr};
        run_quietly(custom_icon);
    }
    return problem.empty() ? 0 : fail(err, size, problem);
}

PcDesktopState pc_desktop_state(void)
{
    const fs::path root = data_home();
    std::error_code error;
    if (root.empty() || !fs::exists(entry_path(root), error))
        return PC_DESKTOP_ABSENT;
    std::ifstream file(entry_path(root), std::ios::binary);
    const std::string text{std::istreambuf_iterator<char>(file), std::istreambuf_iterator<char>()};
    const fs::path program = fs::read_symlink("/proc/self/exe", error);
    return text.find("\n" + exec_line(program)) != std::string::npos ? PC_DESKTOP_THIS : PC_DESKTOP_OTHER;
}

const char *pc_desktop_button_label(PcDesktopState state)
{
    return state == PC_DESKTOP_THIS    ? "Remove from app menu and desktop"
           : state == PC_DESKTOP_OTHER ? "Update app menu and desktop"
                                       : "Add to app menu and desktop";
}
