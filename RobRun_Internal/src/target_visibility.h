#pragma once
#include "config.h"
#include <cstdint>

namespace rr::target_visibility {
enum class Result : uint8_t { Clear, Blocked, Unavailable };
enum class Stage : uint8_t {
    Idle, Runtime, Player, Input, Thread, ClassBinding, ExportBinding, ValueLayout,
    FieldLayout, MethodBinding, WorldIdentity, CharacterIdentity, SceneContext,
    Allocation, RootHandle, Constructor, Scratch, Segment, ShotQuery, ResultBuffer,
    ClosestContact, CollisionOwner, Complete
};
struct Diagnostics {
    Result result = Result::Unavailable;
    uint64_t queries = 0, blocked = 0, failures = 0;
    bool ready = false;
    Stage stage = Stage::Idle;
    const char* detail = "not queried";
    int64_t expected = -1, actual = -1;
    uint32_t exceptionCode = 0;
};
// Main-thread shooting collision query; never uses renderer visibility or object names.
Result Check(const Vec3& origin, const Vec3& target, int32_t targetEntityId = 0);
Diagnostics GetDiagnostics();
const char* StateName(Result result);
const char* StageName(Stage stage);
void ShutdownOnMainThread();
}
