#include "pose_reflection_runtime.h"
#include <cstring>

using rr::pose_test::Class;
using rr::pose_test::Field;
using rr::pose_test::Type;

extern "C" {

__declspec(dllexport) const char* il2cpp_class_get_name(Class* klass) {
    return klass ? klass->name : nullptr;
}
__declspec(dllexport) Field* il2cpp_class_get_field_from_name(Class* klass, const char* name) {
    if (!klass || !name) return nullptr;
    for (size_t i = 0; i < klass->fieldCount; ++i)
        if (std::strcmp(klass->fields[i].name, name) == 0) return &klass->fields[i];
    return nullptr;
}
__declspec(dllexport) size_t il2cpp_field_get_offset(Field* field) {
    return field ? field->offset : static_cast<size_t>(-1);
}
__declspec(dllexport) Class* il2cpp_class_get_element_class(Class* klass) {
    return klass ? klass->element : nullptr;
}
__declspec(dllexport) int32_t il2cpp_class_value_size(Class* klass, uint32_t* alignment) {
    if (alignment) *alignment = 8;
    return klass ? klass->valueSize : 0;
}
__declspec(dllexport) const Type* il2cpp_field_get_type(Field* field) {
    return field ? &field->type : nullptr;
}
__declspec(dllexport) Class* il2cpp_class_from_type(const Type* type) {
    return type ? type->klass : nullptr;
}
__declspec(dllexport) bool il2cpp_class_is_valuetype(const Class* klass) {
    return klass && klass->valueType;
}

} // extern "C"
