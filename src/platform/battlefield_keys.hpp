#pragma once
#include "platform/keybindings.hpp"

namespace d2k::platform {
// Follow Q/E rotation in the default Modern 3D layout. Keep explicit
// presets and user bindings intact, including the original 2D commands.
inline const KeyMap& battlefieldKeys(const KeyMap& saved, bool modern, bool threeD) {
    if (!modern || !threeD || saved.customised()) return saved;
    static const KeyMap wasd = keyPreset(KeyPreset::Wasd);
    return wasd;
}
}  // namespace d2k::platform
