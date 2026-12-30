#include "launcher.h"
#include "../sdl/app_identity.h"
#include "../features/options/bindings_launcher.h"
#include "../features/version/version.h"
#include "../path.h"
#include "../card/card_look.h"

#include "imgui.h"
#include "imgui_impl_sdl3.h"
#include "imgui_impl_sdlrenderer3.h"
#include "imgui_internal.h"    // FocusItem (the file list takes and returns the focus); the focused item's place, for the scripted gamepad walk
#include <SDL3/SDL.h>

#include <algorithm>
#include <set>
#include <climits>
#include <array>
#include <atomic>
#include <cmath>
#include <cstdio>
#include <cstring>
#include <filesystem>
#include <memory>
#include <string>
#include <vector>

#ifdef PC_LAUNCHER_TEST
void pc_launcher_test_button(const char *label);
#endif

namespace {
namespace fs = std::filesystem;

enum class Page { Disc, Display, Audio, Controls, Cards, Advanced };
constexpr const char *pages[] = {"Disc", "Display", "Audio", "Controls", "Memory cards", "Advanced"};

// A path as the UTF-8 text the config, SDL and ImGui take: on Windows a path's native form is UTF-16 (wchar_t), and string() would
// use the ANSI code page (m7-winwindow1); on POSIX the native form is already the bytes.
std::string utf8(const fs::path &path)
{
#ifdef _WIN32
    return path.u8string();
#else
    return path.string();
#endif
}

bool fits_disc_field(const char *path)
{
    return std::strlen(path) < sizeof(PcUserConfig::disc);
}

std::string lower_extension(const fs::path &path)
{
    std::string ext = path.extension().string();
    for (char &ch : ext) {
        if (ch >= 'A' && ch <= 'Z')
            ch += 'a' - 'A';
    }
    return ext;
}

bool is_disc(const fs::path &path)
{
    const std::string ext = lower_extension(path);
    return ext == ".pbp" || ext == ".chd" || ext == ".cue";
}

// What the card list shows: every .mcd; the other names emulators give a raw card (.mcr, .mc, .bin) when the file has a card's
// 131,072 bytes (the card host takes a raw image under any name; a disc's .bin is not listed); and the foreign formats, so that
// choosing one says what to do with it instead of the file seeming to be missing.
bool is_card(const fs::directory_entry &entry)
{
    const std::string ext = lower_extension(entry.path());
    if (ext == ".mcd" || ext == ".gme" || ext == ".vmp" || ext == ".psv")
        return true;
    if (ext != ".mcr" && ext != ".mc" && ext != ".bin")
        return false;
    std::error_code ec;
    return entry.file_size(ec) == 131072 && !ec;
}

// A drive without a folder: shown for repair, never opened.
bool no_folder(const char *path)
{
#ifdef PC_LAUNCHER_TEST
    if (const char *windows = SDL_getenv("MML_LAUNCHER_TEST_WINDOWS"); windows && *windows)
        return pc_path_drive_relative(path);
#endif
    return pc_user_path_no_folder(path) != 0;
}

// Where a file list opens: the folder of the field's present file, else the settings folder.
fs::path browse_directory(const char *current, const char *config_path)
{
    std::error_code ec;
    auto base = config_path && *config_path ? fs::path(config_path).parent_path() : fs::path();
    if (base.empty())
        base = fs::current_path(ec);
    if (current[0] && !no_folder(current)) {
        auto parent = (base / current).parent_path();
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
    bool cards = false;    // lists memory cards, not disc images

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
            else if ((cards ? is_card(*it) : is_disc(it->path())) && it->is_regular_file(stat_error))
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

enum class Target {
    Disc, Display, Audio, Controls, Cards, Advanced, Browse, DiscFile,
    ScaleUp, Fullscreen, Filter, Fit, Monitor, Latency, Volume, Mute,
    Key, Pad, KeyDefault, ResetAll, Card1, Card2, Card2Path, Renderer, Software, Skip,
    Start, Quit, Escape, Close, QuitEvent, ReleaseDialog, CaptureKey, CaptureF11, CapturePad,
    BrowseCard1, BrowseCard2, CardFile, BrowseUp, Press, Count
};

// Demo scripts drive real ImGui mouse/key input over multiple frames. Widget rectangles are
// collected only to locate controls independently of fonts, DPI and window geometry.
class Script {
public:
    Script()
    {
#ifdef PC_LAUNCHER_TEST
        const char *mode = SDL_getenv("MML_LAUNCHER_TEST");
        if (!mode)
            return;
        if (std::strcmp(mode, "all-pages") == 0)
            steps = {Target::Browse, Target::DiscFile, Target::Display, Target::ScaleUp, Target::Fullscreen,
                     Target::Filter, Target::Fit, Target::Monitor, Target::Audio, Target::Latency, Target::Volume,
                     Target::Mute, Target::Controls, Target::ResetAll, Target::Key, Target::CaptureKey,
                     Target::KeyDefault, Target::Key, Target::CaptureKey, Target::Pad, Target::CapturePad,
                     Target::Cards, Target::Card1, Target::Card2, Target::Card2Path,
                     Target::Advanced, Target::Renderer, Target::Software, Target::Skip, Target::Start};
        else if (std::strcmp(mode, "bindings") == 0)
            steps = {Target::Controls, Target::Quit};
        else if (std::strcmp(mode, "swap") == 0)
            steps = {Target::Controls, Target::Key, Target::CaptureKey, Target::Pad, Target::CapturePad, Target::Start};
        else if (std::strcmp(mode, "swap-reset") == 0)
            steps = {Target::Controls, Target::Key, Target::CaptureKey, Target::KeyDefault, Target::Start};
        else if (std::strcmp(mode, "refused") == 0)
            steps = {Target::Controls, Target::Key, Target::CaptureF11, Target::Start};
        else if (std::strcmp(mode, "browse-start") == 0)
            steps = {Target::Browse, Target::DiscFile, Target::Start};
        else if (std::strcmp(mode, "bad-disc") == 0)
            steps = {Target::Start, Target::Quit};
        else if (std::strcmp(mode, "repair-card") == 0)
            steps = {Target::Start, Target::Cards, Target::Card1, Target::Start};
        else if (std::strcmp(mode, "start") == 0)
            steps = {Target::Start};
        else if (std::strcmp(mode, "start-twice") == 0)
            steps = {Target::Start, Target::Start};
        else if (std::strcmp(mode, "browse-start-twice") == 0)
            steps = {Target::Browse, Target::DiscFile, Target::Start, Target::Start};
        else if (std::strcmp(mode, "pending-dialog") == 0)
            steps = {Target::Browse, Target::Quit, Target::Escape, Target::Close, Target::ReleaseDialog, Target::Quit};
        else if (std::strcmp(mode, "pending-dialog-quit") == 0)
            steps = {Target::Browse, Target::QuitEvent};
        else if (std::strcmp(mode, "quit") == 0)
            steps = {Target::Quit};
        else if (std::strcmp(mode, "escape") == 0)
            steps = {Target::Escape};
        else if (std::strcmp(mode, "keyboard") == 0 || std::strcmp(mode, "gamepad") == 0) {
            steps = {Target::Display, Target::Start};
            navigation = std::strcmp(mode, "keyboard") == 0 ? ImGuiKey_Tab : ImGuiKey_GamepadDpadDown;
        } else if (std::strncmp(mode, "steps:", 6) == 0) {
            // "steps:Cards,BrowseCard1,CardFile,Start": any walk through the window, by mouse or, with MML_LAUNCHER_TEST_NAV=keyboard
            // or gamepad, with Tab and Enter or the d-pad and the lower face button. An unknown word or way is refused.
            static constexpr struct {
                const char *name;
                Target target;
            } names[] = {{"Disc", Target::Disc}, {"Display", Target::Display}, {"Audio", Target::Audio}, {"Controls", Target::Controls},
                         {"Cards", Target::Cards}, {"Advanced", Target::Advanced}, {"Browse", Target::Browse},
                         {"DiscFile", Target::DiscFile}, {"Card1", Target::Card1}, {"Card2", Target::Card2},
                         {"Card2Path", Target::Card2Path}, {"BrowseCard1", Target::BrowseCard1}, {"BrowseCard2", Target::BrowseCard2},
                         {"CardFile", Target::CardFile}, {"BrowseUp", Target::BrowseUp}, {"Press", Target::Press}, {"Start", Target::Start},
                         {"Quit", Target::Quit}};
            const std::string list = mode + 6;
            walk = true;
            for (size_t at = 0; at <= list.size();) {
                const size_t end = std::min(list.find(',', at), list.size());
                const std::string word = list.substr(at, end - at);
                const auto found = std::find_if(std::begin(names), std::end(names), [&word](const auto &row) { return word == row.name; });
                if (found == std::end(names)) {
                    invalid = true;
                    break;
                }
                steps.push_back(found->target);
                at = end + 1;
            }
            const char *nav = SDL_getenv("MML_LAUNCHER_TEST_NAV");
            if (nav && std::strcmp(nav, "keyboard") == 0)
                navigation = ImGuiKey_Tab;
            else if (nav && std::strcmp(nav, "gamepad") == 0) {
                navigation = ImGuiKey_GamepadDpadDown;
                smart = true;
            } else if (nav && *nav && std::strcmp(nav, "mouse") != 0)
                invalid = true;
            // Press: Enter or the lower face button on whatever holds the focus, with no move before it (where did the focus
            // go?). A mouse has no focus to press on: such a walk is refused.
            if (navigation == ImGuiKey_None && std::find(steps.begin(), steps.end(), Target::Press) != steps.end())
                invalid = true;
            // the names the card list is asked for, one per CardFile step (a folder on the way, then the file), a line each
            if (const char *pick = SDL_getenv("MML_LAUNCHER_TEST_PICK"); pick && *pick) {
                const std::string all = pick;
                for (size_t at = 0; at <= all.size();) {
                    const size_t end = std::min(all.find('\n', at), all.size());
                    picks.push_back(all.substr(at, end - at));
                    at = end + 1;
                }
            }
            if (const char *text = SDL_getenv("MML_LAUNCHER_TEST_TYPE"); text && *text)
                typed = text;
            limit = 1500;
        } else
            invalid = true;
#endif
    }

    ~Script()
    {
        if (joystick)
            SDL_CloseJoystick(joystick);
        if (joystick_id)
            SDL_DetachVirtualJoystick(joystick_id);
    }

    bool attach_gamepad()
    {
        if (navigation != ImGuiKey_GamepadDpadDown)
            return true;
        SDL_VirtualJoystickDesc desc;
        SDL_INIT_INTERFACE(&desc);
        desc.type = SDL_JOYSTICK_TYPE_GAMEPAD;
        desc.naxes = SDL_GAMEPAD_AXIS_COUNT;
        desc.nbuttons = SDL_GAMEPAD_BUTTON_COUNT;
        desc.name = "Launcher test gamepad";
        joystick_id = SDL_AttachVirtualJoystick(&desc);
        if (!joystick_id)
            return false;
        joystick = SDL_OpenJoystick(joystick_id);
        return joystick != nullptr;
    }

    bool has_virtual_gamepad() const { return joystick != nullptr; }

    // When the picture of a test run is taken: the first frame, or, for a `steps:` walk, the fifth frame after its last step (the page
    // as the walk left it). A walk that cannot arrive still ends at its frame limit.
    bool picture_due()
    {
        if (!walk)
            return true;
        return step >= steps.size() && ++after >= 5;
    }

    void send_sdl(SDL_Window *window, Target target)
    {
        SDL_Event event{};
        if (target == Target::CaptureKey || target == Target::CaptureF11) {
            event.type = SDL_EVENT_KEY_DOWN;
            event.key.windowID = SDL_GetWindowID(window);
            event.key.scancode = target == Target::CaptureKey ? SDL_SCANCODE_K : SDL_SCANCODE_F11;
            event.key.key = target == Target::CaptureKey ? SDLK_K : SDLK_F11;
        } else if (target == Target::Close) {
            event.type = SDL_EVENT_WINDOW_CLOSE_REQUESTED;
            event.window.windowID = SDL_GetWindowID(window);
        } else if (target == Target::QuitEvent) {
            event.type = SDL_EVENT_QUIT;
        } else {
            event.type = SDL_EVENT_GAMEPAD_BUTTON_DOWN;
            event.gbutton.button = SDL_GAMEPAD_BUTTON_NORTH;
        }
        SDL_PushEvent(&event);
    }

    bool begin_frame(ImGuiIO &io, SDL_Window *window, const std::shared_ptr<Dialog> &dialog)
    {
        if (steps.empty())
            return true;
        ++frames;
        if (step < steps.size()) {
            const Target target = steps[step];
            const auto &point = points[static_cast<size_t>(target)];
            if (target == Target::Escape) {
                io.AddKeyEvent(ImGuiKey_Escape, true);
                ++step;
            } else if (target == Target::QuitEvent) {
                if (dialog && dialog->result == DialogResult::Waiting) {
                    send_sdl(window, target);
                    ++step;
                }
            } else if (target == Target::ReleaseDialog) {
                if (dialog && dialog->result == DialogResult::Waiting) {
                    dialog->result = DialogResult::Cancelled;
#ifdef PC_LAUNCHER_TEST
                    SDL_SetEnvironmentVariable(SDL_GetEnvironment(), "MML_LAUNCHER_TEST_DIALOG_RELEASED", "1", true);
#endif
                    ++step;
                }
            } else if (target == Target::CaptureKey || target == Target::CaptureF11 || target == Target::CapturePad || target == Target::Close) {
                send_sdl(window, target);
                ++step;
            } else if (navigation != ImGuiKey_None) {
                if (held != ImGuiKey_None) {
                    if (!set_navigation_key(io, held, false))
                        return false;
                    held = ImGuiKey_None;
                    rest = smart ? 3 : 0;    // the focus a press moves is known some frames later: the next choice waits for it
                    if (activating) {
                        activating = false;
                        tried.clear();
                        trace.clear();
                        ++step;
                        if (step < steps.size() && steps[step] == Target::Press)
                            rest = 3;    // the focus a closing list hands back is set at the next picture
                    }
                } else if (rest > 0) {
                    --rest;
                } else {
                    if (point.focused || target == Target::Press) {
                        activating = true;
                        held = navigation == ImGuiKey_Tab ? ImGuiKey_Enter : ImGuiKey_GamepadFaceDown;
                    } else {
                        held = navigation;
                        if (smart)
                            held = toward(point);
                        else if (navigation == ImGuiKey_GamepadDpadDown && target == Target::Start && frames % 12 >= 8)
                            held = ImGuiKey_GamepadDpadRight;
                    }
                    if (!set_navigation_key(io, held, true))
                        return false;
                }
            } else if (phase == 0 && point.valid) {
                // A line of text that comes or goes moves the buttons: the click waits until its target was in one place for two frames.
                // Typed text reaches its field over several frames (ImGui hands a key and a character on one by one), and the line
                // under a card's field comes with the last of it: the place counts once nothing typed is still on its way.
                const bool settled = seen && point.position.x == click.x && point.position.y == click.y &&
                                     ImGui::GetCurrentContext()->InputEventsQueue.empty();
                seen = true;
                click = point.position;
                io.AddMousePosEvent(click.x, click.y);
                if (settled) {
                    seen = false;
                    ++phase;
                }
            } else if (phase == 1) {
                io.AddMousePosEvent(click.x, click.y);
                io.AddMouseButtonEvent(0, true);
                ++phase;
            } else if (phase == 2) {
                io.AddMousePosEvent(click.x, click.y);
                io.AddMouseButtonEvent(0, false);
                if (target == Target::Card1 || target == Target::Card2Path) {
                    for (const bool down : {true, false}) {    // select the old text
                        io.AddKeyEvent(ImGuiMod_Ctrl, down);
                        io.AddKeyEvent(ImGuiKey_A, down);
                    }
                    io.AddInputCharactersUTF8(!typed.empty() ? typed.c_str() : target == Target::Card1 ? "first.mcd" : "second.mcd");
                }
                phase = 0;
                ++step;
            }
        }
        points.fill({});
        return true;
    }

    void track(Target target)
    {
        if (steps.empty() || !ImGui::IsItemVisible())
            return;
#ifdef PC_LAUNCHER_TEST
        if (target == Target::Browse || target == Target::Start || target == Target::Quit)
            pc_launcher_test_button(target == Target::Browse ? "Browse" : target == Target::Start ? "Start" : "Quit");
#endif
        const auto min = ImGui::GetItemRectMin();
        const auto max = ImGui::GetItemRectMax();
        points[static_cast<size_t>(target)] = {{(min.x + max.x) / 2, (min.y + max.y) / 2}, true, ImGui::IsItemFocused(), min.y, max.y};
    }

    struct Point {
        ImVec2 position;
        bool valid;
        bool focused;
        float top, bottom;
    };

    bool expired() const { return frames >= limit || lost; }
    bool active() const { return !steps.empty(); }
    bool invalid = false;

    // Where a script stopped, for the message of one that ran out of frames.
    // For a gamepad walk also its last presses, each as key@place of the focus: the way it went is the first thing to know.
    std::string where() const
    {
        return "at step " + std::to_string(step + 1) + " of " + std::to_string(steps.size()) + (trace.empty() ? "" : "; the last presses:" + trace);
    }

    // The card list's entry of this name is the one the next CardFile step takes (every file, when no names were given).
    bool wants(const std::string &name, bool directory) const
    {
        return picks.empty() ? !directory : taken < picks.size() && picks[taken] == name;
    }

    void took(const std::string &name)
    {
        if (taken < picks.size() && picks[taken] == name)
            ++taken;
    }

private:
    // The d-pad press that leads from the focused item to the target. A sideways press only reaches an item whose middle band
    // (the 20% to 80% of its height that ImGui's scoring compares) overlaps the focused item's, so: sideways when the bands
    // overlap, else up or down toward the target; then the other axis, then the two ways back. A press already made from this
    // item in this step is not made again while another is left: a press that moved nothing, and two items on either side of the
    // target's line, both end there. Down while nothing is focused or the target is out of view.
    ImGuiKey toward(const Point &point)
    {
        const ImGuiContext &g = *ImGui::GetCurrentContext();
        if (!g.NavWindow || !g.NavId || !point.valid)
            return ImGuiKey_GamepadDpadDown;
        const ImRect focus = ImGui::WindowRectRelToAbs(g.NavWindow, g.NavWindow->NavRectRel[g.NavLayer]);
        const bool above = point.position.y < focus.GetCenter().y, left = point.position.x < focus.GetCenter().x;
        const ImGuiKey vertical = above ? ImGuiKey_GamepadDpadUp : ImGuiKey_GamepadDpadDown;
        const ImGuiKey back = above ? ImGuiKey_GamepadDpadDown : ImGuiKey_GamepadDpadUp;
        const ImGuiKey sideways = left ? ImGuiKey_GamepadDpadLeft : ImGuiKey_GamepadDpadRight;
        const ImGuiKey away = left ? ImGuiKey_GamepadDpadRight : ImGuiKey_GamepadDpadLeft;
        const auto band = [](float top, float bottom, float at) { return top + (bottom - top) * at; };
        const bool in_line = band(point.top, point.bottom, 0.2f) <= band(focus.Min.y, focus.Max.y, 0.8f) &&
                             band(focus.Min.y, focus.Max.y, 0.2f) <= band(point.top, point.bottom, 0.8f);
        const ImGuiKey order[] = {in_line ? sideways : vertical, in_line ? vertical : sideways, back, away};
        ImGuiKey want = ImGuiKey_None;
        for (const ImGuiKey key : order)
            if (!tried.count({g.NavId, static_cast<int>(key)})) {
                want = key;
                break;
            }
        char line[96];
        if (want == ImGuiKey_None) {
            // every press from this item was made and none led on: the walk says so now, with the whole way it went
            std::snprintf(line, sizeof(line), " no press left@%.0f,%.0f for %.0f,%.0f", focus.GetCenter().x, focus.GetCenter().y,
                          point.position.x, point.position.y);
            trace += line;
            lost = true;
            return order[0];
        }
        tried.insert({g.NavId, static_cast<int>(want)});
        std::snprintf(line, sizeof(line), " %s@%.0f,%.0f", want == ImGuiKey_GamepadDpadUp ? "up" : want == ImGuiKey_GamepadDpadDown ? "down" :
                      want == ImGuiKey_GamepadDpadLeft ? "left" : "right", focus.GetCenter().x, focus.GetCenter().y);
        trace += line;
        return want;
    }

    bool set_navigation_key(ImGuiIO &io, ImGuiKey key, bool down)
    {
        switch (key) {
        case ImGuiKey_GamepadDpadDown:
            return SDL_SetJoystickVirtualButton(joystick, SDL_GAMEPAD_BUTTON_DPAD_DOWN, down);
        case ImGuiKey_GamepadDpadRight:
            return SDL_SetJoystickVirtualButton(joystick, SDL_GAMEPAD_BUTTON_DPAD_RIGHT, down);
        case ImGuiKey_GamepadDpadUp:
            return SDL_SetJoystickVirtualButton(joystick, SDL_GAMEPAD_BUTTON_DPAD_UP, down);
        case ImGuiKey_GamepadDpadLeft:
            return SDL_SetJoystickVirtualButton(joystick, SDL_GAMEPAD_BUTTON_DPAD_LEFT, down);
        case ImGuiKey_GamepadFaceDown:
            return SDL_SetJoystickVirtualButton(joystick, SDL_GAMEPAD_BUTTON_SOUTH, down);
        default:
            io.AddKeyEvent(key, down);
            return true;
        }
    }

    std::array<Point, static_cast<size_t>(Target::Count)> points{};
    std::vector<Target> steps;
    size_t step = 0;
    int phase = 0;
    int frames = 0;
    ImVec2 click{};
    bool seen = false;      // click holds the target's place of the frame before
    ImGuiKey navigation = ImGuiKey_None, held = ImGuiKey_None;
    bool activating = false;
    bool smart = false;     // the gamepad walk finds its own way (toward)
    bool walk = false;      // a `steps:` walk
    int after = 0;          // frames since its last step, once a picture waits for them
    int rest = 0;
    std::set<std::pair<ImGuiID, int>> tried;    // the presses made in this step, each with the item it was made from
    std::string trace;      // the presses of this step
    bool lost = false;      // the gamepad walk has no press left to try
    int limit = 240;        // frames a script may take
    std::vector<std::string> picks;
    size_t taken = 0;
    std::string typed;
    SDL_JoystickID joystick_id = 0;
    SDL_Joystick *joystick = nullptr;
};

void text_wrapped(const char *text)
{
    ImGui::PushTextWrapPos();
    ImGui::TextUnformatted(text);
    ImGui::PopTextWrapPos();
}

class Shell {
public:
    Shell(PcUserConfig &config, const char *config_path, unsigned cards, const std::string &notice)
        : config(config), config_path(config_path), cards(cards), notice(notice)
    {
        check_disc();
        check_card(0);
        check_card(1);
        pc_bindings_open(&config);
    }

    // The banner replaces the text heading; null keeps the heading.
    void set_banner(SDL_Texture *texture, int width, int height)
    {
        banner = texture;
        banner_size = ImVec2(static_cast<float>(width), static_cast<float>(height));
    }

    bool closing_allowed() const { return !dialog; }
    const std::shared_ptr<Dialog> &pending_dialog() const { return dialog; }

    // Consume captured input before the ImGui backend can use it for navigation.
    bool capture_event(const SDL_Event &event)
    {
        if (capture < 0)
            return false;
        int input = 0;    // as pc_bindings_take has it
        if (event.type == SDL_EVENT_KEY_DOWN && event.key.scancode == SDL_SCANCODE_ESCAPE) {
            capture = -1;
            return true;
        }
        if (!capture_pad && event.type == SDL_EVENT_KEY_DOWN && !event.key.repeat)
            input = event.key.scancode;
        if (capture_pad && event.type == SDL_EVENT_GAMEPAD_BUTTON_DOWN)
            input = event.gbutton.button + 1;
        if (capture_pad && event.type == SDL_EVENT_GAMEPAD_AXIS_MOTION && event.gaxis.value >= (SDL_JOYSTICK_AXIS_MAX / 2 + 1)) {
            if (event.gaxis.axis == SDL_GAMEPAD_AXIS_LEFT_TRIGGER) input = SDL_GAMEPAD_BUTTON_COUNT + 1;
            if (event.gaxis.axis == SDL_GAMEPAD_AXIS_RIGHT_TRIGGER) input = SDL_GAMEPAD_BUTTON_COUNT + 2;
        }
        if (input) {
            pc_bindings_take(capture, capture_pad, input);
            said = pc_bindings_message();    // refused, or swapped with another button
            capture = -1;
            return true;
        }
        return false;
    }

    int draw(SDL_Window *window, Script &script)
    {
        if (dialog) {
            const auto result = dialog->result.load(std::memory_order_acquire);
            if (result == DialogResult::Selected)
                take(dialog->path);
            else if (result == DialogResult::Unavailable)
                open_browser();
            else if (result == DialogResult::PathTooLong)
                (pick == Pick::Disc ? message : card_message) = "The selected path is too long.";
            if (result != DialogResult::Waiting)
                dialog.reset();
        }

        const auto *viewport = ImGui::GetMainViewport();
        ImGui::SetNextWindowPos(viewport->WorkPos);
        ImGui::SetNextWindowSize(viewport->WorkSize);
        ImGui::Begin("Launcher", nullptr, ImGuiWindowFlags_NoDecoration | ImGuiWindowFlags_NoSavedSettings);
        // Keep a refusal visible even at the minimum window size with large text.
        const bool refusal = (viewport->WorkSize.y < 600 || ImGui::GetFontSize() > 22) &&
                             page == Page::Disc && config.disc[0] && !disc_valid;
        // A wrapped name or a second warning can push the whole row below the window.
        // Scroll the details above it when the text takes more than half the available height.
        const auto room = ImGui::GetContentRegionAvail();
        const bool long_refusal = refusal && (!save_error.empty() ||
            ImGui::CalcTextSize(disc_status.c_str(), nullptr, false, room.x).y > room.y / 2);
        if (long_refusal)
            ImGui::BeginChild("Disc details", ImVec2(0, -ImGui::GetFrameHeightWithSpacing()), ImGuiChildFlags_NavFlattened);
        if (refusal)
            text_wrapped(disc_status.c_str());
        else
            draw_heading();
        ImGui::Spacing();
        ImGui::Separator();
        ImGui::Spacing();

        const float unit = ImGui::GetFontSize();
        // The line above Start may wrap (a settings notice names a path): the pages give way to all of it, so Start stays in view.
        // What the start had to say about the settings stays above Start; a refusal of this window comes under it.
        // While the built-in file list is open it has the room: under two or three lines of text it would have no row left to click.
        float said_height = 0;
        const bool say = !browser.shown;
        const std::string *const start_lines[] = {&notice, &save_error};
        for (const std::string *line : start_lines)
            if (say && !line->empty())
                said_height += ImGui::CalcTextSize(line->c_str(), nullptr, false, ImGui::GetContentRegionAvail().x).y +
                               ImGui::GetStyle().ItemSpacing.y;
        const auto footer = ImGui::GetFrameHeightWithSpacing() + 2 * ImGui::GetStyle().ItemSpacing.y + said_height;
        const float height = std::max(unit, ImGui::GetContentRegionAvail().y - footer);
        // A row of the list reaches half an item spacing past its place, left and above. In a child without padding that is outside
        // the child's inner area, and ImGui then starts a gamepad's move from "no item" there: Right found the row itself, and no
        // d-pad press led from the page names into a page. The padding takes the overhang in.
        // ImGui keeps the height a sideways move started from, measured in the list it left, and uses it for the next sideways move in
        // the list it reached. The page names and a page's fields do not start at the same height, so a d-pad's Right from a page
        // name to a card's field and Right again missed Browse by two pixels. The kept place is dropped when the focus changes lists.
        if (const ImGuiWindow *focused = ImGui::GetCurrentContext()->NavWindow) {
            if (focused->ID != nav_list) {
                ImGui::NavClearPreferredPosForAxis(ImGuiAxis_X);
                ImGui::NavClearPreferredPosForAxis(ImGuiAxis_Y);
                nav_list = focused->ID;
            }
        }
        const ImVec2 spacing = ImGui::GetStyle().ItemSpacing;
        ImGui::PushStyleVar(ImGuiStyleVar_WindowPadding, ImVec2(std::floor(spacing.x * 0.5f), std::floor(spacing.y * 0.5f)));
        ImGui::BeginChild("Pages", ImVec2(unit * 10, height), ImGuiChildFlags_NavFlattened | ImGuiChildFlags_AlwaysUseWindowPadding);
        ImGui::PopStyleVar();
        for (size_t i = 0; i < std::size(pages); ++i) {
            if (ImGui::Selectable(pages[i], page == static_cast<Page>(i), 0, ImVec2(0, unit * 1.65f))) {
                page = static_cast<Page>(i);
                capture = -1;
                said.clear();
                browser.shown = false;    // a file list belongs to the page that opened it
                refocus = Refocus::None;
            }
            script.track(static_cast<Target>(i));
        }
        ImGui::EndChild();
        ImGui::SameLine();
        ImGui::BeginChild("Settings", ImVec2(0, height), ImGuiChildFlags_Borders | ImGuiChildFlags_NavFlattened);
        switch (page) {
        case Page::Disc: draw_disc(window, script, refusal); break;
        case Page::Display: draw_display(script); break;
        case Page::Audio: draw_audio(script); break;
        case Page::Controls: draw_controls(script); break;
        case Page::Cards: draw_cards(window, script); break;
        case Page::Advanced: draw_advanced(script); break;
        }
#ifdef PC_LAUNCHER_TEST
        // the most any page has overflowed its area so far, in pixels (0: every page fits without scrolling)
        overflow = std::max(overflow, static_cast<int>(ImGui::GetScrollMaxY() + 0.5f));
        SDL_SetEnvironmentVariable(SDL_GetEnvironment(), "MML_LAUNCHER_TEST_OVERFLOW", std::to_string(overflow).c_str(), true);
#endif
        ImGui::EndChild();

        ImGui::Separator();
        if (say && !notice.empty()) {
            text_wrapped(notice.c_str());
#ifdef PC_LAUNCHER_TEST
            SDL_SetEnvironmentVariable(SDL_GetEnvironment(), "MML_LAUNCHER_TEST_NOTICE", notice.c_str(), true);
#endif
        }
        if (say && !save_error.empty())
            text_wrapped(save_error.c_str());
#ifdef PC_LAUNCHER_TEST
        SDL_SetEnvironmentVariable(SDL_GetEnvironment(), "MML_LAUNCHER_TEST_DISC_STATUS",
                                   (std::string(page == Page::Disc ? "disc page: " : "another page: ") + disc_status).c_str(), true);
        // what the Memory cards page says under each field ("refused: " before a card that cannot be used), and under both
        SDL_SetEnvironmentVariable(SDL_GetEnvironment(), "MML_LAUNCHER_TEST_NOTE1", shown_note(0).c_str(), true);
        SDL_SetEnvironmentVariable(SDL_GetEnvironment(), "MML_LAUNCHER_TEST_NOTE2", shown_note(1).c_str(), true);
        SDL_SetEnvironmentVariable(SDL_GetEnvironment(), "MML_LAUNCHER_TEST_CARD_MESSAGE", card_message.c_str(), true);
#endif
        // A long refusal can leave too little space to reach Browse in the settings pane.
        if (long_refusal)
            ImGui::EndChild();
        float button_width = unit * 5;
        if (refusal && page == Page::Disc) {
            ImGui::BeginDisabled(dialog != nullptr);
            draw_browse(window, script, Pick::Disc);
            ImGui::EndDisabled();
            ImGui::SameLine();
            const float remaining = ImGui::GetContentRegionAvail().x - ImGui::GetStyle().ItemSpacing.x;
            button_width = std::min(button_width, remaining / 2);
        }
        const float buttons_width = 2 * button_width + ImGui::GetStyle().ItemSpacing.x;
        ImGui::SetCursorPosX(ImGui::GetCursorPosX() + std::max(0.0f, ImGui::GetContentRegionAvail().x - buttons_width));
        ImGui::BeginDisabled(dialog != nullptr || !disc_valid || capture >= 0 ||
                             (uses_card(0) && no_folder(config.card1)) || (uses_card(1) && no_folder(config.card2_path)));
        const bool start = ImGui::Button("Start", ImVec2(button_width, 0));
        script.track(Target::Start);
#ifdef PC_LAUNCHER_TEST
        // whether a player can press Start, and the line under the notice: for a script that did not get its answer
        SDL_SetEnvironmentVariable(SDL_GetEnvironment(), "MML_LAUNCHER_TEST_START",
                                   !ImGui::IsItemVisible() ? "out of view" : disc_valid ? "in view" : "in view, off", true);
        SDL_SetEnvironmentVariable(SDL_GetEnvironment(), "MML_LAUNCHER_TEST_SAID", say ? save_error.c_str() : "", true);
#endif
        ImGui::EndDisabled();
        ImGui::SameLine();
        ImGui::BeginDisabled(dialog != nullptr);
        const bool quit = ImGui::Button("Quit", ImVec2(button_width, 0));
        script.track(Target::Quit);
        ImGui::EndDisabled();
        ImGui::End();
        if (quit || (!dialog && capture < 0 && ImGui::IsKeyPressed(ImGuiKey_Escape, false)))
            return PC_LAUNCHER_QUIT;
        if (start) {
            // A selected image can be replaced after validation while the launcher is open.
            check_disc();
            if (disc_valid) {
                PcUserConfig saved = config;
                pc_user_config_add_recent(&saved, saved.disc);
                char error[512];
                if ((uses_card(0) && pc_user_card_unsure(&config, 0, error, sizeof(error))) ||
                    (uses_card(1) && pc_user_card_unsure(&config, 1, error, sizeof(error)))) {
                    save_error = error;
                    page = Page::Cards;
                    return running;
                }
                // A card file can change while the window is open: looked at again, as the disc is.
                for (int slot = 0; slot < 2; ++slot) {
                    check_card(slot);
                    if (uses_card(slot) && card_refused[slot]) {
                        save_error = std::string(slot ? "Card 2: " : "Card 1: ") + card_note[slot];
                        page = Page::Cards;
                        browser.shown = false;
                        return running;
                    }
                }
                if (config_path &&
                    ((config.card1[0] && !no_folder(config.card1) && pc_user_disc_path(config_path, config.card1, saved.card1, sizeof(saved.card1)) != 0) ||
                     (config.card2_path[0] && !no_folder(config.card2_path) &&
                      pc_user_disc_path(config_path, config.card2_path, saved.card2_path, sizeof(saved.card2_path)) != 0))) {
                    save_error = "A memory card path is too long or cannot be resolved.";
                    page = Page::Cards;
                    return running;
                }
                // Settings that cannot be saved are said once; the second Start plays with them as they are.
                if (!config_path || unsaved_said || pc_user_config_save(config_path, &saved, error, sizeof(error)) == 0) {
                    config = saved;
                    return PC_LAUNCHER_START;
                }
                unsaved_said = true;
                save_error = std::string("These settings could not be saved (") + error + "). Press Start again to play without saving them.";
#ifdef PC_LAUNCHER_TEST
                SDL_SetEnvironmentVariable(SDL_GetEnvironment(), "MML_LAUNCHER_TEST_UNSAVED", save_error.c_str(), true);
                SDL_SetEnvironmentVariable(SDL_GetEnvironment(), "MML_LAUNCHER_TEST_SAVE_ERROR", error, true);
#endif
            } else {
                save_error = disc_status;
                page = Page::Disc;
            }
        }
        return running;
    }

    static constexpr int running = 2;

private:
    // The run takes this card from the settings.
    bool uses_card(int slot) const { return (cards >> slot & 1) != 0 && (slot == 0 || config.card2); }

    void check_disc()
    {
        disc_valid = false;
        if (no_folder(config.disc)) {
            disc_status = "This path " PC_USER_NO_FOLDER ". Choose the disc again.";
            return;
        }
        if (!config.disc[0]) {
            disc_status = "Select a CHD, CUE or PBP image.";
            return;
        }
#ifdef PC_LAUNCHER_TEST
        // The scripted UI tests use a one-byte, invented disc fixture. Wrong-disc tests
        // still run the real checker, and the separate CD test verifies the fingerprint.
        if (const char *fixture = SDL_getenv("MML_LAUNCHER_TEST_DISC"); fixture && std::strcmp(fixture, config.disc) == 0) {
            disc_valid = true;
            disc_status = "Mega Man Legends (USA) disc verified.";
            return;
        }
#endif
        char error[512];
        disc_valid = pc_user_disc_check(config.disc, error, sizeof(error)) == 0;
        disc_status = disc_valid ? "Mega Man Legends (USA) disc verified." : error;
    }

    void set_disc(const char *path)
    {
        if (!fits_disc_field(path)) {
            message = "The selected path is too long.";
            return;
        }
        if (!is_disc(path)) {
            message = "Extract archives first. Choose the .cue, .chd or .pbp, not a BIN or ISO.";
            return;
        }
        std::strcpy(config.disc, path);
        check_disc();
        save_error.clear();
        message.clear();
        browser.shown = false;
    }

    enum class Pick { Disc, Card1, Card2 };    // the field a file is being chosen for

    const char *field(Pick which) const { return which == Pick::Disc ? config.disc : which == Pick::Card1 ? config.card1 : config.card2_path; }

    // The built-in file list, for the field being chosen.
    void open_browser()
    {
        browser.cards = pick != Pick::Disc;
        browser.open(browse_directory(field(pick), config_path));
        refocus = Refocus::List;
    }

    // A chosen file goes into its field and is checked there, as a typed path is.
    void take(const char *path)
    {
        if (pick == Pick::Disc) {
            set_disc(path);
            if (!browser.shown)
                refocus = Refocus::Field;
            return;
        }
        const int slot = pick == Pick::Card1 ? 0 : 1;
        if (std::strlen(path) >= sizeof(config.card1)) {
            card_message = "The selected path is too long.";
            return;
        }
        std::strcpy(slot == 0 ? config.card1 : config.card2_path, path);
        check_card(slot);
        save_error.clear();
        card_message.clear();
        browser.shown = false;
        refocus = Refocus::Field;
    }

    // The one look at a card's path (card_look.h), for a typed path and a chosen file alike. An empty field is the default card; a
    // path without a folder has its own line (card_status). A path beside the settings file is looked at where Start will put it.
    void check_card(int slot)
    {
        const char *path = slot == 0 ? config.card1 : config.card2_path;
        card_note[slot].clear();
        card_refused[slot] = false;
        if (!path[0] || no_folder(path))
            return;
        char resolved[sizeof(config.card1)];
        if (config_path && pc_user_disc_path(config_path, path, resolved, sizeof(resolved)) == 0)
            path = resolved;
        PcCardLook look;
        pc_card_look(path, &look);
        card_note[slot] = look.text;
        card_refused[slot] = pc_card_look_refused(&look) != 0;
    }

#ifdef PC_LAUNCHER_TEST
    std::string shown_note(int slot) const { return (card_refused[slot] ? "refused: " : "") + card_note[slot]; }
#endif

    void draw_browse(SDL_Window *window, Script &script, Pick which)
    {
        static constexpr const char *labels[] = {"Browse", "Browse##card1", "Browse##card2"};
        if (ImGui::Button(labels[static_cast<int>(which)])) {
            pick = which;
            (which == Pick::Disc ? message : card_message).clear();
            const auto directory = browse_directory(field(which), config_path);
#ifdef PC_LAUNCHER_TEST
            const char *fallback = SDL_getenv("MML_LAUNCHER_FALLBACK");
#else
            const char *fallback = nullptr;
#endif
            if (fallback && std::strcmp(fallback, "1") == 0) {
                open_browser();
            } else {
                static constexpr SDL_DialogFileFilter disc_filters[] = {{"Disc images", "chd;cue;pbp"}, {"CHD", "chd"}, {"CUE", "cue"}, {"PBP", "pbp"}};
                // the foreign formats too: choosing one says what to do with it
                static constexpr SDL_DialogFileFilter card_filters[] = {{"Memory cards", "mcd;mcr;mc;bin;gme;vmp;psv"}, {"All files", "*"}};
                const SDL_DialogFileFilter *filters = which == Pick::Disc ? disc_filters : card_filters;
                const int count = static_cast<int>(which == Pick::Disc ? std::size(disc_filters) : std::size(card_filters));
                dialog = std::make_shared<Dialog>(directory);
#ifdef PC_LAUNCHER_TEST
                const char *mode = SDL_getenv("MML_LAUNCHER_TEST");
                if (!mode || (std::strcmp(mode, "pending-dialog") != 0 &&
                              std::strcmp(mode, "pending-dialog-quit") != 0))
#endif
                SDL_ShowOpenFileDialog(receive_dialog, new std::shared_ptr<Dialog>(dialog), window,
                                       filters, count, dialog->location.c_str(), false);
            }
        }
        if (refocus == Refocus::Field && pick == which && !browser.shown) {
            ImGui::FocusItem();    // the list is closed: keys and a gamepad go on from the button that opened it
            refocus = Refocus::None;
        }
        script.track(which == Pick::Disc ? Target::Browse : which == Pick::Card1 ? Target::BrowseCard1 : Target::BrowseCard2);
    }

    void draw_disc(SDL_Window *window, Script &script, bool refusal)
    {
        ImGui::TextUnformatted("Disc image");
        if (config.disc[0])
            text_wrapped(config.disc);
        if (!refusal) text_wrapped(disc_status.c_str());
#ifdef PC_LAUNCHER_TEST
        const char *bad = SDL_getenv("MML_LAUNCHER_TEST_EXPECT_BAD"); // the text the player must read
        if (script.active() && bad && *bad && !disc_valid && disc_status.find(bad) != std::string::npos)
            SDL_SetEnvironmentVariable(SDL_GetEnvironment(), "MML_LAUNCHER_TEST_SAW_BAD", "1", true);
#endif
        ImGui::BeginDisabled(dialog != nullptr);
        if (!refusal)
            draw_browse(window, script, Pick::Disc);
        if (!browser.shown && config.recent[0][0]) {
            if (ImGui::BeginCombo("Recent discs", "Choose a recent image")) {
                for (const auto &recent : config.recent) {
                    if (!recent[0])
                        break;
                    // User paths may contain the label delimiter ##.
                    ImGui::PushID(recent);
                    if (ImGui::Selectable("##recent"))
                        set_disc(recent);
                    ImGui::GetWindowDrawList()->AddText(ImGui::GetItemRectMin(), ImGui::GetColorU32(ImGuiCol_Text), recent);
                    ImGui::PopID();
                }
                ImGui::EndCombo();
            }
        }
        ImGui::EndDisabled();
        if (dialog)
            ImGui::TextUnformatted("Waiting for the system file picker...");
        if (!message.empty())
            text_wrapped(message.c_str());
        if (browser.shown && !browser.cards)
            draw_browser(script);
    }

    void draw_browser(Script &script)
    {
        ImGui::Separator();
        text_wrapped(utf8(browser.directory).c_str());
        const auto parent = browser.directory.parent_path();
        ImGui::BeginDisabled(parent.empty() || parent == browser.directory);
        if (ImGui::Button("Up")) {
            browser.open(parent);
            refocus = Refocus::List;
        }
        script.track(Target::BrowseUp);
        ImGui::EndDisabled();
        ImGui::SameLine();
        if (ImGui::Button("Close")) {
            browser.shown = false;
            refocus = Refocus::Field;
            return;
        }
        // The item that had the focus is gone when the list opens, changes folder or closes, and Tab does not leave an item that
        // is no longer drawn: the focus goes to the list's first row (Close, when there is none), and back to Browse at the end.
        if (refocus == Refocus::List && browser.entries.empty()) {
            ImGui::FocusItem();
            refocus = Refocus::None;
        }

        if (!browser.error.empty())
            text_wrapped(browser.error.c_str());
        else if (browser.entries.empty())
            ImGui::TextUnformatted(browser.cards ? "No folders or memory cards here." : "No folders or disc images here.");

        Browser::Entry selected{};
        // One walk with keys or a gamepad through the buttons and the list (the page's own children are flattened the same way).
        ImGui::BeginChild("Files", ImVec2(0, 0), ImGuiChildFlags_Borders | ImGuiChildFlags_NavFlattened);
        for (const auto &entry : browser.entries) {
            const auto name = utf8(entry.path.filename()) + (entry.directory ? "/" : "");
            ImGui::PushID(utf8(entry.path).c_str());
            const auto pos = ImGui::GetCursorScreenPos();
            if (ImGui::Selectable("##file", false, 0, ImVec2(0, ImGui::GetTextLineHeight())))
                selected = entry;
            if (refocus == Refocus::List) {
                ImGui::FocusItem();
                refocus = Refocus::None;
            }
            ImGui::GetWindowDrawList()->AddText(pos, ImGui::GetColorU32(ImGuiCol_Text), name.c_str());
            if (!browser.cards) {
                if (!entry.directory)
                    script.track(Target::DiscFile);
            } else if (script.wants(utf8(entry.path.filename()), entry.directory)) {
                script.track(Target::CardFile);
            }
            ImGui::PopID();
        }
        ImGui::EndChild();
        if (!selected.path.empty())
            script.took(utf8(selected.path.filename()));
        if (selected.directory) {
            browser.open(selected.path);
            refocus = Refocus::List;
        }
        else if (!selected.path.empty())
            take(utf8(selected.path).c_str());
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
        const char *items[] = {"Nearest", "Linear"};
        for (int i = 0; i < 2; ++i) {
            ImGui::PushID(i);
            if (ImGui::RadioButton(items[i], config.filter == i))
                config.filter = static_cast<PcUserFilter>(i);
            if (i == 1) script.track(Target::Filter);
            ImGui::PopID();
            if (i == 0) ImGui::SameLine();
        }
        const char *fits[] = {"Fit 4:3", "Integer scale", "Stretch"};
        for (int i = 0; i < 3; ++i) {
            if (ImGui::RadioButton(fits[i], config.fit == i))
                config.fit = static_cast<PcUserFit>(i);
            if (i == 1) script.track(Target::Fit);
            if (i != 2) ImGui::SameLine();
        }
        int displays = 0;
        SDL_free(SDL_GetDisplays(&displays));
        number("Monitor", config.monitor, std::max(displays, config.monitor), script, Target::Monitor);
        ImGui::TextUnformatted("0 uses the primary monitor.");
    }

    static void checkbox(const char *label, int &value)
    {
        bool enabled = value != 0;
        if (ImGui::Checkbox(label, &enabled))
            value = enabled;
    }

    static void number(const char *label, int &value, int max, Script &script, Target target, int minimum = 1)
    {
        ImGui::PushID(label);
        ImGui::Text("%s: %d", label, value);
        if (ImGui::Button("-") && value > 0)
            value = value == minimum ? 0 : value - 1;
        ImGui::SameLine();
        if (ImGui::Button("+") && value < max)
            value = value == 0 ? minimum : value + 1;
        script.track(target);
        ImGui::PopID();
    }

    // The banner across the whole window width, flush with its top and side edges (outside the window
    // padding), aspect kept and never cropped: 800 px wide is 267 px tall (1600x533). It follows the
    // width on resize and never shrinks below it; a short window scrolls the page area instead. The
    // text heading without it.
    void draw_heading()
    {
        [[maybe_unused]] ImVec2 drawn(0, 0);
        if (banner) {
            const ImVec2 origin = ImGui::GetWindowPos();
            const float width = ImGui::GetWindowWidth();
            const ImVec2 size(width, width * banner_size.y / banner_size.x);
            // The window clips half its padding; the banner goes to the edges.
            ImGui::PushClipRect(origin, ImVec2(origin.x + size.x, origin.y + size.y), false);
            ImGui::SetCursorScreenPos(origin);
            ImGui::Image(ImTextureRef(static_cast<ImTextureID>(reinterpret_cast<intptr_t>(banner))), size);
            drawn = ImGui::GetItemRectSize();
            ImGui::PopClipRect();
            ImGui::Dummy(ImVec2(0, ImGui::GetStyle().WindowPadding.y - ImGui::GetStyle().ItemSpacing.y));
        } else {
            ImGui::PushFont(nullptr, 22.0f);
            ImGui::TextUnformatted(PC_APP_NAME);
            ImGui::PopFont();
        }
#ifdef PC_LAUNCHER_TEST
        // "banner WxH drawn DWxDH window WW" (the image's size, the drawn size, the window width) or "text"
        const std::string heading =
            banner ? "banner " + std::to_string(static_cast<int>(banner_size.x)) + "x" +
                         std::to_string(static_cast<int>(banner_size.y)) + " drawn " +
                         std::to_string(static_cast<int>(drawn.x)) + "x" + std::to_string(static_cast<int>(drawn.y)) +
                         " window " + std::to_string(static_cast<int>(ImGui::GetWindowWidth()))
                   : "text";
        SDL_SetEnvironmentVariable(SDL_GetEnvironment(), "MML_LAUNCHER_TEST_HEADING", heading.c_str(), true);
#endif
    }

    void draw_audio(Script &script)
    {
        ImGui::TextUnformatted("Leave latency at 0 to use the audio backend default.");
        number("Latency (ms)", config.audio_latency, 180, script, Target::Latency, 20);
        number("Volume (%)", config.volume, 100, script, Target::Volume);
        checkbox("Mute", config.mute);
        script.track(Target::Mute);
    }

    void binding(int row, bool pad, Script &script)
    {
        std::string label = capture == row && capture_pad == pad ? "Press input..." : pc_bindings_shown(row, pad);
#ifdef PC_LAUNCHER_TEST
        drawn += std::string(pad ? "gamepad." : "keyboard.") + pc_user_button_name(row) + "=" + label + "\n";
#endif
        ImGui::PushID(pad);
        const float reset_width = ImGui::CalcTextSize("Reset").x + 2 * ImGui::GetStyle().FramePadding.x;
        const float width = std::max(ImGui::GetFontSize() * 2,
                                     ImGui::GetContentRegionAvail().x - reset_width - ImGui::GetStyle().ItemSpacing.x);
        if (ImGui::Button((label + "###binding").c_str(), ImVec2(width, 0))) {
            capture = row;
            capture_pad = pad;
            said.clear();
        }
        if (row == 0)
            script.track(pad ? Target::Pad : Target::Key);
        ImGui::SameLine();
        if (ImGui::SmallButton("Reset")) {
            pc_bindings_put_back(row, pad);
            said = pc_bindings_message();
        }
        if (row == 0 && !pad)
            script.track(Target::KeyDefault);
        ImGui::PopID();
    }

    void draw_controls(Script &script)
    {
        ImGui::TextUnformatted(capture >= 0     ? "Press a new input or Esc to cancel."
                               : !said.empty() ? said.c_str()
                                               : "Select a binding to capture an input.");
#ifdef PC_LAUNCHER_TEST
        drawn = "message=" + said + "\n";
#endif
        if (ImGui::Button("Reset all bindings")) {
            pc_bindings_put_back_all();
            said.clear();
            capture = -1;
        }
        script.track(Target::ResetAll);
        if (ImGui::BeginTable("Bindings", 3, ImGuiTableFlags_BordersInnerH | ImGuiTableFlags_ScrollY, ImVec2(0, 0))) {
            ImGui::TableSetupColumn("Button", ImGuiTableColumnFlags_WidthFixed);
            ImGui::TableSetupColumn("Keyboard");
            ImGui::TableSetupColumn("Gamepad");
            ImGui::TableSetupScrollFreeze(0, 1);
            ImGui::TableHeadersRow();
            for (int row = 0; row < PC_USER_BUTTONS; ++row) {
                ImGui::PushID(row);
                ImGui::TableNextRow();
                ImGui::TableNextColumn();
                ImGui::TextUnformatted(pc_user_button_name(row));
                ImGui::TableNextColumn();
                binding(row, false, script);
                ImGui::TableNextColumn();
                binding(row, true, script);
                ImGui::PopID();
            }
            ImGui::EndTable();
        }
#ifdef PC_LAUNCHER_TEST
        SDL_SetEnvironmentVariable(SDL_GetEnvironment(), "MML_LAUNCHER_TEST_BINDINGS", drawn.c_str(), true);
#endif
    }

    void card_status(const char *path)
    {
        if (!no_folder(path))
            return;
        text_wrapped("This path " PC_USER_NO_FOLDER ".");
#ifdef PC_LAUNCHER_TEST
        SDL_SetEnvironmentVariable(SDL_GetEnvironment(), "MML_LAUNCHER_TEST_SAW_BAD", "1", true);
#endif
    }

    // A card's path, Browse beside it, and under them what the look at that path says (check_card).
    void card_row(SDL_Window *window, Script &script, int slot)
    {
        char *path = slot == 0 ? config.card1 : config.card2_path;
        const char *label = slot == 0 ? "Card 1" : "Card 2";
        const auto &style = ImGui::GetStyle();
        const float browse = ImGui::CalcTextSize("Browse").x + 2 * style.FramePadding.x;
        const float width = ImGui::GetContentRegionAvail().x - ImGui::CalcTextSize(label).x - style.ItemInnerSpacing.x -
                            style.ItemSpacing.x - browse;
        ImGui::SetNextItemWidth(std::max(ImGui::GetFontSize() * 6, width));
        if (ImGui::InputTextWithHint(label, "Default player card", path, sizeof(config.card1)))
            check_card(slot);
        script.track(slot == 0 ? Target::Card1 : Target::Card2Path);
        ImGui::SameLine();
        draw_browse(window, script, slot == 0 ? Pick::Card1 : Pick::Card2);
        card_status(path);
        if (!card_note[slot].empty())
            text_wrapped(card_note[slot].c_str());
    }

    void draw_cards(SDL_Window *window, Script &script)
    {
        if (browser.shown && browser.cards) {
            // the list has the page while it is open: under both fields and their lines it would have no row left to click
            ImGui::Text("Choose the file for card %d.", pick == Pick::Card2 ? 2 : 1);
            draw_browser(script);
            return;
        }
        text_wrapped("Version 2.0 plays on its own copy of a card. At the first start it copies the file named here to NAME-2.0 "
                     "beside it; the file itself is never changed.");
        ImGui::BeginDisabled(dialog != nullptr);
        card_row(window, script, 0);
        checkbox("Enable card 2", config.card2);
        script.track(Target::Card2);
        ImGui::BeginDisabled(!config.card2);
        card_row(window, script, 1);
        ImGui::EndDisabled();
        ImGui::EndDisabled();
        if (dialog)
            ImGui::TextUnformatted("Waiting for the system file picker...");
        if (!card_message.empty())
            text_wrapped(card_message.c_str());
    }

    void draw_advanced(Script &script)
    {
        const bool open = ImGui::BeginCombo("Renderer", config.renderer);
        if (!open) script.track(Target::Renderer);
        if (open) {
            if (ImGui::Selectable("auto", std::strcmp(config.renderer, "auto") == 0))
                std::strcpy(config.renderer, "auto");
            for (int i = 0; i < SDL_GetNumRenderDrivers(); ++i) {
                const char *name = SDL_GetRenderDriver(i);
                if (name && std::strlen(name) < sizeof(config.renderer) && pc_user_renderer_available(name)) {
                    if (ImGui::Selectable(name, std::strcmp(config.renderer, name) == 0))
                        std::strcpy(config.renderer, name);
                    if (std::strcmp(name, "software") == 0)
                        script.track(Target::Software);
                }
            }
            ImGui::EndCombo();
        }
        checkbox("Skip launcher on startup", config.skip);
        script.track(Target::Skip);
        // The SDL driver above is independent of the game's renderer.
        // This page precedes device creation and the crash guard.
        const auto *row = pc_option_row(PC_OPT_UPSCALER);
        const int stored = config.options[PC_OPT_UPSCALER];
        const int renderer = config.options[PC_OPT_RENDERER];
        const int rate = config.options[PC_OPT_FRAME_RATE];
        const int current = stored >= 0 && stored <= row->high && !pc_option_upscaler_preview(renderer, rate, stored) ? stored : 0;
        if (ImGui::BeginCombo(row->label, row->values[current].text)) {
            for (int i = 0; i <= row->high; ++i) {
                const char *why = pc_option_upscaler_preview(renderer, rate, i);
                ImGui::BeginDisabled(why != nullptr);
                if (ImGui::Selectable(row->values[i].text, current == i) && !why)
                    config.options[PC_OPT_UPSCALER] = i;
                ImGui::EndDisabled();
                if (why) {
                    ImGui::SameLine();
                    ImGui::TextDisabled("%s", why);
                }
            }
            ImGui::EndCombo();
        }
        // Only FSR 2.3 and 3.1 have a quality; which card runs them is known in the game.
        const auto *quality = pc_option_row(PC_OPT_UPSCALER_QUALITY);
        const int chosen = pc_option_read(PC_OPT_UPSCALER_QUALITY, config.options[PC_OPT_UPSCALER_QUALITY]);
        ImGui::BeginDisabled(current < 2);
        if (ImGui::BeginCombo(quality->label, quality->values[chosen].text)) {
            for (int i = 0; i <= quality->high; ++i)
                if (ImGui::Selectable(quality->values[i].text, chosen == i))
                    config.options[PC_OPT_UPSCALER_QUALITY] = i;
            ImGui::EndCombo();
        }
        ImGui::EndDisabled();
        if (current < 2) ImGui::TextDisabled("Upscaler quality: Needs FSR 2.3 or 3.1");
    }

    PcUserConfig &config;
    const char *config_path;
    unsigned cards;
    Page page = Page::Disc;
    Browser browser;
    std::string message, disc_status, save_error;
    Pick pick = Pick::Disc;
    ImGuiID nav_list = 0;        // the list (page names, a page, the file list) the focus was in at the last picture
    enum class Refocus { None, List, Field } refocus = Refocus::None;    // where the focus goes at the next picture
    std::string card_note[2];    // what the look at each card's path says, under its field
    bool card_refused[2] = {};   // that card cannot be used: Start says so and stays
    std::string card_message;    // a chosen path that did not fit its field
    const std::string notice;    // the start's line about the settings (pc_launcher_notice)
    bool unsaved_said = false;
    bool disc_valid = false, capture_pad = false;
    int capture = -1;
    std::string said;     // what the last change on the Controls page has to tell
    std::string drawn;    // the Controls page's texts, for the test scripts
    std::shared_ptr<Dialog> dialog;
    SDL_Texture *banner = nullptr;
    ImVec2 banner_size;
#ifdef PC_LAUNCHER_TEST
    int overflow = 0;
#endif
};

struct Session {
    SDL_Window *window = nullptr;
    SDL_Renderer *renderer = nullptr;
    ImGuiContext *context = nullptr;
    ImGuiContext *previous = nullptr;
    bool sdl = false;
    bool platform = false;
    bool graphics = false;
    SDL_Texture *banner = nullptr;

    ~Session()
    {
        if (banner)
            SDL_DestroyTexture(banner);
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

// The size from a JPEG's start-of-frame segment (SOF0..SOF15 without DHT, JPG and DAC), which
// SDL_ConvertPixels needs before it decodes. False for a stream that reaches its scan without one.
bool jpeg_size(const Uint8 *data, size_t size, int &width, int &height)
{
    size_t at = 2;
    while (at + 4 <= size) {
        if (data[at] != 0xFF)
            return false;
        const Uint8 marker = data[at + 1];
        if (marker == 0xFF) {
            ++at;
            continue;
        }
        if (marker == 0x01 || (marker >= 0xD0 && marker <= 0xD7)) {
            at += 2;
            continue;
        }
        if (marker == 0xD9 || marker == 0xDA)
            return false;
        const size_t length = static_cast<size_t>(data[at + 2]) << 8 | data[at + 3];
        if (length < 2 || at + 2 + length > size)
            return false;
        if (marker >= 0xC0 && marker <= 0xCF && marker != 0xC4 && marker != 0xC8 && marker != 0xCC) {
            if (length < 7)
                return false;
            height = data[at + 5] << 8 | data[at + 6];
            width = data[at + 7] << 8 | data[at + 8];
            return true;
        }
        at += 2 + length;
    }
    return false;
}

// The banner as a texture, or null (one stderr line) to keep the text heading.
SDL_Texture *load_banner(SDL_Renderer *renderer, int &width, int &height)
{
    const void *data = pc_launcher_banner_jpg;
    size_t size = pc_launcher_banner_jpg_size;
    void *file = nullptr;
#ifdef PC_LAUNCHER_TEST
    const char *path = SDL_getenv("MML_LAUNCHER_TEST_BANNER");
    if (path && *path) {
        file = SDL_LoadFile(path, &size);
        data = file;
    }
#endif
    SDL_Surface *image = data ? pc_launcher_image_decode(data, size) : nullptr;
    SDL_free(file);
    SDL_Texture *texture = image ? SDL_CreateTextureFromSurface(renderer, image) : nullptr;
    if (image) {
        width = image->w;
        height = image->h;
        SDL_DestroySurface(image);
    }
    if (!texture)
        std::fprintf(stderr, "pc_game: launcher banner: %s; showing the text heading\n", SDL_GetError());
    return texture;
}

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

SDL_Surface *pc_launcher_image_decode(const void *data, size_t size)
{
    static const Uint8 png[] = {0x89, 'P', 'N', 'G'};
    const auto *bytes = static_cast<const Uint8 *>(data);
    if (!data || size < 4 || size > static_cast<size_t>(INT_MAX)) {
        SDL_SetError("the image is empty or too large");
        return nullptr;
    }
    if (std::memcmp(bytes, png, sizeof(png)) == 0) {
        SDL_Surface *loaded = SDL_LoadPNG_IO(SDL_IOFromConstMem(data, size), true);
        if (!loaded)
            return nullptr;
        if (loaded->w > 8192 || loaded->h > 8192) {
            SDL_DestroySurface(loaded);
            SDL_SetError("the image is over 8192 pixels on a side");
            return nullptr;
        }
        SDL_Surface *rgba = SDL_ConvertSurface(loaded, SDL_PIXELFORMAT_RGBA32);
        SDL_DestroySurface(loaded);
        return rgba;
    }
    int width = 0, height = 0;
    if (bytes[0] != 0xFF || bytes[1] != 0xD8 || !jpeg_size(bytes, size, width, height)) {
        SDL_SetError("the image is neither PNG nor JPEG");
        return nullptr;
    }
    if (width < 1 || height < 1 || width > 8192 || height > 8192) {
        SDL_SetError("the JPEG is %dx%d, not 1..8192 pixels on a side", width, height);
        return nullptr;
    }
    SDL_Surface *rgba = SDL_CreateSurface(width, height, SDL_PIXELFORMAT_RGBA32);
    if (rgba && !SDL_ConvertPixels(width, height, SDL_PIXELFORMAT_MJPG, data, static_cast<int>(size),
                                   SDL_PIXELFORMAT_RGBA32, rgba->pixels, rgba->pitch)) {
        SDL_DestroySurface(rgba);
        return nullptr;
    }
    return rgba;
}

int pc_launcher_should_open(PcLauncherRequest request, int has_disc_argument, int skip, int shift)
{
    return request == PC_LAUNCHER_FORCE ||
           (request == PC_LAUNCHER_AUTO && (shift || (!has_disc_argument && !skip)));
}

int pc_launcher_shift_held(void)
{
    if (!SDL_InitSubSystem(SDL_INIT_VIDEO))
        return false;
    SDL_PumpEvents();
    const bool held = (SDL_GetModState() & SDL_KMOD_SHIFT) != 0;
    SDL_QuitSubSystem(SDL_INIT_VIDEO);
    return held;
}

static std::string start_notice;

void pc_launcher_notice(const char *text) { start_notice = text ? text : ""; }

int pc_launcher_run(PcUserConfig *config, const char *config_path, unsigned cards, char *err, size_t size)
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

    Session session;
    Script script;
    if (script.invalid)
        return fail("Unknown MML_LAUNCHER_TEST script", nullptr);

    constexpr auto flags = SDL_INIT_VIDEO | SDL_INIT_GAMEPAD;
    pc_app_identity_init();
    session.sdl = SDL_InitSubSystem(flags);
    if (!session.sdl)
        return fail("SDL_Init", SDL_GetError());
    if (!script.attach_gamepad())
        return fail("Attach launcher test gamepad", SDL_GetError());
    // 800x660: the tallest page needs 634 px under the 267 px banner at scale 1 (pc-launcher-test checks
    // no page scrolls); with a 32 px top bar and a title bar it fits a 1366x768 screen's usable height.
#ifdef PC_LAUNCHER_TEST
    const std::string title = PC_APP_TITLE; // The standalone demo has no game binary to identify.
#else
    const std::string title = std::string(PC_APP_PREFIX " ") + pc_version();
#endif
    session.window = SDL_CreateWindow(title.c_str(), 800, 660, SDL_WINDOW_HIGH_PIXEL_DENSITY | SDL_WINDOW_RESIZABLE);
    if (!session.window)
        return fail("Create launcher window", SDL_GetError());
    pc_app_icon_set(session.window);
    SDL_SetWindowMinimumSize(session.window, 560, 390);
#ifdef PC_LAUNCHER_TEST
    if (SDL_getenv("MML_LAUNCHER_PREVIEW_MIN"))
        SDL_SetWindowSize(session.window, 560, 390);
#endif
    // A null renderer name lets SDL use SDL_HINT_RENDER_DRIVER, as in the game's video path.
    session.renderer = SDL_CreateRenderer(session.window, nullptr);
    if (!session.renderer)
        session.renderer = SDL_CreateRenderer(session.window, "software");
    if (!session.renderer)
        return fail("Create launcher renderer", SDL_GetError());
    const bool vsync = !script.active() && SDL_SetRenderVSync(session.renderer, 1);
    int banner_width = 0, banner_height = 0;
    session.banner = load_banner(session.renderer, banner_width, banner_height);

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
    if (script.has_virtual_gamepad())
        ImGui_ImplSDL3_SetGamepadMode(ImGui_ImplSDL3_GamepadMode_AutoAll);
    session.graphics = ImGui_ImplSDLRenderer3_Init(session.renderer);
    if (!session.graphics)
        return fail("Initialize ImGui SDL renderer backend", nullptr);

    Shell shell(*config, config_path, cards, start_notice);
    start_notice.clear();
    shell.set_banner(session.banner, banner_width, banner_height);
    float scale = 0;
#ifdef PC_LAUNCHER_TEST
    const char *screenshot = SDL_getenv("MML_LAUNCHER_SCREENSHOT");
#else
    const char *screenshot = nullptr;
#endif
    for (;;) {
        SDL_Event event;
        while (SDL_PollEvent(&event)) {
            if (shell.capture_event(event))
                continue;
            ImGui_ImplSDL3_ProcessEvent(&event);
            if (event.type == SDL_EVENT_QUIT ||
                (event.type == SDL_EVENT_WINDOW_CLOSE_REQUESTED && shell.closing_allowed() &&
                 event.window.windowID == SDL_GetWindowID(session.window)))
                return PC_LAUNCHER_QUIT;
        }
        float new_scale = std::max(1.0f, SDL_GetWindowDisplayScale(session.window) /
                                                std::max(1.0f, SDL_GetWindowPixelDensity(session.window)));
#ifdef PC_LAUNCHER_TEST
        if (SDL_getenv("MML_LAUNCHER_PREVIEW_DOUBLE")) new_scale = 2.0f;
#endif
        if (std::abs(new_scale - scale) > 0.01f) {
            scale = new_scale;
            style_for_scale(scale);
        }

        ImGui_ImplSDLRenderer3_NewFrame();
        if (!script.begin_frame(io, session.window, shell.pending_dialog()))
            return fail("Set launcher test gamepad button", SDL_GetError());
        // Publish virtual button changes before the ImGui backend polls for this frame.
        if (script.has_virtual_gamepad())
            SDL_UpdateJoysticks();
        ImGui_ImplSDL3_NewFrame();
        ImGui::NewFrame();
        const int result = shell.draw(session.window, script);
        ImGui::Render();

        SDL_SetRenderDrawColor(session.renderer, 17, 20, 29, 255);
        if (!SDL_RenderClear(session.renderer))
            return fail("Clear launcher view", SDL_GetError());
        ImGui_ImplSDLRenderer3_RenderDrawData(ImGui::GetDrawData(), session.renderer);
        if (screenshot && *screenshot && script.picture_due()) {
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
            return fail("Launcher test script reached its frame limit", script.where().c_str());
        if (!vsync && !script.active())
            SDL_Delay(16);
    }
}
