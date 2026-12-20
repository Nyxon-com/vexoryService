#pragma once

#include <algorithm>
#include <array>
#include <cmath>
#include <cstdint>
#include <initializer_list>

namespace rr::menu {

// Tintable stroke masks on a 24-unit grid. Bake once so curves and joins
// retain partial pixel coverage when the panel scales down.
struct MenuIcons {
    enum Icon { Target, Eye, Move, Palette, Layers, Sliders, Case, Check, Close, Disc, Figure, Mask, Count };
    static constexpr int cell = 48;
    std::array<uint32_t, cell * cell * Count> pixels{};

    MenuIcons() {
        pixels.fill(0x00FFFFFFu);
        Ring(Target, 12, 12, 7);
        Path(Target, {{12, 2}, {12, 7}});
        Path(Target, {{12, 17}, {12, 22}});
        Path(Target, {{2, 12}, {7, 12}});
        Path(Target, {{17, 12}, {22, 12}});
        Ring(Target, 12, 12, 0, 3);

        Path(Eye, {{1.5f, 12}, {4, 8.5f}, {7, 6}, {10, 5}, {14, 5}, {17, 6},
            {20, 8.5f}, {22.5f, 12}, {20, 15.5f}, {17, 18}, {14, 19}, {10, 19},
            {7, 18}, {4, 15.5f}, {1.5f, 12}});
        Ring(Eye, 12, 12, 3.4f);

        Path(Move, {{3, 8}, {14, 8}, {12, 4}, {21, 12}, {12, 20}, {14, 16}, {3, 16}});
        Path(Move, {{1.5f, 12}, {9, 12}});
        Path(Palette, {{12, 21}, {8, 20}, {5, 18}, {3, 14}, {3, 10}, {5, 6}, {9, 3},
            {14, 3}, {18, 5}, {21, 9}, {21, 13}, {19, 15}, {14, 15}, {13, 16.5f},
            {14, 19}, {13, 20.5f}, {12, 21}});
        for (auto p : {Point{7, 12}, Point{10, 8}, Point{15, 8}})
            Ring(Palette, p.x, p.y, 0, 2.8f);

        Path(Layers, {{2, 8}, {12, 3}, {22, 8}, {12, 13}, {2, 8}});
        Path(Layers, {{2, 12}, {12, 17}, {22, 12}});
        Path(Layers, {{2, 16}, {12, 21}, {22, 16}});
        for (float y : {5.0f, 12.0f, 19.0f}) {
            const float x = y == 12 ? 15.5f : 8.5f;
            Ring(Sliders, x, y, 2.2f);
            Path(Sliders, {{3, y}, {x - 2, y}});
            Path(Sliders, {{x + 2, y}, {21, y}});
        }
        Path(Case, {{4, 7}, {20, 7}, {22, 9}, {22, 18}, {20, 20}, {4, 20},
            {2, 18}, {2, 9}, {4, 7}});
        Path(Case, {{8, 7}, {8, 5}, {9, 4}, {15, 4}, {16, 5}, {16, 7}});
        Path(Case, {{2, 12}, {12, 14}, {22, 12}});
        Path(Case, {{12, 12}, {12, 15}});
        Path(Check, {{5, 12}, {10, 17}, {19, 7}}, 2.8f);
        Path(Close, {{5, 5}, {19, 19}});
        Path(Close, {{19, 5}, {5, 19}});
        Ring(Disc, 12, 12, 0, 21);

        // Character silhouette for the model tabs.
        Ring(Figure, 12, 7.5f, 3.3f);
        Path(Figure, {{4.5f, 21}, {4.5f, 17.5f}, {7.5f, 14.5f}, {16.5f, 14.5f}, {19.5f, 17.5f}, {19.5f, 21}});
        Path(Figure, {{12, 14.5f}, {12, 21}});

        // Stylized visor/mask badge for Skinchanger tab.
        Path(Mask, {{3, 9}, {7, 5}, {17, 5}, {21, 9}, {20, 15.5f}, {15.5f, 19.5f}, {8.5f, 19.5f}, {4, 15.5f}, {3, 9}});
        Ring(Mask, 8.5f, 11.5f, 1.8f);
        Ring(Mask, 15.5f, 11.5f, 1.8f);
    }

private:
    struct Point { float x, y; };

    template<class Distance>
    void Stroke(Icon icon, float weight, Distance distance) {
        for (int y = 0; y < cell; ++y) {
            for (int x = 0; x < cell; ++x) {
                const float d = distance((x + 0.5f) / 2, (y + 0.5f) / 2);
                const float coverage = std::clamp(0.5f + (weight * 0.5f - d) * 0.95f, 0.0f, 1.0f);
                auto& pixel = pixels[(cell * icon + y) * cell + x];
                pixel = (std::max)(pixel, 0x00FFFFFFu | (static_cast<uint32_t>(coverage * 255) << 24));
            }
        }
    }
    void Ring(Icon icon, float x, float y, float radius, float weight = 1.8f) {
        Stroke(icon, weight, [=](float u, float v) {
            return std::abs(std::hypot(u - x, v - y) - radius);
        });
    }
    void Path(Icon icon, std::initializer_list<Point> points, float weight = 1.8f) {
        Point start = *points.begin();
        for (auto point = points.begin() + 1; point != points.end(); ++point) {
            const float dx = point->x - start.x, dy = point->y - start.y;
            Stroke(icon, weight, [=](float u, float v) {
                const float x = u - start.x, y = v - start.y;
                const float t = std::clamp((x * dx + y * dy) / (dx * dx + dy * dy), 0.0f, 1.0f);
                return std::hypot(x - dx * t, y - dy * t);
            });
            start = *point;
        }
    }
};

} // namespace rr::menu
