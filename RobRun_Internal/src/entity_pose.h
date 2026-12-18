#pragma once
#include "config.h"
#include <array>
#include <cstddef>
#include <cstdint>

namespace rr::pose {

enum class Joint : uint8_t {
    Pelvis, Spine, Chest, Neck, Head,
    LeftShoulder, LeftUpperArm, LeftForearm, LeftHand,
    RightShoulder, RightUpperArm, RightForearm, RightHand,
    LeftUpperLeg, LeftLowerLeg, LeftFoot,
    RightUpperLeg, RightLowerLeg, RightFoot,
    Count
};
inline constexpr size_t kJointCount = static_cast<size_t>(Joint::Count);
inline constexpr size_t kMaxViews = 512;
constexpr uint32_t Bit(Joint joint) { return uint32_t{1} << static_cast<uint8_t>(joint); }

struct Pose {
    std::array<Vec3, kJointCount> joints{};
    uint32_t validMask = 0;
    Vec3 root{};
    bool rendered = false;
};

struct ViewBinding {
    int32_t entityId = 0;
    void* view = nullptr;
};

struct FrameDiagnostics {
    uint32_t graphNodes = 0;
    uint32_t screenManagers = 0;
    uint32_t startGameUpdaters = 0;
    uint32_t battleScreenUpdaters = 0;
    uint32_t battleUpdaters = 0;
    uint32_t battleEntityUpdaters = 0;
    uint32_t dictionaries = 0;
    uint32_t collectionFailures = 0;
    int32_t lastCollectionCount = 0;
    size_t lastCollectionCapacity = 0;
    const char* lastCollectionFailure = nullptr;
    uint32_t reflectionFailures = 0;
    uint32_t unresolvedViews = 0;
    uint32_t rootReads = 0;
    uint32_t renderedRoots = 0;
    uint32_t fallbackRoots = 0;
    uint32_t boneReads = 0;
    uint32_t animators = 0;
    uint32_t humanoidJoints = 0;
    uint32_t skinArrays = 0;
    uint32_t namedJoints = 0;
    uint32_t headOnly = 0;
};

// Keep this on the main-thread callback's stack. EndFrame discards every managed
// view reference; Pose contains only copied world-space coordinates.
struct Frame {
    std::array<ViewBinding, kMaxViews> views{};
    size_t viewCount = 0;
    DWORD ownerThread = 0;
    bool active = false;
    mutable FrameDiagnostics diagnostics{};
};

bool BeginFrame(Frame& frame);
void EndFrame(Frame& frame);
bool Read(const Frame& frame, void* entity, bool isPlayer, void* characterModel,
          Pose& out, bool includeBones = true);

} // namespace rr::pose
