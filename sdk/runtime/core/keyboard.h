#pragma once
#include <array>
#include <cstddef>
#include <string>
#include "core/input.h"

// Host-only bindings. Key IDs are stable across settings files and platforms;
// the Windows adapter uses matching virtual-key values, SDL translates to them.
namespace input::desktop {
enum Key : int {
    None = 0, Backspace = 8, Enter = 13, Space = 32,
    Left = 37, Up = 38, Right = 39, Down = 40,
    Shift = 160, Ctrl = 162, Alt = 164,
    Semicolon = 186, Slash = 191, Bracket = 219, Quote = 222,
    MouseLeft = 256, MouseRight, MouseMiddle, Mouse4, Mouse5, KeyCount
};
enum Control : size_t {
    MoveUp, MoveDown, MoveLeft, MoveRight, TankUp, TankDown, TankLeft, TankRight,
    Attack, Check, Souls, Magic, Guard, Ready, Turn, Power, Pause, Inventory, Map,
    Confirm, Cancel, AimUp, AimDown, AimLeft, AimRight, PauseAlt, Count
};
inline constexpr const char* kNames[Count] = {
    "Move up", "Move down", "Move left", "Move right",
    "Tank forward", "Tank backward", "Tank left", "Tank right",
    "Attack (X)", "Check / interact (A)", "Absorb souls (A)", "Magic (Y)",
    "Guard (RT)", "Ready weapon (LT)", "Quick turn (Black)", "Ogre power (White)",
    "Pause (Start)", "Inventory (right stick click)", "Map (left stick click)",
    "Confirm (A)", "Cancel (B)", "Aim up", "Aim down", "Aim left", "Aim right", "Start / pause (alternate)"
};
inline constexpr const char* kIds[Count] = {
    "move_up", "move_down", "move_left", "move_right",
    "tank_up", "tank_down", "tank_left", "tank_right",
    "attack", "check", "souls", "magic", "guard", "ready", "turn", "power",
    "pause", "inventory", "map", "confirm", "cancel", "aim_up", "aim_down", "aim_left", "aim_right", "pause_alt"
};
using Bindings = std::array<int, Count>;
inline constexpr Bindings kDefaults = {
    'W', 'S', 'A', 'D', Up, Down, Left, Right,
    MouseLeft, 'B', 'V', 'C', Space, MouseRight, '3', 'G', 'P', 'I', 'M',
    Enter, Backspace, Bracket, Slash, Semicolon, Quote, Enter
};
inline std::string KeyName(int key) {
    if ((key >= 'A' && key <= 'Z') || (key >= '0' && key <= '9')) return std::string(1, char(key));
    switch (key) {
        case None: return "Unbound";
        case Backspace: return "Backspace";
        case Enter: return "Enter";
        case Space: return "Space";
        case Left: return "Left";
        case Up: return "Up";
        case Right: return "Right";
        case Down: return "Down";
        case Shift: return "Left Shift";
        case Ctrl: return "Left Ctrl";
        case Alt: return "Left Alt";
        case Semicolon: return ";";
        case Slash: return "/";
        case Bracket: return "[";
        case Quote: return "'";
        case MouseLeft: return "Mouse left";
        case MouseRight: return "Mouse right";
        case MouseMiddle: return "Mouse middle";
        case Mouse4: return "Mouse 4";
        case Mouse5: return "Mouse 5";
        default: return "Unknown";
    }
}
inline bool ValidKey(int key) { return KeyName(key) != "Unknown"; }

class State {
    std::array<bool, KeyCount> held_{}, blocked_{};
public:
    void Set(int key, bool down) {
        if (key <= None || key >= KeyCount) return;
        held_[key] = down;
        if (!down) blocked_[key] = false;
    }
    void Clear() { held_.fill(false); blocked_.fill(false); }
    Pad Read(const Bindings& bindings, bool active, bool enabled = true) {
        Pad pad;
        pad.connected = enabled;
        if (!active || !enabled) {
            for (int i = 1; i < KeyCount; ++i) blocked_[i] = blocked_[i] || held_[i];
            return pad;
        }
        auto down = [&](Control control) {
            const int key = bindings[control];
            return key > None && key < KeyCount && held_[key] && !blocked_[key];
        };
        const int x = int(down(MoveRight)) - int(down(MoveLeft));
        const int y = int(down(MoveUp)) - int(down(MoveDown));
        const int scale = x && y ? 23169 : 32767;
        pad.lx = int16_t(x * scale); pad.ly = int16_t(y * scale);
        pad.rx = int16_t((int(down(AimRight)) - int(down(AimLeft))) * 32767);
        pad.ry = int16_t((int(down(AimUp)) - int(down(AimDown))) * 32767);
        pad.buttons = uint16_t(down(TankUp) | (down(TankDown) << 1) | (down(TankLeft) << 2) |
                              (down(TankRight) << 3) | ((down(Pause) || down(PauseAlt)) << 4) |
                              (down(Map) << 6) | (down(Inventory) << 7));
        pad.analog[0] = down(Check) || down(Souls) || down(Confirm) ? 255 : 0;
        pad.analog[1] = down(Cancel) ? 255 : 0;
        pad.analog[2] = down(Attack) ? 255 : 0;
        pad.analog[3] = down(Magic) ? 255 : 0;
        pad.analog[4] = down(Turn) ? 255 : 0;
        pad.analog[5] = down(Power) ? 255 : 0;
        pad.analog[6] = down(Ready) ? 255 : 0;
        pad.analog[7] = down(Guard) ? 255 : 0;
        return pad;
    }
};

// Keep controller buttons and axes independent; a keyboard only owns axes it moves.
inline void Merge(Pad& pad, const Pad& desktop) {
    if (!desktop.connected) return;
    pad.connected = true;
    pad.buttons |= desktop.buttons;
    for (int i = 0; i < 8; ++i) if (desktop.analog[i] > pad.analog[i]) pad.analog[i] = desktop.analog[i];
    if (desktop.lx) pad.lx = desktop.lx;
    if (desktop.ly) pad.ly = desktop.ly;
    if (desktop.rx) pad.rx = desktop.rx;
    if (desktop.ry) pad.ry = desktop.ry;
}
} // namespace input::desktop
