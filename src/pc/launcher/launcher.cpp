#include "launcher.h"

#include "imgui.h"
#include "imgui_impl_sdl3.h"
#include "imgui_impl_sdlrenderer3.h"
#include <SDL3/SDL.h>

#include <algorithm>
#include <array>
#include <atomic>
#include <cmath>
#include <cstdio>
#include <cstring>
#include <filesystem>
#include <memory>
#include <string>
#include <vector>

namespace {
namespace fs = std::filesystem;

enum class Page { Disc, Display, Audio, Controls, Cards, Advanced };
constexpr const char *pages[] = {"Disc", "Display", "Audio", "Controls", "Memory cards", "Advanced"};

bool fits_disc_field(const char *path)
{
    return std::strlen(path) < sizeof(PcUserConfig::disc);
}

bool is_disc(const fs::path &path)
{
    std::string ext = path.extension().string();
    for (char &ch : ext) {
        if (ch >= 'A' && ch <= 'Z')
            ch += 'a' - 'A';
    }
    return ext == ".chd" || ext == ".cue";
}

fs::path browse_directory(const PcUserConfig &config, const char *config_path)
{
    std::error_code ec;
    auto base = config_path && *config_path ? fs::path(config_path).parent_path() : fs::path();
    if (base.empty())
        base = fs::current_path(ec);
    if (config.disc[0]) {
        auto parent = (base / config.disc).parent_path();
        if (fs::is_directory(parent, ec))
            return fs::absolute(parent, ec).lexically_normal();
    }
    if (fs::is_directory(base, ec))
        return fs::absolute(base, ec).lexically_normal();
    auto cwd = fs::current_path(ec);
    return ec ? fs::path("/") : cwd;
}

struct Browser {
    struct Entry {
        fs::path path;
        bool directory;
    };

    fs::path directory;
    std::vector<Entry> entries;
    std::string error;
    bool shown = false;

    void open(const fs::path &path)
    {
        shown = true;
        directory = path;
        entries.clear();
        std::error_code ec;
        for (fs::directory_iterator it(path, ec), end; !ec && it != end; it.increment(ec)) {
            std::error_code stat_error;
            if (it->is_directory(stat_error))
                entries.push_back({it->path(), true});
            else if (is_disc(it->path()) && it->is_regular_file(stat_error))
                entries.push_back({it->path(), false});
        }
        error = ec ? ec.message() : "";
        std::sort(entries.begin(), entries.end(), [](const Entry &a, const Entry &b) {
            if (a.directory != b.directory)
                return a.directory;
            return a.path.filename() < b.path.filename();
        });
    }
};

enum class DialogResult { Waiting, Cancelled, Selected, Unavailable, PathTooLong };

struct Dialog {
    explicit Dialog(const fs::path &directory) : location(directory.string()) {}

    const std::string location;
    char path[sizeof(PcUserConfig::disc)] = {};
    std::atomic<DialogResult> result{DialogResult::Waiting};
};

void SDLCALL receive_dialog(void *userdata, const char *const *files, int)
{
    // SDL owns a reference until its callback, even if the launcher has already closed.
    std::unique_ptr<std::shared_ptr<Dialog>> owner(static_cast<std::shared_ptr<Dialog> *>(userdata));
    auto &dialog = **owner;
    auto result = DialogResult::Unavailable;
    if (files) {
        result = DialogResult::Cancelled;
        if (files[0]) {
            result = DialogResult::PathTooLong;
            if (fits_disc_field(files[0])) {
                std::strcpy(dialog.path, files[0]);
                result = DialogResult::Selected;
            }
        }
    }
    dialog.result.store(result, std::memory_order_release);
}

enum class Target { Display, ScaleUp, Fullscreen, Browse, DiscFile, Start, Count, Escape };

// Demo scripts drive real ImGui mouse/key input over multiple frames. Widget rectangles are
// collected only to locate controls independently of fonts, DPI and window geometry.
class Script {
public:
    Script()
    {
        const char *mode = SDL_getenv("MML_LAUNCHER_TEST");
        if (!mode)
            return;
        if (std::strcmp(mode, "display-start") == 0)
            steps = {Target::Display, Target::ScaleUp, Target::Fullscreen, Target::Start};
        else if (std::strcmp(mode, "browse-start") == 0)
            steps = {Target::Browse, Target::DiscFile, Target::Start};
        else if (std::strcmp(mode, "escape") == 0)
            steps = {Target::Escape};
        else
            invalid = true;
    }

