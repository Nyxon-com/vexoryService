#include "esp_geometry.h"
#include "target_point.h"
#include <array>
#include <chrono>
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

bool Zero(rr::esp::Point point) {
    return point.x == 0.0f && point.y == 0.0f;
}

rr::esp::Matrix Identity() {
    rr::esp::Matrix result{};
    result.m[0] = result.m[5] = result.m[10] = result.m[15] = 1.0f;
    return result;
}

void TestProjection() {
    // The view rotates around Y and translates; the perspective matrix changes W.
    // Expected values are calculated from their row equations, independently of Multiply.
    const rr::esp::Matrix view{{
        0.0f, 0.0f, 1.0f, 0.0f,
        0.0f, 1.0f, 0.0f, 0.0f,
        -1.0f, 0.0f, 0.0f, 0.0f,
        3.0f, -2.0f, 4.0f, 1.0f
    }};
    const rr::esp::Matrix projection{{
        2.0f, 0.0f, 0.0f, 0.0f,
        0.0f, 3.0f, 0.0f, 0.0f,
        0.0f, 0.0f, -1.25f, -1.0f,
        0.0f, 0.0f, -2.25f, 0.0f
    }};
    const std::array<float, 16> expected{{
        0.0f, 0.0f, -1.25f, -1.0f,
        0.0f, 3.0f, 0.0f, 0.0f,
        -2.0f, 0.0f, 0.0f, 0.0f,
        6.0f, -6.0f, -7.25f, -4.0f
    }};
    const auto combined = rr::esp::Multiply(projection, view);
    bool productMatches = true;
    for (size_t i = 0; i < expected.size(); ++i)
        productMatches = productMatches && Near(combined.m[i], expected[i]);
    Check(productMatches, "multiply nonidentity column-major projection and rotated translated view");
    Check(rr::esp::Finite(combined), "accept finite combined matrix");

    rr::esp::Point point{};
    const rr::Vec3 world{-8.0f, 3.0f, 2.0f};
    Check(rr::esp::Project(combined, {}, world, 1920, 1080, point) &&
        Near(point.x, 1440.0f) && Near(point.y, 135.0f),
        "project nonidentity matrix with perspective divide and top-left Y");

    const rr::esp::Viewport inset{0.125f, 0.25f, 0.5f, 0.5f};
    Check(rr::esp::Project(combined, inset, world, 1920, 1080, point) &&
        Near(point.x, 960.0f) && Near(point.y, 337.5f),
        "map into normalized camera viewport with bottom-left origin");
    Check(rr::esp::Project(combined, inset, world, 1280, 720, point) &&
        Near(point.x, 640.0f) && Near(point.y, 225.0f),
        "map the same camera viewport after back-buffer resize");
    Check(rr::esp::Project(Identity(), {}, {-1.0f, -1.0f, 0.0f}, 1920, 1080, point) &&
        Near(point.x, 0.0f) && Near(point.y, 1080.0f), "map lower-left clip-space boundary");
    Check(rr::esp::Project(Identity(), {}, {1.0f, 1.0f, 0.0f}, 1920, 1080, point) &&
        Near(point.x, 1920.0f) && Near(point.y, 0.0f), "map upper-right clip-space boundary");
    Check(!rr::esp::Project(combined, {}, {-3.0f, 3.0f, 2.0f}, 1920, 1080, point),
        "reject point behind camera");
    Check(!rr::esp::Project(combined, {}, {-4.0001f, 3.0f, 2.0f}, 1920, 1080, point),
        "reject unstable divide near the camera plane");
    Check(!rr::esp::Project(combined, {}, world, 0, 1080, point) &&
        !rr::esp::Project(combined, {}, world, 1920, -1, point), "reject invalid back-buffer dimensions");

    const float nan = std::numeric_limits<float>::quiet_NaN();
    const float infinity = std::numeric_limits<float>::infinity();
    Check(!rr::esp::Project(combined, {}, {nan, 3.0f, 2.0f}, 1920, 1080, point) &&
        !rr::esp::Project(combined, {}, {-8.0f, infinity, 2.0f}, 1920, 1080, point),
        "reject non-finite world coordinates");
    auto malformed = combined;
    malformed.m[12] = nan;
    Check(!rr::esp::Finite(malformed) &&
        !rr::esp::Project(malformed, {}, world, 1920, 1080, point),
        "reject non-finite projected matrix components");
    malformed = combined;
    malformed.m[2] = infinity;
    Check(!rr::esp::Finite(malformed), "validate matrix elements outside XYW projection");
    Check(!rr::esp::Project(combined, {nan, 0.0f, 1.0f, 1.0f}, world, 1920, 1080, point),
        "reject non-finite viewport mapping");
    Check(!rr::esp::Project(combined, {0.0f, infinity, 1.0f, 1.0f}, world, 1920, 1080, point) &&
        !rr::esp::Project(combined, {0.0f, 0.0f, nan, 1.0f}, world, 1920, 1080, point) &&
        !rr::esp::Project(combined, {0.0f, 0.0f, 1.0f, infinity}, world, 1920, 1080, point),
        "reject every non-finite viewport component");
    Check(!rr::esp::Project(combined, {0.0f, 0.0f, 0.0f, 1.0f}, world, 1920, 1080, point) &&
        !rr::esp::Project(combined, {0.0f, 0.0f, 1.0f, -1.0f}, world, 1920, 1080, point),
        "reject empty and inverted camera viewports");
}

