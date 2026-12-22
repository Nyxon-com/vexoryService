#pragma once
#include "config.h"
#include "entity_pose.h"
#include "esp_geometry.h"
#include "weapon_esp.h"
#include <array>
#include <cstdint>
#include <span>

namespace rr::esp_visuals {

// Draw-only data. Positions are already projected and motion-adjusted by capture.
struct Character {
    int32_t entityId = 0, role = -1, health = -1, maxHealth = -1;
    int32_t armor = -1, maxArmor = -1;
    int64_t inventoryValue = -1;
    bool isPlayer = false, isTeammate = false, isDead = false, isHidden = false;
    float distanceM = 0, footX = 0, footY = 0, headX = 0, headY = 0;
    float boxLeft = 0, boxTop = 0, boxRight = 0, boxBottom = 0;
    std::array<esp::Point, pose::kJointCount> joints{};
    uint32_t jointMask = 0;
    weapon_esp::Snapshot weapon{};
};
struct FrameStats {
    uint32_t characters = 0, skeletons = 0, labels = 0, collisionSuppressed = 0;
};

FrameStats DrawFrame(std::span<const Character> characters, int viewportWidth, int viewportHeight,
                     const Config& config = g_cfg);
// Synthetic copied snapshots use the identical drawing and layout path as a frame.
void DrawPreview(float x, float y, float width, float height, const Config& config = g_cfg,
                 float walkCycle = 0.0f);

} // namespace rr::esp_visuals