    void begin_frame(ImGuiIO &io)
    {
        if (steps.empty())
            return;
        ++frames;
        if (step < steps.size()) {
            const Target target = steps[step];
            if (target == Target::Escape) {
                io.AddKeyEvent(ImGuiKey_Escape, true);
                ++step;
            } else {
                const auto &point = points[static_cast<size_t>(target)];
                if (phase == 0 && point.valid) {
                    click = point.position;
                    io.AddMousePosEvent(click.x, click.y);
                    ++phase;
                } else if (phase == 1) {
                    io.AddMousePosEvent(click.x, click.y);
                    io.AddMouseButtonEvent(0, true);
                    ++phase;
                } else if (phase == 2) {
                    io.AddMousePosEvent(click.x, click.y);
                    io.AddMouseButtonEvent(0, false);
                    phase = 0;
                    ++step;
                }
            }
        }
        points.fill({});
    }

    void track(Target target)
    {
        if (steps.empty() || !ImGui::IsItemVisible())
            return;
        const auto min = ImGui::GetItemRectMin();
        const auto max = ImGui::GetItemRectMax();
        points[static_cast<size_t>(target)] = {{(min.x + max.x) / 2, (min.y + max.y) / 2}, true};
    }

    bool expired() const { return frames >= 120; }
    bool active() const { return !steps.empty(); }
    bool invalid = false;

private:
    struct Point {
        ImVec2 position;
        bool valid;
    };

    std::array<Point, static_cast<size_t>(Target::Count)> points{};
    std::vector<Target> steps;
    size_t step = 0;
    int phase = 0;
    int frames = 0;
    ImVec2 click{};
};

void text_wrapped(const char *text)
{
    ImGui::PushTextWrapPos();
    ImGui::TextUnformatted(text);
    ImGui::PopTextWrapPos();
}

class Shell {
public:
    Shell(PcUserConfig &config, const char *config_path) : config(config), config_path(config_path) {}

    int draw(SDL_Window *window, Script &script)
    {
        if (dialog) {
            const auto result = dialog->result.load(std::memory_order_acquire);
            if (result == DialogResult::Selected)
                set_disc(dialog->path);
            else if (result == DialogResult::Unavailable)
                browser.open(browse_directory(config, config_path));
            else if (result == DialogResult::PathTooLong)
                message = "The selected path is too long.";
            if (result != DialogResult::Waiting)
                dialog.reset();
        }

        const auto *viewport = ImGui::GetMainViewport();
        ImGui::SetNextWindowPos(viewport->WorkPos);
        ImGui::SetNextWindowSize(viewport->WorkSize);
        ImGui::Begin("Launcher", nullptr, ImGuiWindowFlags_NoDecoration | ImGuiWindowFlags_NoSavedSettings);
        ImGui::PushFont(nullptr, 22.0f);
        ImGui::TextUnformatted("Mega Man Legends");
        ImGui::PopFont();
        ImGui::Spacing();
        ImGui::Separator();
        ImGui::Spacing();

        const float unit = ImGui::GetFontSize();
        const auto footer = ImGui::GetFrameHeightWithSpacing() + ImGui::GetStyle().ItemSpacing.y * 2;
        const float height = std::max(unit, ImGui::GetContentRegionAvail().y - footer);
        ImGui::BeginChild("Pages", ImVec2(unit * 10, height));
        for (size_t i = 0; i < std::size(pages); ++i) {
            if (ImGui::Selectable(pages[i], page == static_cast<Page>(i), 0, ImVec2(0, unit * 1.65f)))
                page = static_cast<Page>(i);
            if (i == static_cast<size_t>(Page::Display))
                script.track(Target::Display);
        }
        ImGui::EndChild();
        ImGui::SameLine();
        ImGui::BeginChild("Settings", ImVec2(0, height), ImGuiChildFlags_Borders);
        switch (page) {
        case Page::Disc: draw_disc(window, script); break;
        case Page::Display: draw_display(script); break;
        default: ImGui::TextUnformatted("Coming in launchui1"); break;
        }
        ImGui::EndChild();

        ImGui::Separator();
        const float button_width = unit * 5;
        const float buttons_width = 2 * button_width + ImGui::GetStyle().ItemSpacing.x;
        ImGui::SetCursorPosX(ImGui::GetCursorPosX() + std::max(0.0f, ImGui::GetContentRegionAvail().x - buttons_width));
        ImGui::BeginDisabled(dialog != nullptr);
        const bool start = ImGui::Button("Start", ImVec2(button_width, 0));
        script.track(Target::Start);
        ImGui::EndDisabled();
        ImGui::SameLine();
        const bool quit = ImGui::Button("Quit", ImVec2(button_width, 0));
        ImGui::End();
        if (quit || ImGui::IsKeyPressed(ImGuiKey_Escape, false))
            return PC_LAUNCHER_QUIT;
        return start ? PC_LAUNCHER_START : running;
    }

