#define SDL_MAIN_HANDLED
#include "linux_ui.h"
#include <SDL3/SDL.h>
#include <imgui.h>
#include <backends/imgui_impl_sdl3.h>
#include <backends/imgui_impl_sdlrenderer3.h>
#include <algorithm>
#include <array>
#include <cctype>
#include <cstdlib>
#include <cstring>
#include <fstream>
#include <stdexcept>
#include <vector>

namespace linux_launcher {
namespace fs = std::filesystem;
namespace {
void Check(bool value, const char* operation) {
    if (!value) throw std::runtime_error(std::string(operation) + ": " + SDL_GetError());
}
std::string Utf8(const fs::path& path) { return path.string(); }
}
struct Window::State {
    SDL_Window* window = nullptr;
    SDL_Renderer* renderer = nullptr;
    bool sdl = false, context = false, platform = false, backend = false, cancelled = false;
    Uint64 last_frame = 0;
    enum class View { Choose, Browse, Progress, Error } view = View::Choose;
    std::array<char, 8192> location{};
    fs::path directory;
    std::vector<fs::directory_entry> entries;
    std::string directory_error, status, error;
    float fraction = -1;
    bool choose_again = false, close_error = false, allow_choose = false;
    fs::path selected;

    State() {
        if (const char* home = std::getenv("HOME")) directory = home;
        else directory = "/";
    }
    ~State() {
        if (backend) ImGui_ImplSDLRenderer3_Shutdown();
        if (platform) ImGui_ImplSDL3_Shutdown();
        if (context) ImGui::DestroyContext();
        if (renderer) SDL_DestroyRenderer(renderer);
        if (window) SDL_DestroyWindow(window);
        if (sdl) SDL_Quit();
    }
    void ReadDirectory(const fs::path& path) {
        std::error_code ec;
        auto absolute = fs::canonical(path, ec);
        if (ec || !fs::is_directory(absolute, ec)) { directory_error = "Cannot open that folder. Check its location and permissions."; return; }
        entries.clear(); directory_error.clear(); directory = absolute;
        for (fs::directory_iterator it(directory, fs::directory_options::skip_permission_denied, ec), end; !ec && it != end; it.increment(ec)) {
            std::error_code type_error;
            if (it->is_directory(type_error) || it->is_regular_file(type_error)) entries.push_back(*it);
        }
        if (ec) directory_error = "Some files could not be listed. You can paste their full path on the previous screen.";
        std::sort(entries.begin(), entries.end(), [](const auto& a, const auto& b) {
            std::error_code x, y;
            bool ad = a.is_directory(x), bd = b.is_directory(y);
            return ad != bd ? ad : a.path().filename() < b.path().filename();
        });
    }
    void Draw() {
        ImGui_ImplSDLRenderer3_NewFrame();
        ImGui_ImplSDL3_NewFrame();
        ImGui::NewFrame();
        auto* viewport = ImGui::GetMainViewport();
        ImGui::SetNextWindowPos(viewport->Pos);
        ImGui::SetNextWindowSize(viewport->Size);
        ImGui::Begin("Genma Onimusha", nullptr, ImGuiWindowFlags_NoTitleBar | ImGuiWindowFlags_NoResize | ImGuiWindowFlags_NoMove | ImGuiWindowFlags_NoCollapse | ImGuiWindowFlags_NoSavedSettings);
        ImGui::SetWindowFontScale(1.35f);
        ImGui::TextUnformatted("Genma Onimusha");
        ImGui::SetWindowFontScale(1);
        ImGui::Spacing(); ImGui::Separator(); ImGui::Spacing();
        const float button_height = ImGui::GetFrameHeight() + 8;
        if (view == View::Choose) {
            ImGui::BeginChild("choose-details", {0, std::max(80.f, ImGui::GetContentRegionAvail().y - 2 * (button_height + ImGui::GetStyle().ItemSpacing.y))});
            ImGui::TextUnformatted("Choose your copy of the game");
            ImGui::TextWrapped("Select a disc image (.iso), default.xbe, or the folder containing your extracted game. Game files are not included.");
            ImGui::Spacing();
            ImGui::SetNextItemWidth(-1);
            bool submit = ImGui::InputTextWithHint("##game-path", "Full path to your game", location.data(), location.size(), ImGuiInputTextFlags_EnterReturnsTrue);
            if (ImGui::Button("Browse files and folders", {-1, button_height})) { ReadDirectory(directory); view = View::Browse; }
            ImGui::Spacing();
            ImGui::TextWrapped("The first start prepares the game on this computer. Later starts reuse it. Your game files stay where they are; saves and settings are kept separately.");
            ImGui::EndChild();
            ImGui::BeginDisabled(location[0] == 0);
            if (ImGui::Button("Prepare and play", {-1, button_height}) || (submit && location[0])) selected = fs::path(location.data());
            ImGui::EndDisabled();
            if (ImGui::Button("Cancel", {-1, button_height})) cancelled = true;
        } else if (view == View::Browse) {
            ImGui::BeginChild("browse-content", {0, std::max(80.f, ImGui::GetContentRegionAvail().y - button_height - ImGui::GetStyle().ItemSpacing.y)});
            ImGui::TextWrapped("Choose a disc image, default.xbe, or an extracted folder");
            ImGui::TextWrapped("%s", Utf8(directory).c_str());
            if (ImGui::Button("Home")) {
                if (const char* home = std::getenv("HOME")) ReadDirectory(home);
            }
            ImGui::SameLine(); if (ImGui::Button("Up")) ReadDirectory(directory.parent_path());
            ImGui::SameLine(); if (ImGui::Button("Drives")) ReadDirectory("/run/media");
            ImGui::SameLine(); if (ImGui::Button("Back")) view = View::Choose;
            if (!directory_error.empty()) ImGui::TextWrapped("%s", directory_error.c_str());
            const float list_height = std::max(60.f, ImGui::GetContentRegionAvail().y);
            ImGui::BeginChild("files", {0, list_height}, ImGuiChildFlags_Border);
            fs::path navigate;
            int row = 0;
            for (const auto& entry : entries) {
                std::error_code ec;
                bool folder = entry.is_directory(ec);
                std::string extension = entry.path().extension().string();
                std::transform(extension.begin(), extension.end(), extension.begin(), [](unsigned char c) { return char(std::tolower(c)); });
                if (!folder && extension != ".iso" && extension != ".xiso" && extension != ".xbe") continue;
                auto label = (folder ? "[Folder] " : "") + Utf8(entry.path().filename());
                // IDs must not interpret filenames containing ImGui's ##/### separators.
                ImGui::PushID(row++);
                auto position = ImGui::GetCursorScreenPos();
                bool activated = ImGui::Selectable("##entry", false, 0, {0, ImGui::GetTextLineHeight() + 8});
                ImGui::GetWindowDrawList()->AddText({position.x + 4, position.y + 4}, ImGui::GetColorU32(ImGuiCol_Text), label.c_str());
                if (activated) { if (folder) navigate = entry.path(); else selected = entry.path(); }
                ImGui::PopID();
            }
            ImGui::EndChild();
            if (!navigate.empty()) ReadDirectory(navigate);
            ImGui::EndChild();
            if (ImGui::Button("Use this extracted game folder", {-1, button_height})) selected = directory;
        } else if (view == View::Progress) {
            ImGui::TextUnformatted("Preparing your game");
            ImGui::TextWrapped("%s", status.c_str());
            ImGui::Spacing();
            float value = fraction < 0 ? float(SDL_GetTicks() % 2200) / 2200.f : std::clamp(fraction, 0.f, 1.f);
            ImGui::ProgressBar(value, {-1, 24}, fraction < 0 ? "Working..." : nullptr);
            ImGui::Spacing();
            ImGui::TextWrapped("This is needed once per version. You can cancel and resume later; completed compilation work is kept.");
            if (ImGui::Button("Cancel preparation", {-1, button_height})) cancelled = true;
        } else {
            ImGui::TextUnformatted("The game could not start");
            ImGui::BeginChild("error", {0, std::max(80.f, ImGui::GetContentRegionAvail().y - 2 * button_height - 20)}, ImGuiChildFlags_Border);
            ImGui::TextWrapped("%s", error.c_str());
            ImGui::EndChild();
            if (allow_choose && ImGui::Button("Choose another copy", {-1, button_height})) choose_again = true;
            if (ImGui::Button("Close", {-1, button_height})) close_error = true;
        }
        ImGui::End();
        ImGui::Render();
        Check(SDL_SetRenderDrawColor(renderer, 15, 17, 21, 255), "set window background");
        Check(SDL_RenderClear(renderer), "clear launcher");
        ImGui_ImplSDLRenderer3_RenderDrawData(ImGui::GetDrawData(), renderer);
        Check(SDL_RenderPresent(renderer), "present launcher");
        last_frame = SDL_GetTicks();
    }
};
Window::Window(int width, int height) : state(std::make_unique<State>()) {
    auto& s = *state;
    SDL_SetHint(SDL_HINT_FRAMEBUFFER_ACCELERATION, "0");
    Check(SDL_Init(SDL_INIT_VIDEO | SDL_INIT_GAMEPAD), "initialize launcher window"); s.sdl = true;
    s.window = SDL_CreateWindow("Genma Onimusha", width, height, SDL_WINDOW_RESIZABLE | SDL_WINDOW_HIGH_PIXEL_DENSITY);
    Check(s.window != nullptr, "create launcher window");
    SDL_SetWindowMinimumSize(s.window, 600, 460);
    // Setup must work before a Vulkan driver is configured or the game has been compiled.
    s.renderer = SDL_CreateRenderer(s.window, "software"); Check(s.renderer != nullptr, "create launcher renderer");
    IMGUI_CHECKVERSION(); ImGui::CreateContext(); s.context = true;
    auto& io = ImGui::GetIO(); io.IniFilename = nullptr;
    io.ConfigFlags |= ImGuiConfigFlags_NavEnableKeyboard | ImGuiConfigFlags_NavEnableGamepad;
    ImFontConfig font; font.SizePixels = 20; io.Fonts->AddFontDefault(&font);
    ImGui::StyleColorsDark();
    auto& style = ImGui::GetStyle(); style.WindowPadding = {24, 22}; style.ItemSpacing = {12, 12}; style.FramePadding = {10, 8};
    style.Colors[ImGuiCol_TextDisabled] = {.68f, .72f, .78f, 1.f};
    Check(ImGui_ImplSDL3_InitForSDLRenderer(s.window, s.renderer), "initialize launcher input"); s.platform = true;
    Check(ImGui_ImplSDLRenderer3_Init(s.renderer), "initialize launcher UI"); s.backend = true;
    s.Draw();
}
Window::~Window() = default;
bool Window::Pump() {
    if (!state) return true;
    SDL_Event event;
    while (SDL_PollEvent(&event)) {
        ImGui_ImplSDL3_ProcessEvent(&event);
        if (event.type == SDL_EVENT_QUIT || (event.type == SDL_EVENT_WINDOW_CLOSE_REQUESTED && event.window.windowID == SDL_GetWindowID(state->window))) state->cancelled = true;
        if (event.type == SDL_EVENT_DROP_FILE && event.drop.data) state->selected = event.drop.data;
    }
    if (SDL_GetTicks() - state->last_frame >= 16) state->Draw();
    return !state->cancelled;
}
fs::path Window::ChooseGame() {
    state->view = State::View::Choose; state->selected.clear(); state->choose_again = false;
    while (Pump() && state->selected.empty()) SDL_Delay(10);
    return state->cancelled ? fs::path{} : state->selected;
}
void Window::Progress(const std::string& status, float fraction) {
    state->view = State::View::Progress; state->status = status; state->fraction = fraction;
}
bool Window::Error(const std::string& message, bool can_choose) {
    state->view = State::View::Error; state->error = message; state->allow_choose = can_choose;
    state->close_error = state->choose_again = false;
    while (Pump() && !state->close_error && !state->choose_again) SDL_Delay(10);
    return !state->cancelled && state->choose_again;
}
void Window::Close() { state.reset(); }
int Window::SelfTest(const fs::path& capture, const std::string& copy_error) {
    Window ui;
    auto& s = *ui.state;
    auto save = [&](State& screen, const std::string& suffix) {
        screen.Draw();
        if (capture.empty()) return;
        auto path = capture.parent_path() / (capture.stem().string() + suffix + ".bmp");
        SDL_Surface* pixels = SDL_RenderReadPixels(screen.renderer, nullptr);
        Check(pixels != nullptr, "read launcher capture");
        bool saved = SDL_SaveBMP(pixels, path.c_str()); SDL_DestroySurface(pixels); Check(saved, "save launcher capture");
    };
    save(s, "");
    std::string pattern = (fs::temp_directory_path() / "genma-ui-selftest-XXXXXX").string();
    if (!mkdtemp(pattern.data())) throw std::runtime_error("Cannot create UI test fixture");
    struct Fixture { fs::path path; ~Fixture() { std::error_code ec; fs::remove_all(path, ec); } } fixture{pattern};
    fs::create_directory(fixture.path / "Extracted game");
    std::ofstream(fixture.path / "My copy.iso");
    s.ReadDirectory(fixture.path); s.view = State::View::Browse; save(s, "-browse");
    ui.Progress("Compiling game parts: 16/33", .5f); save(s, "-progress");
    s.view = State::View::Error; s.error = copy_error; s.allow_choose = true; save(s, "-error");
    ui.Close();
    Window compact(600, 460);
    save(*compact.state, "-small");
    auto long_path = fixture.path / "A longer folder name containing an extracted game copy" / "Another directory with spaces";
    fs::create_directories(long_path);
    compact.state->ReadDirectory(long_path);
    compact.state->ReadDirectory(long_path / "missing folder");
    compact.state->view = State::View::Browse;
    save(*compact.state, "-browse-small");
    SDL_Event quit{}; quit.type = SDL_EVENT_QUIT; Check(SDL_PushEvent(&quit), "test launcher cancellation");
    if (compact.Pump()) throw std::runtime_error("Launcher ignored cancellation");
    return 0;
}
}
