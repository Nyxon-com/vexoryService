#pragma once
#include "config.h"
#include <windows.h>
#include <algorithm>
#include <cmath>
#include <cstdint>

namespace rr::esp {

inline constexpr size_t kMaxTargets = 256;
inline constexpr double kDiscoveryInterval = 0.10;
inline constexpr double kMetadataInterval = 0.15;
inline constexpr double kStaleFrameSeconds = 0.20;
inline constexpr double kMaxPredictionSeconds = 0.025;
inline constexpr double kCameraCallbackTimeout = 0.10;
inline constexpr float kTeleportDistance = 12.0f;
inline constexpr float kProjectionChangeEpsilon = 0.0001f;
inline constexpr float kMinBoneBoxHeightPx = 12.0f;
inline constexpr size_t kMinBoneBoxJoints = 4;

struct Point {
    float x = 0.0f;
    float y = 0.0f;
};

// Unity's Matrix4x4 fields are laid out column by column.
struct Matrix {
    float m[16]{};
};

struct Viewport {
    float x = 0.0f;
    float y = 0.0f;
    float width = 1.0f;
    float height = 1.0f;
};

inline Matrix Multiply(const Matrix& a, const Matrix& b) {
    Matrix result{};
    for (int col = 0; col < 4; ++col)
        for (int row = 0; row < 4; ++row)
            for (int k = 0; k < 4; ++k)
                result.m[col * 4 + row] += a.m[k * 4 + row] * b.m[col * 4 + k];
    return result;
}

inline bool Finite(const Matrix& value) {
    for (float element : value.m) if (!std::isfinite(element)) return false;
    return true;
}

inline bool Project(const Matrix& viewProjection, const Viewport& viewport,
                    const Vec3& world, int width, int height, Point& out) {
    if (width <= 0 || height <= 0 || !std::isfinite(viewport.x) || !std::isfinite(viewport.y) ||
        !std::isfinite(viewport.width) || !std::isfinite(viewport.height) ||
        viewport.width <= 0.0f || viewport.height <= 0.0f || !std::isfinite(world.x) ||
        !std::isfinite(world.y) || !std::isfinite(world.z)) return false;
    const auto& m = viewProjection.m;
    const float clipX = m[0] * world.x + m[4] * world.y + m[8] * world.z + m[12];
    const float clipY = m[1] * world.x + m[5] * world.y + m[9] * world.z + m[13];
    const float clipW = m[3] * world.x + m[7] * world.y + m[11] * world.z + m[15];
    if (!std::isfinite(clipX) || !std::isfinite(clipY) || !std::isfinite(clipW) || clipW <= 0.001f)
        return false;
    const float normalizedX = clipX / clipW * 0.5f + 0.5f;
    const float normalizedY = clipY / clipW * 0.5f + 0.5f;
    out.x = (viewport.x + normalizedX * viewport.width) * static_cast<float>(width);
    out.y = (1.0f - viewport.y - normalizedY * viewport.height) * static_cast<float>(height);
    return std::isfinite(out.x) && std::isfinite(out.y);
}

// Pixel-space centre of a camera viewport rect. Aim FOV circles are centred
// here, not on the backbuffer centre: the two only coincide for a full-screen
// viewport, and capture/render-scale viewports shift the true centre.
inline Point ViewportCenter(const Viewport& viewport, int width, int height) {
    if (width <= 0 || height <= 0 || !std::isfinite(viewport.x) || !std::isfinite(viewport.y) ||
        !std::isfinite(viewport.width) || !std::isfinite(viewport.height) ||
        viewport.width <= 0.0f || viewport.height <= 0.0f)
        return {static_cast<float>(width) * 0.5f, static_cast<float>(height) * 0.5f};
    return {(viewport.x + viewport.width * 0.5f) * static_cast<float>(width),
            (1.0f - (viewport.y + viewport.height * 0.5f)) * static_cast<float>(height)};
}

inline Point Velocity(Point previous, Point current, double interval, int width, int height) {
    if (!std::isfinite(interval) || interval < 0.001 || interval > kStaleFrameSeconds || width <= 0 || height <= 0) return {};
    const float dx = current.x - previous.x;
    const float dy = current.y - previous.y;
    const float diagonalSq = static_cast<float>(width) * static_cast<float>(width) +
                             static_cast<float>(height) * static_cast<float>(height);
    if (!std::isfinite(dx) || !std::isfinite(dy) || dx * dx + dy * dy > diagonalSq * 0.09f) return {};
    return {dx / static_cast<float>(interval), dy / static_cast<float>(interval)};
}

inline Point PredictionOffset(Point velocity, double age, double sampleInterval, bool smooth) {
    if (!smooth || !std::isfinite(age) || !std::isfinite(sampleInterval) ||
        !std::isfinite(velocity.x) || !std::isfinite(velocity.y)) return {};
    const double horizon = (std::min)(kMaxPredictionSeconds, (std::max)(0.0, sampleInterval));
    const float elapsed = static_cast<float>(std::clamp(age, 0.0, horizon));
    return {velocity.x * elapsed, velocity.y * elapsed};
}

inline uint32_t RoleColor(int role, bool ally) {
    constexpr auto pack = [](uint32_t r, uint32_t g, uint32_t b) {
        return r | (g << 8) | (b << 16) | (240u << 24);
    };
    if (ally) return pack(52, 211, 105);
    if (role == 3) return pack(64, 151, 255);
    if (role == 2 || role == 5) return pack(244, 63, 63);
    return pack(225, 231, 239);
}

struct SharedCameraProjection {
    Matrix viewProjection{};
    Viewport viewport{};
    int width = 0;
    int height = 0;
    ULONGLONG updatedMs = 0;
    bool valid = false;
};

namespace detail {
inline SRWLOCK g_sharedProjLock = SRWLOCK_INIT;
inline SharedCameraProjection g_sharedProj{};
} // namespace detail

inline void PublishCameraProjection(const Matrix& viewProjection, const Viewport& viewport,
                                    int width, int height) {
    if (width <= 0 || height <= 0 || !Finite(viewProjection)) return;
    AcquireSRWLockExclusive(&detail::g_sharedProjLock);
    detail::g_sharedProj.viewProjection = viewProjection;
    detail::g_sharedProj.viewport = viewport;
    detail::g_sharedProj.width = width;
    detail::g_sharedProj.height = height;
    detail::g_sharedProj.updatedMs = GetTickCount64();
    detail::g_sharedProj.valid = true;
    ReleaseSRWLockExclusive(&detail::g_sharedProjLock);
}

inline bool ReadCameraProjection(SharedCameraProjection& out) {
    AcquireSRWLockShared(&detail::g_sharedProjLock);
    out = detail::g_sharedProj;
    ReleaseSRWLockShared(&detail::g_sharedProjLock);
    return out.valid && out.width > 0 && out.height > 0;
}

} // namespace rr::esp