    static constexpr int running = 2;

private:
    void set_disc(const char *path)
    {
        if (!fits_disc_field(path)) {
            message = "The selected path is too long.";
            return;
        }
        if (!is_disc(path)) {
            message = "Select a CHD or CUE file.";
            return;
        }
        std::strcpy(config.disc, path);
        message.clear();
        browser.shown = false;
    }

    void draw_disc(SDL_Window *window, Script &script)
    {
        ImGui::TextUnformatted("Disc image");
        text_wrapped(config.disc[0] ? config.disc : "No disc selected");
        ImGui::BeginDisabled(dialog != nullptr);
        if (ImGui::Button("Browse")) {
            message.clear();
            const auto directory = browse_directory(config, config_path);
            const char *fallback = SDL_getenv("MML_LAUNCHER_FALLBACK");
            if (fallback && std::strcmp(fallback, "1") == 0) {
                browser.open(directory);
            } else {
                static constexpr SDL_DialogFileFilter filters[] = {{"Disc images", "chd;cue"}, {"CHD", "chd"}, {"CUE", "cue"}};
                dialog = std::make_shared<Dialog>(directory);
                SDL_ShowOpenFileDialog(receive_dialog, new std::shared_ptr<Dialog>(dialog), window,
                                       filters, static_cast<int>(std::size(filters)), dialog->location.c_str(), false);
            }
        }
        script.track(Target::Browse);
        ImGui::EndDisabled();
        if (dialog)
            ImGui::TextUnformatted("Waiting for the system file picker...");
        if (!message.empty())
            text_wrapped(message.c_str());
        if (browser.shown)
            draw_browser(script);
    }

    void draw_browser(Script &script)
    {
        ImGui::Separator();
        text_wrapped(browser.directory.string().c_str());
        const auto parent = browser.directory.parent_path();
        ImGui::BeginDisabled(parent.empty() || parent == browser.directory);
        if (ImGui::Button("Up"))
            browser.open(parent);
        ImGui::EndDisabled();
        ImGui::SameLine();
        if (ImGui::Button("Close")) {
            browser.shown = false;
            return;
        }

        if (!browser.error.empty())
            text_wrapped(browser.error.c_str());
        else if (browser.entries.empty())
            ImGui::TextUnformatted("No folders or disc images here.");

        Browser::Entry selected{};
        ImGui::BeginChild("Files", ImVec2(0, 0), ImGuiChildFlags_Borders);
        for (const auto &entry : browser.entries) {
            const auto name = entry.path.filename().string() + (entry.directory ? "/" : "");
            ImGui::PushID(entry.path.c_str());
            const auto pos = ImGui::GetCursorScreenPos();
            if (ImGui::Selectable("##file", false, 0, ImVec2(0, ImGui::GetTextLineHeight())))
                selected = entry;
            ImGui::GetWindowDrawList()->AddText(pos, ImGui::GetColorU32(ImGuiCol_Text), name.c_str());
            if (!entry.directory)
                script.track(Target::DiscFile);
            ImGui::PopID();
        }
        ImGui::EndChild();
        if (selected.directory)
            browser.open(selected.path);
        else if (!selected.path.empty())
            set_disc(selected.path.c_str());
    }

