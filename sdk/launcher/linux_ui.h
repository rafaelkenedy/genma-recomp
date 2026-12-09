#pragma once
#include <filesystem>
#include <memory>
#include <string>

namespace linux_launcher {
// Owns SDL/ImGui on the launcher's main thread; the game is a separate executable.
class Window {
    struct State;
    std::unique_ptr<State> state;
public:
    Window(int width = 760, int height = 520);
    ~Window();
    std::filesystem::path ChooseGame(); // Empty means Cancel.
    void Progress(const std::string& status, float fraction = -1);
    bool Pump(); // False means Cancel; the caller stops compiler subprocesses.
    bool Error(const std::string& message, bool can_choose = false);
    void Close();
    static int SelfTest(const std::filesystem::path& capture, const std::string& copy_error);
};
}
