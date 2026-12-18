#include "aim_prediction.h"
#include <cmath>

namespace rr::aim_prediction {
namespace {

constexpr float kMinLeadSpeedSq = kMinLeadSpeed * kMinLeadSpeed;

bool Finite(const Vec3& v) {
    return std::isfinite(v.x) && std::isfinite(v.y) && std::isfinite(v.z);
}

} // namespace

MotionState UpdateMotion(const MotionState& prev, const Vec3& measuredVelocity,
                          double now, float maxSpeed, float maxAccel) {
    MotionState next{};
    const float speedSq = measuredVelocity.x * measuredVelocity.x +
                           measuredVelocity.y * measuredVelocity.y +
                           measuredVelocity.z * measuredVelocity.z;
    const bool speedPlausible = Finite(measuredVelocity) && std::isfinite(speedSq) &&
                                 maxSpeed > 0.0f && speedSq <= maxSpeed * maxSpeed;
    next.velocity = speedPlausible ? measuredVelocity : Vec3{};
    next.hasVelocity = speedPlausible;
    next.lastUpdate = now;

    if (!speedPlausible || !prev.hasVelocity || !std::isfinite(now) || !std::isfinite(prev.lastUpdate)) {
        // No continuous, trustworthy history to differentiate: start clean
        // rather than carrying a stale acceleration estimate across the gap.
        return next;
    }
    const double dt = now - prev.lastUpdate;
    if (!(dt >= static_cast<double>(kMinAccelDt)) || dt > static_cast<double>(kMaxAccelDt)) {
        return next;
    }

    const float invDt = static_cast<float>(1.0 / dt);
    Vec3 accel{
        (next.velocity.x - prev.velocity.x) * invDt,
        (next.velocity.y - prev.velocity.y) * invDt,
        (next.velocity.z - prev.velocity.z) * invDt
    };
    const float accelSq = accel.x * accel.x + accel.y * accel.y + accel.z * accel.z;
    if (!Finite(accel) || !std::isfinite(accelSq)) return next;
    if (maxAccel > 0.0f && accelSq > maxAccel * maxAccel) {
        const float scale = maxAccel / std::sqrt(accelSq);
        accel.x *= scale;
        accel.y *= scale;
        accel.z *= scale;
    }

    // Light exponential smoothing so one noisy sample can't whip the lead;
    // two consecutive frames agreeing on a direction confirm it quickly.
    constexpr float kAccelBlend = 0.5f;
    next.acceleration = {
        prev.acceleration.x * (1.0f - kAccelBlend) + accel.x * kAccelBlend,
        prev.acceleration.y * (1.0f - kAccelBlend) + accel.y * kAccelBlend,
        prev.acceleration.z * (1.0f - kAccelBlend) + accel.z * kAccelBlend
    };
    return next;
}

Vec3 PredictPosition(const Vec3& point, const MotionState& motion, float leadSeconds,
                      float maxLeadMeters, float strength, bool useAcceleration) {
    if (!Finite(point) || !std::isfinite(leadSeconds) || !std::isfinite(strength) ||
        !std::isfinite(maxLeadMeters) || leadSeconds <= 0.0f || strength <= 0.0f || maxLeadMeters <= 0.0f) {
        return point;
    }
    const float speedSq = motion.velocity.x * motion.velocity.x +
                          motion.velocity.y * motion.velocity.y +
                          motion.velocity.z * motion.velocity.z;
    if (!motion.hasVelocity || !std::isfinite(speedSq) || speedSq < kMinLeadSpeedSq) {
        return point;
    }

    const float t = leadSeconds * strength;
    Vec3 delta{motion.velocity.x * t, motion.velocity.y * t, motion.velocity.z * t};
    if (useAcceleration && Finite(motion.acceleration)) {
        const float halfT2 = 0.5f * t * t;
        delta.x += motion.acceleration.x * halfT2;
        delta.y += motion.acceleration.y * halfT2;
        delta.z += motion.acceleration.z * halfT2;
    }

    const float dispSq = delta.x * delta.x + delta.y * delta.y + delta.z * delta.z;
    if (!std::isfinite(dispSq) || dispSq <= 0.0f) return point;
    if (dispSq > maxLeadMeters * maxLeadMeters) {
        const float scale = maxLeadMeters / std::sqrt(dispSq);
        delta.x *= scale;
        delta.y *= scale;
        delta.z *= scale;
    }
    return {point.x + delta.x, point.y + delta.y, point.z + delta.z};
}

} // namespace rr::aim_prediction
