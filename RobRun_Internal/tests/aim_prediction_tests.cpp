#include "aim_prediction.h"
#include <cmath>
#include <cstdio>
#include <cstdlib>
#include <limits>

namespace {

int checks = 0;

void Check(bool value, const char* label) {
    ++checks;
    if (!value) {
        std::fprintf(stderr, "FAIL: %s\n", label);
        std::exit(1);
    }
}

bool Near(float actual, float expected, float tolerance = 0.001f) {
    return std::isfinite(actual) && std::fabs(actual - expected) <= tolerance;
}

bool NearPoint(rr::Vec3 actual, rr::Vec3 expected, float tolerance = 0.001f) {
    return Near(actual.x, expected.x, tolerance) && Near(actual.y, expected.y, tolerance) &&
           Near(actual.z, expected.z, tolerance);
}

using rr::Vec3;
using rr::aim_prediction::MotionState;
using rr::aim_prediction::PredictPosition;
using rr::aim_prediction::UpdateMotion;

void TestUpdateMotion() {
    MotionState state{};
    Check(!state.hasVelocity, "fresh motion state starts with no velocity");

    state = UpdateMotion(state, {3.0f, 0.0f, 0.0f}, 1.0, 10.0f, 30.0f);
    Check(state.hasVelocity && NearPoint(state.velocity, {3.0f, 0.0f, 0.0f}),
        "accept first plausible velocity sample");
    Check(NearPoint(state.acceleration, {0.0f, 0.0f, 0.0f}),
        "no acceleration without a prior sample to differentiate against");

    // Constant velocity across a normal frame gap: acceleration stays zero.
    state = UpdateMotion(state, {3.0f, 0.0f, 0.0f}, 1.016, 10.0f, 30.0f);
    Check(NearPoint(state.acceleration, {0.0f, 0.0f, 0.0f}),
        "constant velocity derives zero acceleration");

    // Velocity doubles over a 16ms step: raw accel = (6-3)/0.016 = 187.5 on X,
    // clamped to maxAccel=30, then blended 50/50 with the previous (zero)
    // estimate, so the result lands at exactly half the clamp.
    state = UpdateMotion(state, {6.0f, 0.0f, 0.0f}, 1.032, 10.0f, 30.0f);
    Check(Near(state.acceleration.x, 15.0f, 0.01f) && Near(state.acceleration.y, 0.0f) &&
        Near(state.acceleration.z, 0.0f), "clamp oversized acceleration before blending it in");

    MotionState gap{};
    gap = UpdateMotion(gap, {5.0f, 0.0f, 0.0f}, 1.0, 10.0f, 30.0f);
    gap = UpdateMotion(gap, {1.0f, 0.0f, 0.0f}, 1.0 + 1.0, 10.0f, 30.0f); // 1s gap, exceeds kMaxAccelDt
    Check(NearPoint(gap.acceleration, {0.0f, 0.0f, 0.0f}),
        "a stale gap past kMaxAccelDt resets acceleration instead of differentiating across it");

    MotionState glitch{};
    glitch = UpdateMotion(glitch, {4.0f, 0.0f, 0.0f}, 2.0, 10.0f, 30.0f);
    glitch = UpdateMotion(glitch, {999.0f, 0.0f, 0.0f}, 2.016, 10.0f, 30.0f); // exceeds maxSpeed
    Check(!glitch.hasVelocity && NearPoint(glitch.velocity, {0.0f, 0.0f, 0.0f}),
        "reject a velocity sample above maxSpeed rather than trust it");

    const float nan = std::numeric_limits<float>::quiet_NaN();
    MotionState bad{};
    bad = UpdateMotion(bad, {nan, 0.0f, 0.0f}, 3.0, 10.0f, 30.0f);
    Check(!bad.hasVelocity, "reject a non-finite velocity sample");

    MotionState duplicate{};
    duplicate = UpdateMotion(duplicate, {2.0f, 0.0f, 0.0f}, 4.0, 10.0f, 30.0f);
    duplicate = UpdateMotion(duplicate, {2.0f, 0.0f, 0.0f}, 4.0, 10.0f, 30.0f); // dt == 0
    Check(NearPoint(duplicate.acceleration, {0.0f, 0.0f, 0.0f}),
        "a zero-length gap is treated as a duplicate sample, not divided by near-zero dt");
}

void TestPredictPosition() {
    const Vec3 point{10.0f, 2.0f, 0.0f};

    MotionState idle{};
    Check(NearPoint(PredictPosition(point, idle, 0.05f, 1.0f, 1.0f, true), point),
        "a target with no velocity sample is returned unchanged");

    MotionState moving{};
    moving.hasVelocity = true;
    moving.velocity = {4.0f, 0.0f, 0.0f};
    Check(NearPoint(PredictPosition(point, moving, 0.05f, 1.0f, 1.0f, false), {10.2f, 2.0f, 0.0f}),
        "first-order lead displaces by velocity * leadSeconds * strength");
    Check(NearPoint(PredictPosition(point, moving, 0.05f, 1.0f, 2.0f, false), {10.4f, 2.0f, 0.0f}),
        "strength scales the lead horizon linearly");
    Check(NearPoint(PredictPosition(point, moving, 0.05f, 1.0f, 0.0f, false), point),
        "zero strength disables lead entirely");

    MotionState accelerating{};
    accelerating.hasVelocity = true;
    accelerating.velocity = {4.0f, 0.0f, 0.0f};
    accelerating.acceleration = {8.0f, 0.0f, 0.0f};
    // t = 0.1: linear term 0.4, quadratic term 0.5*8*0.01 = 0.04 -> 0.44 total.
    Check(NearPoint(PredictPosition(point, accelerating, 0.1f, 1.0f, 1.0f, true), {10.44f, 2.0f, 0.0f}),
        "second-order lead adds the 0.5*a*t^2 term when acceleration is trusted");
    Check(NearPoint(PredictPosition(point, accelerating, 0.1f, 1.0f, 1.0f, false), {10.4f, 2.0f, 0.0f}),
        "useAcceleration=false drops the quadratic term even when acceleration is present");

    MotionState fast{};
    fast.hasVelocity = true;
    fast.velocity = {100.0f, 0.0f, 0.0f};
    const auto clamped = PredictPosition(point, fast, 1.0f, 0.5f, 1.0f, false);
    const float dx = clamped.x - point.x;
    const float dy = clamped.y - point.y;
    const float dz = clamped.z - point.z;
    Check(Near(std::sqrt(dx * dx + dy * dy + dz * dz), 0.5f, 0.01f),
        "an oversized lead displacement is clamped to maxLeadMeters, never discarded outright");

    MotionState slow{};
    slow.hasVelocity = true;
    slow.velocity = {0.05f, 0.0f, 0.0f}; // below kMinLeadSpeed
    Check(NearPoint(PredictPosition(point, slow, 0.05f, 1.0f, 1.0f, true), point),
        "near-stationary targets below kMinLeadSpeed are not led at all");

    const float nan = std::numeric_limits<float>::quiet_NaN();
    MotionState nanPoint{};
    nanPoint.hasVelocity = true;
    nanPoint.velocity = {4.0f, 0.0f, 0.0f};
    const auto echoed = PredictPosition({nan, 0.0f, 0.0f}, nanPoint, 0.05f, 1.0f, 1.0f, true);
    Check(std::isnan(echoed.x) && Near(echoed.y, 0.0f) && Near(echoed.z, 0.0f),
        "a non-finite input point is handed back unchanged rather than propagated through math");
}

} // namespace

int main() {
    TestUpdateMotion();
    TestPredictPosition();
    std::printf("PASS: %d aim prediction checks\n", checks);
}
