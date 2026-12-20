#pragma once
#include "config.h"
#include <cstdint>

namespace rr::aim_control {
enum class State : uint8_t {
    Disabled, NoTarget, WaitingInput, MenuOpen, Unfocused, KeyUp,
    Stale, InvalidModel, Applied, InputRejected, OutOfRange, Obstructed, VisibilityUnavailable,
    WaitingPlayer, WaitingCamera, EntitiesUnavailable,
    OutsideFov, TeamFiltered, CivilianFiltered, DeadFiltered, ProjectionUnavailable, HeadUnavailable
};
struct Diagnostics {
    uint64_t scheduled = 0;
    uint64_t callbacks = 0;
    uint64_t attempts = 0;
    uint64_t setters = 0;
    uint64_t mouseInputs = 0;
    uint64_t expired = 0;
    bool hooked = false;
    State state = State::NoTarget;
};
bool Initialize();
// visibilityOrigin, when given, is the same shooter-eye point the acquisition
// trace used, so the consumption recheck cannot disagree with it.
void Schedule(const Vec3& worldTarget, float screenDx, float screenDy, int32_t targetEntityId = 0,
              const Vec3* visibilityOrigin = nullptr);
void Clear(State reason = State::NoTarget);
// Uses the verified consumer while live and recovers when its callbacks stop.
bool ApplyPendingOnMainThread();
void Unhook();
void ShutdownOnMainThread();
Diagnostics GetDiagnostics();
const char* StateName(State state);
#ifdef RR_AIM_CONTROL_TESTING
namespace testing {
void SetGates(bool focused, bool held);
void AdvanceTime(uint32_t milliseconds);
}
#endif
}
