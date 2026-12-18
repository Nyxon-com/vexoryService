#pragma once

#include <algorithm>
#include <array>
#include <cmath>
#include <cstdint>

namespace rr::menu {

// A two-times-resolution ink wash. The extra margin lets the viewport drift
// without regenerating the texture or sampling beyond its edges.
struct Landscape {
    static constexpr int width = 432, height = 376;
    std::array<uint32_t, width * height> pixels{};

    Landscape() {
        constexpr int shore = 264;
        constexpr float moonX = 284, moonY = 123, radius = 29;
        for (int x = 0; x < width; ++x) {
            const float dx = x - moonX;
            const float farRidge = 206 - 58 * Peak(x, 109, 146) - 42 * Peak(x, 370, 111)
                + Roughness(x);
            const float middleRidge = 224 - 66 * Peak(x, 434, 221) - 29 * Peak(x, 19, 110)
                + 0.6f * Roughness(x + 530);
            const float nearRidge = 250 - 49 * Peak(x, 0, 250) - 25 * Peak(x, 418, 99)
                + 0.45f * Roughness(x + 163);
            for (int y = 0; y < shore; ++y) {
                const float dy = (y - moonY) * 322.0f / height;
                const float distance = std::sqrt(dx * dx + dy * dy);
                const float haze = (std::max)(0.0f, 1.0f - distance / 190);
                float ink = 0.52f * Fade((y - 10) / 190.0f) + 0.25f * haze * haze;
                if (distance < radius + 1) ink += (0.99f - ink) * Fade((radius + 1 - distance) * 0.5f);
                if (y >= farRidge) ink = 0.30f + 0.16f * Fade((y - farRidge) / 72);
                if (y >= middleRidge) ink = 0.145f + 0.16f * Fade((y - middleRidge) / 47);
                if (y >= nearRidge) ink = 0.058f + 0.095f * Fade((y - nearRidge) / 32);
                Set(x, y, ink);
            }
            if (x % 3 == 0) Pine(x - 2, static_cast<int>(nearRidge) + 3, 5 + Random(14), 0.06f);
        }

        for (int i = 0; i < 53; ++i) {
            const int x = Random(width - 1), y = 21 + Random(113);
            if (std::hypot(x - moonX, y - moonY) < radius + 8) continue;
            const float strength = (0.32f + Random(50) * 0.01f) * Fade(y / 65.0f);
            Set(x, y, strength);
            if (i % 3 == 0) Set(x + 1, y, strength);
        }

        // Broken horizontal highlights on the lake.
        for (int y = shore; y < height; ++y) {
            const float depth = (y - shore) / static_cast<float>(height - shore);
            const float reflection = moonX - 18 + Random(37);
            float ripple = 0;
            for (int x = 0; x < width; ++x) {
                if (Random(12) == 0) ripple = Random(21) * 0.006f;
                const float light = Peak(x, reflection, 21 + 36 * depth);
                Set(x, y, (0.24f + ripple + 0.31f * light) * (1 - Fade(depth)));
            }
        }

        for (int x = 0; x < width; ++x) {
            const int bank = static_cast<int>(319 - 73 * Peak(x, 0, 205)
                - 57 * Peak(x, 432, 143) + 0.33f * Roughness(x));
            for (int y = bank; y < height; ++y) Set(x, y, 0.022f * (height - y) / 105);
            if (x % 6 == 0) Pine(x - 8, bank + 4, 10 + Random(34), 0.022f);
        }
        Pine(19, 280, 130, 0);
        Pine(47, 282, 176, 0);
        Pine(80, 298, 121, 0);
        Pine(105, 300, 75, 0);
        Pine(133, 315, 98, 0);
        Pine(361, 310, 71, 0);
        Pine(389, 287, 96, 0);
        Pine(413, 290, 142, 0);
    }

private:
    uint32_t seed = 7943;

    int Random(int limit) {
        seed = seed * 1664525u + 1013904223u;
        return static_cast<int>((seed >> 8) % limit);
    }
    static float Fade(float t) {
        t = std::clamp(t, 0.0f, 1.0f);
        return t * t * (3 - 2 * t);
    }
    static float Peak(int x, float center, float span) {
        return (std::max)(0.0f, 1 - std::abs(x - center) / span);
    }
    float Roughness(int x) {
        return 6 * std::sin(x * 0.058f) + 3 * std::sin(x * 0.145f)
            + 1.3f * std::sin(x * 0.421f) + Random(4) - 2;
    }
    void Set(int x, int y, float amount) {
        if (x < 0 || x >= width || y < 0 || y >= height) return;
        const auto alpha = static_cast<uint32_t>(std::clamp(amount, 0.0f, 1.0f) * 255);
        pixels[y * width + x] = 0x00FFFFFFu | (alpha << 24);
    }
    void Pine(int x, int base, int size, float ink) {
        for (int j = 0; j < size; ++j) {
            const int y = base - size + j;
            Set(x, y, ink);
            if (j % 3 != 0 || j * 10 > size * 9) continue;
            for (int sign : {-1, 1}) {
                const int reach = 1 + j * (9 + Random(10)) / 100;
                for (int i = 0; i < reach; ++i) {
                    const int end = y + i / 2 + Random(3);
                    for (int k = 0; k <= 1 + (reach - i) / 3; ++k)
                        Set(x + sign * i, end + k, ink);
                }
            }
        }
    }
};

} // namespace rr::menu
