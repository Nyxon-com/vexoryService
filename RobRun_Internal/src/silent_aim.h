#pragma once
#include "config.h"
#include <cstdint>

namespace rr::silent_aim {

enum class State : uint8_t {
    Disabled, NoTarget, WaitingShot, MenuOpen, Unfocused,
    Stale, InvalidModel, InvalidDirection, Applied, RestoreFailed, Obstructed, VisibilityUnavailable
};
struct Diagnostics {
    uint64_t scheduled = 0;
    uint64_t callbacks = 0;
    uint64_t shots = 0;
    uint64_t redirected = 0;
    uint64_t restored = 0;
    uint64_t expired = 0;
    bool hooked = false;
    State state = State::NoTarget;
};

bool Initialize();
// Call from the same main-thread target capture used for rendered poses.
void Schedule(const Vec3& worldTarget, int32_t targetEntityId = 0);
void Clear();
void Unhook();
void ShutdownOnMainThread();
Diagnostics GetDiagnostics();
const char* StateName(State state);

#ifdef RR_SILENT_AIM_TESTING
namespace testing {
void SetFocused(bool focused);
void AdvanceTime(uint32_t milliseconds);
}
#endif

} // namespace rr::silent_aim