    void draw_display(Script &script)
    {
        ImGui::TextUnformatted("Window scale");
        ImGui::BeginDisabled(config.scale <= 1);
        if (ImGui::Button("-"))
            --config.scale;
        ImGui::EndDisabled();
        ImGui::SameLine();
        ImGui::Text("%dx", config.scale);
        ImGui::SameLine();
        ImGui::BeginDisabled(config.scale >= 8);
        if (ImGui::Button("+"))
            ++config.scale;
        script.track(Target::ScaleUp);
        ImGui::EndDisabled();
        bool fullscreen = config.fullscreen != 0;
        if (ImGui::Checkbox("Fullscreen", &fullscreen))
            config.fullscreen = fullscreen;
        script.track(Target::Fullscreen);
    }

    PcUserConfig &config;
    const char *config_path;
    Page page = Page::Disc;
    Browser browser;
    std::string message;
    std::shared_ptr<Dialog> dialog;
};

struct Session {
    SDL_Window *window = nullptr;
    SDL_Renderer *renderer = nullptr;
    ImGuiContext *context = nullptr;
    ImGuiContext *previous = nullptr;
    bool sdl = false;
    bool platform = false;
    bool graphics = false;

    ~Session()
    {
        if (graphics)
            ImGui_ImplSDLRenderer3_Shutdown();
        if (platform)
            ImGui_ImplSDL3_Shutdown();
        if (context) {
            ImGui::DestroyContext(context);
            ImGui::SetCurrentContext(previous);
        }
        SDL_DestroyRenderer(renderer);
        SDL_DestroyWindow(window);
        if (sdl)
            SDL_QuitSubSystem(SDL_INIT_VIDEO | SDL_INIT_GAMEPAD);
    }
};

void style_for_scale(float scale)
{
    auto &style = ImGui::GetStyle();
    style = ImGuiStyle();
    ImGui::StyleColorsDark();
    style.FontSizeBase = 17;
    style.FontScaleDpi = scale;
    style.WindowPadding = ImVec2(18, 14);
    style.FramePadding = ImVec2(10, 5);
    style.ItemSpacing = ImVec2(10, 7);
    style.FrameRounding = 5;
    style.ChildRounding = 6;
    style.Colors[ImGuiCol_WindowBg] = ImVec4(0.065f, 0.08f, 0.115f, 1);
    style.Colors[ImGuiCol_ChildBg] = ImVec4(0.10f, 0.12f, 0.16f, 1);
    style.ScaleAllSizes(scale);
}
} // namespace

