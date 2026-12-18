#pragma once
#include "config.h"

// Acceleration-aware target lead. Pure functions of their arguments only: no
// globals, no il2cpp/game calls, safe to unit test without the game attached.
// aimbot.cpp owns reading native/measured velocity off the live character and
// folds the result through UpdateMotion each frame; PredictPosition then
// projects any world point (head, chest, pelvis, ...) forward along the
// resulting estimate for both view tracking and silent aim.
namespace rr::aim_prediction {

// Bounds applied to every derived acceleration sample. Values outside this
// range are the result of a teleport, respawn, or a stale/garbage read, not
// genuine movement, and are rejected rather than smoothed in.
inline constexpr float kMaxTrackableAccel = 60.0f; // m/s^2, ~6g: above any legitimate sprint/jump/land transient
inline constexpr float kMinAccelDt = 0.004f;       // below one 240Hz frame: treat as a duplicate sample
inline constexpr float kMaxAccelDt = 0.35f;        // above this the previous velocity is too stale to differentiate
inline constexpr float kMinLeadSpeed = 0.15f;      // below this, lead is noise on a near-stationary target

struct MotionState {
    Vec3 velocity{};
    Vec3 acceleration{};
    double lastUpdate = 0.0;
    bool hasVelocity = false;
};

// Folds a freshly measured velocity sample into `prev`, deriving a clamped,
// plausibility-checked acceleration estimate from the velocity delta between
// calls. `now` is any monotonic seconds clock consistent across calls for the
// same target; `maxSpeed`/`maxAccel` bound what is accepted as real motion
// rather than a teleport, respawn, or a garbage read. A gap outside
// [kMinAccelDt, kMaxAccelDt], an implausible velocity, or no prior sample
// starts a clean estimate (zero acceleration) instead of differentiating
// across a discontinuity.
MotionState UpdateMotion(const MotionState& prev, const Vec3& measuredVelocity,
                          double now, float maxSpeed, float maxAccel);

// Projects `point` forward along `motion` by `leadSeconds * strength` using a
// second-order (velocity, and optionally acceleration) Taylor expansion, then
// clamps the resulting displacement to `maxLeadMeters` so a bad estimate can
// only ever nudge the aim point, never fling it across the map. Returns
// `point` unchanged when strength/leadSeconds/maxLeadMeters are non-positive
// or non-finite, when motion carries no plausible velocity, or when point
// itself is non-finite. `useAcceleration` drops the quadratic term for
// callers that only trust first-order lead.
Vec3 PredictPosition(const Vec3& point, const MotionState& motion, float leadSeconds,
                      float maxLeadMeters, float strength, bool useAcceleration);

} // namespace rr::aim_prediction
