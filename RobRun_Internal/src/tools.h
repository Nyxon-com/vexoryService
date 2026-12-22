#pragma once
#include <cstdint>

namespace rr::tools {

enum class State : uint8_t { Disabled, WaitingRuntime, Ready, Active, Unsupported, InvalidData };

struct Diagnostics {
    bool hooked = false;
    uint64_t callbacks = 0;
    uint64_t revealed = 0;
    uint64_t failures = 0;
    State state = State::WaitingRuntime;
};

bool Initialize();
void OnMainThreadTick();
void RenderOverlay();
void ShutdownOnMainThread();
Diagnostics GetDiagnostics();
const char* StateName(State state);

} // namespace rr::tools
