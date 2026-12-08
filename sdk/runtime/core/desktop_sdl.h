#pragma once
#include <SDL3/SDL.h>
#include "core/keyboard.h"

namespace input::desktop {
inline SDL_Scancode Scancode(int key) {
    SDL_Keycode code = SDLK_UNKNOWN;
    if (key >= 'A' && key <= 'Z') code = SDLK_A + key - 'A';
    if (key >= '0' && key <= '9') code = SDLK_0 + key - '0';
    switch (key) {
        case Backspace: code = SDLK_BACKSPACE; break;
        case Enter: code = SDLK_RETURN; break;
        case Space: code = SDLK_SPACE; break;
        case Left: code = SDLK_LEFT; break;
        case Up: code = SDLK_UP; break;
        case Right: code = SDLK_RIGHT; break;
        case Down: code = SDLK_DOWN; break;
        case Shift: code = SDLK_LSHIFT; break;
        case Ctrl: code = SDLK_LCTRL; break;
        case Alt: code = SDLK_LALT; break;
        case Semicolon: code = SDLK_SEMICOLON; break;
        case Slash: code = SDLK_SLASH; break;
        case Bracket: code = SDLK_LEFTBRACKET; break;
        case Quote: code = SDLK_APOSTROPHE; break;
    }
    return SDL_GetScancodeFromKey(code, nullptr);
}
inline void Sample(State& state) {
    const bool* keys = SDL_GetKeyboardState(nullptr);
    for (int key = 1; key < MouseLeft; ++key) {
        const SDL_Scancode scan = Scancode(key);
        state.Set(key, scan != SDL_SCANCODE_UNKNOWN && keys[scan]);
    }
    const auto mouse = SDL_GetMouseState(nullptr, nullptr);
    state.Set(MouseLeft, mouse & SDL_BUTTON_LMASK);
    state.Set(MouseRight, mouse & SDL_BUTTON_RMASK);
    state.Set(MouseMiddle, mouse & SDL_BUTTON_MMASK);
    state.Set(Mouse4, mouse & SDL_BUTTON_X1MASK);
    state.Set(Mouse5, mouse & SDL_BUTTON_X2MASK);
}
} // namespace input::desktop
