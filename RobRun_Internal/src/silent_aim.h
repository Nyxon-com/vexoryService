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
bool TryEstimateShotOrigin(Vec3& outOrigin);
void Clear();
void Unhook();
void ShutdownOnMainThread();
Diagnostics GetDiagnostics();
const char* StateName(State state);

#ifdef RR_SILENT_AIM_TESTING
namespace testing {
void SetFocused(bool focused);
void SetFireKeyDown(bool held);
void ClearFireKeyOverride();
void AdvanceTime(uint32_t milliseconds);
Vec3 ComputeTripodPivot(const Vec3& basePos, float height, const Vec3& shoulder,
                        float hand, bool isLeft, float yaw, float pitch);
float Pcg32NextFloat(uint64_t& seed);
Vec3 ApplyGameSpread(const Vec3& dir, uint64_t& seed, float spread,
                     float* outU = nullptr, float* outV = nullptr);
Vec3 CompensateSpreadPcg32(const Vec3& targetDir, uint64_t seed, float spread);
}
#endif

} // namespace rr::silent_aim
