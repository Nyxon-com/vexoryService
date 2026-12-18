#pragma once
#include "esp_visuals.h"

namespace rr::test {
inline esp_visuals::Character EspCharacter(float center, float top, float height, int id,
                                         const char* weapon = "kl545_m2") {
    esp_visuals::Character c{};
    c.entityId = id; c.isPlayer = true; c.role = 3; c.health = 78; c.maxHealth = 100; c.distanceM = 24;
    c.boxLeft = center - height * 0.25f; c.boxRight = center + height * 0.25f;
    c.boxTop = top; c.boxBottom = top + height;
    c.headX = center; c.headY = top + height * 0.08f; c.footX = center; c.footY = top + height;
    constexpr std::array<esp::Point,pose::kJointCount> points{{
        {0,0.54f},{0,0.43f},{0,0.29f},{0,0.18f},{0,0.08f},
        {-0.13f,0.26f},{-0.18f,0.31f},{-0.24f,0.44f},{-0.21f,0.56f},
        {0.13f,0.26f},{0.18f,0.31f},{0.24f,0.44f},{0.21f,0.56f},
        {-0.09f,0.57f},{-0.12f,0.76f},{-0.14f,0.98f},{0.09f,0.57f},{0.12f,0.76f},{0.14f,0.98f}
    }};
    for (size_t i = 0; i < points.size(); ++i) {
        c.joints[i] = {center + points[i].x * height,top + points[i].y * height};
        c.jointMask |= uint32_t{1} << i;
    }
    c.weapon = weapon_esp::DescribeId(weapon); return c;
}
} // namespace rr::test
