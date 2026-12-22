#pragma once
#include <cstdint>

namespace off {
    // il2cpp runtime exports inside libil2cpp.so — FILL from Il2CppDumper
    constexpr uint32_t il2cpp_domain_get                    = 0x0;
    constexpr uint32_t il2cpp_domain_get_assemblies         = 0x0;
    constexpr uint32_t il2cpp_assembly_get_image            = 0x0;
    constexpr uint32_t il2cpp_image_get_name                = 0x0;
    constexpr uint32_t il2cpp_class_from_name               = 0x0;
    constexpr uint32_t il2cpp_class_get_field_from_name     = 0x0;
    constexpr uint32_t il2cpp_field_get_value               = 0x0;
    constexpr uint32_t il2cpp_class_get_method_from_name    = 0x0;
    constexpr uint32_t il2cpp_runtime_invoke                = 0x0;
    constexpr uint32_t il2cpp_list_size                     = 0x0;
    constexpr uint32_t il2cpp_list_get                      = 0x0;

    // il2cpp internal layout — stable across builds, don't touch
    constexpr uint32_t Il2CppObject_klass    = 0x0;
    constexpr uint32_t Il2CppClass_name      = 0x10;
    constexpr uint32_t Il2CppClass_fields    = 0x60;
    constexpr uint32_t Il2CppClass_methods   = 0x78;
    constexpr uint32_t Il2CppField_name      = 0x0;
    constexpr uint32_t Il2CppField_offset    = 0x18;
    constexpr uint32_t Il2CppMethod_pointer  = 0x0;
    constexpr uint32_t Il2CppString_length   = 0x10;
    constexpr uint32_t Il2CppString_chars    = 0x14;
}
