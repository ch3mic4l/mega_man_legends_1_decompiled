#include "desktop_install.h"
#include "../sdl/app_identity.h"

#include <SDL3/SDL.h>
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

// The desktop's caches, when their tools are installed: a missing or failing tool changes nothing.
void refresh_caches(const fs::path &root)
{
    const std::string applications = (root / "applications").string(), icons = (root / "icons/hicolor").string();
    const char *database[] = {"update-desktop-database", applications.c_str(), nullptr};
    const char *icon_cache[] = {"gtk-update-icon-cache", "-f", "-t", "-q", icons.c_str(), nullptr};
    for (const char **args : {database, icon_cache}) {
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
        out << "[Desktop Entry]\n"
               "Type=Application\n"
               "Name=" PC_APP_NAME "\n"
               "Comment=Start " PC_APP_NAME " from your own disc image\n"
            << exec_line(program) <<
               "Icon=" PC_APP_ID "\n"
               "StartupWMClass=" PC_APP_ID "\n"
               "Terminal=false\n"
               "Categories=Game;\n";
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
    return 0;
}

int pc_desktop_uninstall(char *err, size_t size)
{
    const fs::path root = data_home();
    if (root.empty())
        return fail(err, size, no_data_home);
    std::string problem;
    for (const auto &path : desktop_files(root)) {
        std::error_code error;
        if (fs::remove(path, error))
            std::printf("removed %s\n", path.c_str());
        else if (error && problem.empty())
            problem = path.string() + ": " + error.message();
    }
    refresh_caches(root);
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
    return state == PC_DESKTOP_THIS    ? "Remove from app menu"
           : state == PC_DESKTOP_OTHER ? "Update app menu entry"
                                       : "Add to app menu";
}
