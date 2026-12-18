#pragma once
#include <cstddef>
#include <cstdint>

namespace rr::pose_test {

struct Class;
struct Type { Class* klass = nullptr; };
struct Field {
    const char* name = nullptr;
    size_t offset = 0;
    Type type{};
};
struct Class {
    const char* name = nullptr;
    Field* fields = nullptr;
    size_t fieldCount = 0;
    Class* element = nullptr;
    int32_t valueSize = 0;
    bool valueType = false;
};

} // namespace rr::pose_test