int pc_launcher_run(PcUserConfig *config, const char *config_path, char *err, size_t size)
{
    auto fail = [err, size](const char *what, const char *detail) {
        if (err && size)
            std::snprintf(err, size, "%s%s%s", what, detail ? ": " : "", detail ? detail : "");
        return -1;
    };
    if (err && size)
        *err = '\0';
    if (!config)
        return fail("Launcher needs a configuration", nullptr);

    Script script;
    if (script.invalid)
        return fail("Unknown MML_LAUNCHER_TEST script", nullptr);

    constexpr auto flags = SDL_INIT_VIDEO | SDL_INIT_GAMEPAD;
    Session session;
    session.sdl = SDL_InitSubSystem(flags);
    if (!session.sdl)
        return fail("SDL init", SDL_GetError());
    session.window = SDL_CreateWindow("Mega Man Legends Launcher", 800, 520,
                                      SDL_WINDOW_HIGH_PIXEL_DENSITY | SDL_WINDOW_RESIZABLE);
    if (!session.window)
        return fail("Create launcher window", SDL_GetError());
    SDL_SetWindowMinimumSize(session.window, 560, 390);
    // A null renderer name lets SDL use SDL_HINT_RENDER_DRIVER, as in the game's video path.
    session.renderer = SDL_CreateRenderer(session.window, nullptr);
    if (!session.renderer)
        session.renderer = SDL_CreateRenderer(session.window, "software");
    if (!session.renderer)
        return fail("Create launcher renderer", SDL_GetError());
    const bool vsync = !script.active() && SDL_SetRenderVSync(session.renderer, 1);

    IMGUI_CHECKVERSION();
    session.previous = ImGui::GetCurrentContext();
    session.context = ImGui::CreateContext();
    ImGui::SetCurrentContext(session.context);
    ImGuiIO &io = ImGui::GetIO();
    io.ConfigFlags |= ImGuiConfigFlags_NavEnableKeyboard | ImGuiConfigFlags_NavEnableGamepad;
    io.IniFilename = nullptr;
    io.LogFilename = nullptr;
    session.platform = ImGui_ImplSDL3_InitForSDLRenderer(session.window, session.renderer);
    if (!session.platform)
        return fail("Initialize ImGui SDL platform backend", nullptr);
    session.graphics = ImGui_ImplSDLRenderer3_Init(session.renderer);
    if (!session.graphics)
        return fail("Initialize ImGui SDL renderer backend", nullptr);

    Shell shell(*config, config_path);
    float scale = 0;
    const char *screenshot = SDL_getenv("MML_LAUNCHER_SCREENSHOT");
    for (;;) {
        SDL_Event event;
        while (SDL_PollEvent(&event)) {
            ImGui_ImplSDL3_ProcessEvent(&event);
            if (event.type == SDL_EVENT_QUIT ||
                (event.type == SDL_EVENT_WINDOW_CLOSE_REQUESTED && event.window.windowID == SDL_GetWindowID(session.window)))
                return PC_LAUNCHER_QUIT;
        }
        const float new_scale = std::max(1.0f, SDL_GetWindowDisplayScale(session.window) /
                                                std::max(1.0f, SDL_GetWindowPixelDensity(session.window)));
        if (std::abs(new_scale - scale) > 0.01f) {
            scale = new_scale;
            style_for_scale(scale);
        }

        ImGui_ImplSDLRenderer3_NewFrame();
        ImGui_ImplSDL3_NewFrame();
        script.begin_frame(io);
        ImGui::NewFrame();
        const int result = shell.draw(session.window, script);
        ImGui::Render();

        SDL_SetRenderDrawColor(session.renderer, 17, 20, 29, 255);
        if (!SDL_RenderClear(session.renderer))
            return fail("Clear launcher view", SDL_GetError());
        ImGui_ImplSDLRenderer3_RenderDrawData(ImGui::GetDrawData(), session.renderer);
        if (screenshot && *screenshot) {
            SDL_Surface *pixels = SDL_RenderReadPixels(session.renderer, nullptr);
            if (!pixels)
                return fail("Capture launcher view", SDL_GetError());
            const bool saved = SDL_SaveBMP(pixels, screenshot);
            SDL_DestroySurface(pixels);
            if (!saved)
                return fail("Save launcher screenshot", SDL_GetError());
            return PC_LAUNCHER_QUIT;
        }
        if (!SDL_RenderPresent(session.renderer))
            return fail("Present launcher view", SDL_GetError());

        if (result != Shell::running)
            return result;
        if (script.expired())
            return fail("Launcher test script reached its frame limit", nullptr);
        if (!vsync && !script.active())
            SDL_Delay(16);
    }
}