void TestPrediction() {
    const auto velocity = rr::esp::Velocity({100.0f, 100.0f}, {103.0f, 96.0f}, 0.02, 1920, 1080);
    Check(Near(velocity.x, 150.0f) && Near(velocity.y, -200.0f),
        "derive pixels-per-second velocity from successive samples");
    Check(Zero(rr::esp::PredictionOffset(velocity, 0.0, 0.02, true)),
        "display current sample immediately without adding smoothing delay");
    const auto shortPrediction = rr::esp::PredictionOffset(velocity, 0.005, 0.02, true);
    Check(Near(shortPrediction.x, 0.75f) && Near(shortPrediction.y, -1.0f),
        "predict motion only for elapsed sample age");
    const auto capped = rr::esp::PredictionOffset({1000.0f, -500.0f}, 1.0, 0.1, true);
    Check(Near(capped.x, 25.0f) && Near(capped.y, -12.5f),
        "cap prediction horizon to twenty-five milliseconds");
    const auto sampleCapped = rr::esp::PredictionOffset({1000.0f, -500.0f}, 0.02, 0.01, true);
    Check(Near(sampleCapped.x, 10.0f) && Near(sampleCapped.y, -5.0f),
        "bound prediction by measured sample interval");
    Check(Zero(rr::esp::PredictionOffset(velocity, 0.01, 0.02, false)),
        "disable extrapolation when smoothing is off");
    Check(Zero(rr::esp::PredictionOffset(velocity, -0.01, 0.02, true)) &&
        Zero(rr::esp::PredictionOffset(velocity, 0.01, -0.02, true)),
        "reject extrapolation into negative time");

    Check(Zero(rr::esp::Velocity({}, {1.0f, 1.0f}, 0.0009, 1920, 1080)),
        "reset velocity for unstable short sample intervals");
    Check(Zero(rr::esp::Velocity({}, {1.0f, 1.0f}, 0.201, 1920, 1080)),
        "reset velocity when sample history is stale");
    Check(Zero(rr::esp::Velocity({}, {1.0f, 1.0f}, 0.02, 0, 1080)),
        "reset velocity for invalid viewport dimensions");
    const auto discontinuity = rr::esp::Velocity({10.0f, 20.0f}, {161.0f, 20.0f}, 0.1, 300, 400);
    Check(Zero(discontinuity), "reset velocity after a thirty-percent-diagonal discontinuity");
    Check(Zero(rr::esp::PredictionOffset(discontinuity, 0.01, 0.1, true)),
        "avoid an extrapolated trail after discontinuity reset");
    const auto boundary = rr::esp::Velocity({10.0f, 20.0f}, {160.0f, 20.0f}, 0.1, 300, 400);
    Check(Near(boundary.x, 1500.0f) && Near(boundary.y, 0.0f),
        "accept velocity at the discontinuity boundary");

    const double nan = std::numeric_limits<double>::quiet_NaN();
    const float floatNan = std::numeric_limits<float>::quiet_NaN();
    Check(Zero(rr::esp::Velocity({}, {floatNan, 1.0f}, 0.02, 1920, 1080)),
        "reset velocity for non-finite coordinates");
    Check(Zero(rr::esp::Velocity({}, {1.0f, 1.0f}, nan, 1920, 1080)),
        "reset velocity for non-finite sample interval");
    Check(Zero(rr::esp::PredictionOffset(velocity, nan, 0.02, true)) &&
        Zero(rr::esp::PredictionOffset(velocity, 0.01, nan, true)) &&
        Zero(rr::esp::PredictionOffset({floatNan, 1.0f}, 0.01, 0.02, true)),
        "reject non-finite prediction age, interval and velocity");
}

