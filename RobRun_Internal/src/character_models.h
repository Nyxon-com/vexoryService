#pragma once
#include <cstdint>

namespace rr::models {

enum class State : uint8_t { Disabled, WaitingForCharacter, Active, Unavailable, Failed };

struct Diagnostics {
    State state = State::Disabled;
    int selection = 0;
    uint32_t partsShown = 0;
    uint32_t renderersHidden = 0;
    bool assetsReady = false;
    const char* detail = "Own character model.";
};

inline constexpr int kSelectionCount = 3;   // 0 = own character, 1 = Garamaraman, 2 = Tung Tung Tung Sahur

// Runs on the Unity main thread (chained from the BuiltInUpdater.Update hook).
// Applies the selected tab: hides the local character's renderers and drives a
// baked static mesh at the character's pose, or restores the original model.
void OnMainThreadTick();
void ShutdownOnMainThread();
Diagnostics GetDiagnostics();
const char* StateName(State state);
const char* SelectionName(int selection);
const char* SelectionSummary(int selection);   // one-line model facts for the tab card

} // namespace rr::models
