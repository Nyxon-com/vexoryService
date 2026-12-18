#pragma once
#include "config.h"
#include <cstdint>

namespace rr::target_visibility {
enum class Result : uint8_t { Clear, Blocked, Unavailable };
struct Diagnostics {
    Result result = Result::Unavailable;
    uint64_t queries = 0, blocked = 0, failures = 0;
    bool ready = false;
};
// Main-thread shooting collision query; never uses renderer visibility or object names.
Result Check(const Vec3& origin, const Vec3& target, int32_t targetEntityId = 0);
Diagnostics GetDiagnostics();
const char* StateName(Result result);
void ShutdownOnMainThread();
}
