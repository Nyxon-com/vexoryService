#pragma once
#include "config.h"
#include <cmath>
#include <cstdint>

// Last gate between a resolved world point and either consumer (camera aim in
// aim_control, shot redirection in silent_aim). Pure functions of their
// arguments: no game calls, no globals, checkable without the game attached.
//
// The bounds are plausibility limits, not policy. They exist to stop garbage
// (NaN, a destroyed transform sitting at the origin, a point from a pass that
// hitched) from becoming a rotation command; range and field-of-view policy
// stays with the callers.
namespace rr::target_point {

// Must stay below the consumers' own kTargetLifetimeSeconds (0.15 s) so a
// point is never accepted already half-expired.
inline constexpr double kMaxSampleAgeSeconds = 0.10;
// Clock jitter tolerance: a sample timestamped slightly in the future is fine.
inline constexpr double kClockSkewSeconds = 0.001;
inline constexpr float kMinCameraDistance = 0.10f;
// The camera trails the shooter, and callers measure their range limit from
// the shooter, so camera-to-point distance may exceed it by the standoff.
inline constexpr float kCameraStandoffSlack = 12.0f;
inline constexpr float kMinForwardDistance = 0.05f;

enum class Reject : uint8_t { None, NonFinite, Stale, TooClose, TooFar, BehindCamera };

struct View {
    Vec3 origin{};
    Vec3 forward{};
    bool valid = false; // false: camera-relative checks are skipped, not failed
};

struct Limits {
    float maxDistance = 0.0f;   // caller's range limit in metres; must be finite and positive
    bool requireInFront = true; // false for omnidirectional consumers (silent aim without an FOV circle)
};

inline bool Finite(const Vec3& value) {
    return std::isfinite(value.x) && std::isfinite(value.y) && std::isfinite(value.z);
}

inline Reject Validate(const Vec3& point, const View& camera, double sampleAgeSeconds, const Limits& limits) {
    if (!Finite(point)) return Reject::NonFinite;
    if (!std::isfinite(sampleAgeSeconds) || sampleAgeSeconds < -kClockSkewSeconds ||
        sampleAgeSeconds > kMaxSampleAgeSeconds) return Reject::Stale;
    if (!std::isfinite(limits.maxDistance) || limits.maxDistance <= 0.0f) return Reject::TooFar;
    if (!camera.valid || !Finite(camera.origin) || !Finite(camera.forward)) return Reject::None;

    const double dx = static_cast<double>(point.x) - camera.origin.x;
    const double dy = static_cast<double>(point.y) - camera.origin.y;
    const double dz = static_cast<double>(point.z) - camera.origin.z;
    const double distanceSq = dx * dx + dy * dy + dz * dz;
    if (!std::isfinite(distanceSq)) return Reject::NonFinite;
    const double minimum = static_cast<double>(kMinCameraDistance);
    const double maximum = static_cast<double>(limits.maxDistance) + static_cast<double>(kCameraStandoffSlack);
    if (distanceSq < minimum * minimum) return Reject::TooClose;
    if (distanceSq > maximum * maximum) return Reject::TooFar;

    if (limits.requireInFront) {
        const double forwardSq = static_cast<double>(camera.forward.x) * camera.forward.x +
            static_cast<double>(camera.forward.y) * camera.forward.y +
            static_cast<double>(camera.forward.z) * camera.forward.z;
        if (forwardSq < 0.25) return Reject::None; // not a direction: nothing to be in front of
        const double along = (dx * camera.forward.x + dy * camera.forward.y + dz * camera.forward.z) /
            std::sqrt(forwardSq);
        if (along < static_cast<double>(kMinForwardDistance)) return Reject::BehindCamera;
    }
    return Reject::None;
}

inline const char* Name(Reject reason) {
    switch (reason) {
        case Reject::None: return "accepted";
        case Reject::NonFinite: return "non-finite point";
        case Reject::Stale: return "stale sample";
        case Reject::TooClose: return "too close to camera";
        case Reject::TooFar: return "too far";
        case Reject::BehindCamera: return "behind camera";
    }
    return "unknown";
}

} // namespace rr::target_point
