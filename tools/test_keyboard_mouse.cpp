#include <cassert>
#include <cmath>
#include <iostream>
#include "core/keyboard.h"
#include "../src/game/modern_controls.h"

using namespace input::desktop;
int main() {
    State state;
    auto bindings = kDefaults;
    assert(state.Read(bindings, true).connected);
    assert(!state.Read(bindings, true, false).connected);
    state.Set('W', true); state.Set('D', true);
    auto pad = state.Read(bindings, true);
    assert(pad.lx == 23169 && pad.ly == 23169);
    assert(std::hypot(double(pad.lx), double(pad.ly)) <= 32767);
    state.Set('S', true);
    pad = state.Read(bindings, true);
    assert(pad.lx == 32767 && pad.ly == 0);
    state.Clear();

    // Enter is an alternate Start as well as confirm; P stays available.
    state.Set(Enter, true);
    pad = state.Read(bindings, true);
    assert((pad.buttons & 16) && pad.analog[0] == 255);
    state.Set(Enter, false); state.Set('P', true);
    pad = state.Read(bindings, true);
    assert((pad.buttons & 16) && !pad.analog[0]);
    state.Clear();

    // Both native pad and modern movement policy receive the keyboard axes.
    state.Set('W', true);
    pad = state.Read(bindings, true);
    modern::Movement movement;
    modern::Frame frame;
    frame.x = pad.lx; frame.y = pad.ly; frame.held = pad.buttons;
    assert(movement.Update(frame).active);
    state.Set(Left, true);
    pad = state.Read(bindings, true);
    frame.x = pad.lx; frame.y = pad.ly; frame.held = pad.buttons;
    assert((pad.buttons & 4) && !movement.Update(frame).active);
    state.Clear();

    state.Set(MouseLeft, true); state.Set(MouseRight, true); state.Set(Space, true);
    pad = state.Read(bindings, true);
    assert(pad.analog[2] == 255 && pad.analog[6] == 255 && pad.analog[7] == 255);
    state.Set('C', true); state.Set('V', true);
    pad = state.Read(bindings, true);
    assert(pad.analog[0] == 255 && pad.analog[3] == 255);
    state.Set('B', true); state.Set('V', false);
    assert(state.Read(bindings, true).analog[0] == 255);
    state.Set('B', false);
    assert(state.Read(bindings, true).analog[0] == 0);

    // Settings, focus loss and disabling input suppress keys until release.
    pad = state.Read(bindings, false);
    assert(!pad.analog[2] && !pad.analog[6] && !pad.analog[7]);
    assert(!state.Read(bindings, true).analog[2]);
    state.Set(MouseLeft, false); state.Set(MouseLeft, true);
    assert(state.Read(bindings, true).analog[2] == 255);
    state.Read(bindings, true, false);
    assert(!state.Read(bindings, true).analog[2]);
    state.Clear();
    assert(!state.Read(bindings, true).analog[2]);

    // Remapped side buttons work, unbinding and malformed IDs stay neutral.
    bindings[Attack] = Mouse4; bindings[Magic] = None;
    state.Set(Mouse4, true); state.Set('C', true);
    pad = state.Read(bindings, true);
    assert(pad.analog[2] == 255 && !pad.analog[3]);
    state.Set(-1, true); state.Set(KeyCount + 1, true);
    bindings[Guard] = KeyCount + 1;
    assert(!state.Read(bindings, true).analog[7]);
    assert(ValidKey(None) && ValidKey(Mouse5) && !ValidKey(999) && !ValidKey(27));
    for (int key : kDefaults) assert(ValidKey(key));
    state.Clear();

    // Aiming and native inventory/map are separate from movement/Start.
    bindings = kDefaults;
    state.Set(Bracket, true); state.Set(Quote, true); state.Set('I', true); state.Set('M', true);
    pad = state.Read(bindings, true);
    assert(pad.rx == 32767 && pad.ry == 32767 && !pad.lx && !pad.ly);
    assert(pad.buttons == ((1 << 6) | (1 << 7)));
    input::Pad controller;
    controller.connected = true; controller.analog[1] = 128; controller.lx = -12000;
    Merge(controller, pad);
    assert(controller.lx == -12000 && controller.rx == 32767 && controller.ry == 32767);
    assert(controller.analog[1] == 128);
    input::Pad disconnected;
    Merge(controller, disconnected);
    assert(controller.lx == -12000 && controller.analog[1] == 128);
    std::cout << "PASS: desktop movement, actions, aliases, focus/menu suppression, rebinding and controller coexistence\n";
}