void TestRoleColors() {
    constexpr uint32_t green = 0xF069D334u;
    constexpr uint32_t blue = 0xF0FF9740u;
    constexpr uint32_t red = 0xF03F3FF4u;
    constexpr uint32_t neutral = 0xF0EFE7E1u;
    Check(rr::esp::RoleColor(3, false) == blue, "police use exact blue RGBA channels");
    Check(rr::esp::RoleColor(2, false) == red, "criminals use exact red RGBA channels");
    Check(rr::esp::RoleColor(5, false) == red, "prisoners use the criminal red");
    Check(rr::esp::RoleColor(-1, false) == neutral, "unknown roles use neutral color");
    Check(rr::esp::RoleColor(3, true) == green && rr::esp::RoleColor(2, true) == green &&
        rr::esp::RoleColor(5, true) == green && rr::esp::RoleColor(-1, true) == green,
        "party and clan alliance takes color priority over every role");
}

constexpr size_t kPointsPerBatch = rr::esp::kMaxTargets * 18;
using BenchmarkPoints = std::array<rr::Vec3, kPointsPerBatch>;

__declspec(noinline) double ProjectBatch(const rr::esp::Matrix& matrix,
    const BenchmarkPoints& points, int width, int height) {
    double checksum = 0.0;
    for (const auto& world : points) {
        rr::esp::Point projected{};
        if (rr::esp::Project(matrix, {}, world, width, height, projected))
            checksum += static_cast<double>(projected.x) * 0.125 + projected.y;
    }
    return checksum;
}

void BenchmarkProjection() {
    BenchmarkPoints points{};
    for (size_t i = 0; i < points.size(); ++i) {
        points[i] = {static_cast<float>(static_cast<int>(i % 37) - 18) * 0.3f,
            static_cast<float>(i % 18) * 0.1f, 5.0f + static_cast<float>(i % 101) * 0.25f};
    }
    auto matrix = Identity();
    matrix.m[11] = 1.0f;
    matrix.m[15] = 0.0f;
    double checksum = 0.0;
    for (int i = 0; i < 32; ++i) checksum += ProjectBatch(matrix, points, 1920, 1080);

    constexpr int kBatches = 1000;
    const auto start = std::chrono::steady_clock::now();
    for (int i = 0; i < kBatches; ++i) {
        matrix.m[12] = static_cast<float>(i & 31) * 0.001f;
        checksum += ProjectBatch(matrix, points, 1920, 1080);
    }
    const auto stop = std::chrono::steady_clock::now();
    const double elapsedSeconds = std::chrono::duration<double>(stop - start).count();
    Check(std::isfinite(checksum) && checksum > 0.0 && elapsedSeconds > 0.0,
        "consume deterministic benchmark results");
    std::printf("BENCH: %zu points/batch, %d batches, %.3f us/batch, %.3f ns/point, checksum %.3f\n",
        kPointsPerBatch, kBatches, elapsedSeconds * 1.0e6 / kBatches,
        elapsedSeconds * 1.0e9 / (kBatches * static_cast<double>(kPointsPerBatch)), checksum);
}

void TestTargetPointValidation() {
    using namespace rr::target_point;
    const rr::Vec3 origin{10.0f, 5.0f, -3.0f};
    const View camera{origin, {0.0f, 0.0f, 1.0f}, true};
    const Limits limits{100.0f, true};
    const auto at = [&](float x, float y, float z) { return rr::Vec3{origin.x + x, origin.y + y, origin.z + z}; };
    const float nan = std::numeric_limits<float>::quiet_NaN();
    const float inf = std::numeric_limits<float>::infinity();

    Check(Validate(at(0.0f, 1.0f, 20.0f), camera, 0.0, limits) == Reject::None,
        "accept a fresh point in front of the camera");
    Check(Validate(at(0.0f, 1.0f, 20.0f), camera, kMaxSampleAgeSeconds, limits) == Reject::None,
        "accept a sample exactly at the age limit");
    Check(Validate(at(0.0f, 1.0f, 20.0f), camera, -0.0005, limits) == Reject::None,
        "tolerate sub-millisecond clock skew");

    Check(Validate({nan, 0.0f, 5.0f}, camera, 0.0, limits) == Reject::NonFinite &&
        Validate({0.0f, inf, 5.0f}, camera, 0.0, limits) == Reject::NonFinite &&
        Validate({0.0f, 0.0f, -inf}, camera, 0.0, limits) == Reject::NonFinite,
        "reject every non-finite axis");
    Check(Validate({1.0e30f, 1.0e30f, 1.0e30f}, camera, 0.0, limits) == Reject::TooFar,
        "reject absurd coordinates instead of overflowing the distance");

    Check(Validate(at(0.0f, 0.0f, 20.0f), camera, kMaxSampleAgeSeconds + 0.001, limits) == Reject::Stale &&
        Validate(at(0.0f, 0.0f, 20.0f), camera, -0.05, limits) == Reject::Stale &&
        Validate(at(0.0f, 0.0f, 20.0f), camera, nan, limits) == Reject::Stale &&
        Validate(at(0.0f, 0.0f, 20.0f), camera, inf, limits) == Reject::Stale,
        "reject old, future and non-finite sample ages");
    Check(kMaxSampleAgeSeconds < 0.15, "age limit stays below the consumers' 150 ms target lifetime");

    Check(Validate(at(0.0f, 0.0f, 0.05f), camera, 0.0, limits) == Reject::TooClose,
        "reject a point inside the camera's minimum distance");
    Check(Validate(at(0.0f, 0.0f, 100.0f + kCameraStandoffSlack - 0.5f), camera, 0.0, limits) == Reject::None &&
        Validate(at(0.0f, 0.0f, 100.0f + kCameraStandoffSlack + 0.5f), camera, 0.0, limits) == Reject::TooFar,
        "range limit applies from the camera with the standoff slack");
    Check(Validate(at(0.0f, 0.0f, 20.0f), camera, 0.0, {nan, true}) == Reject::TooFar &&
        Validate(at(0.0f, 0.0f, 20.0f), camera, 0.0, {0.0f, true}) == Reject::TooFar &&
        Validate(at(0.0f, 0.0f, 20.0f), camera, 0.0, {-5.0f, true}) == Reject::TooFar,
        "an invalid range limit admits nothing");

    Check(Validate(at(0.0f, 0.0f, -20.0f), camera, 0.0, limits) == Reject::BehindCamera &&
        Validate(at(30.0f, 0.0f, 0.0f), camera, 0.0, limits) == Reject::BehindCamera,
        "reject points behind or beside the camera plane");
    Check(Validate(at(0.0f, 0.0f, -20.0f), camera, 0.0, {100.0f, false}) == Reject::None,
        "omnidirectional consumers may use points behind the camera");
    const View pitched{origin, {0.0f, 0.7071068f, 0.7071068f}, true};
    Check(Validate(at(0.0f, 20.0f, 0.1f), pitched, 0.0, limits) == Reject::None &&
        Validate(at(0.0f, -20.0f, 0.1f), pitched, 0.0, limits) == Reject::BehindCamera,
        "in-front test follows the camera forward axis including pitch");
    Check(Validate(at(0.0f, 0.0f, 20.0f), {origin, {0.0f, 0.0f, 3.0f}, true}, 0.0, limits) == Reject::None,
        "forward vector length does not change the in-front test");

    Check(Validate(at(0.0f, 0.0f, -20.0f), View{}, 0.0, limits) == Reject::None &&
        Validate(at(0.0f, 0.0f, -20.0f), {origin, {nan, 0.0f, 1.0f}, true}, 0.0, limits) == Reject::None &&
        Validate(at(0.0f, 0.0f, -20.0f), {origin, {0.0f, 0.0f, 0.0f}, true}, 0.0, limits) == Reject::None,
        "unavailable camera skips only the camera-relative checks");
    Check(Validate({nan, 0.0f, 0.0f}, View{}, 0.0, limits) == Reject::NonFinite &&
        Validate(at(0.0f, 0.0f, 20.0f), View{}, 1.0, limits) == Reject::Stale,
        "finiteness and age are enforced without a camera");
}

} // namespace

int main() {
    TestTargetPointValidation();
    TestProjection();
    TestPrediction();
    TestRoleColors();
    BenchmarkProjection();
    std::printf("PASS: %d ESP geometry checks\n", checks);
}
