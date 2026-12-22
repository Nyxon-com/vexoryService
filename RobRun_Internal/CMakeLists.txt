cmake_minimum_required(VERSION 3.20)
project(RobRunInternal LANGUAGES CXX)

set(CMAKE_CXX_STANDARD 20)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_CXX_EXTENSIONS OFF)

if(NOT WIN32 OR NOT CMAKE_SIZEOF_VOID_P EQUAL 8)
    message(FATAL_ERROR "RobRunInternal requires a Windows x64 toolchain")
endif()

# Force static CRT (/MT) on MSVC so the internal DLL has no vcruntime/msvcp DLL dependencies
if(MSVC)
    set(CMAKE_MSVC_RUNTIME_LIBRARY "MultiThreaded$<$<CONFIG:Debug>:Debug>")
    add_compile_options(/W4 /EHsc /permissive- /DWIN32_LEAN_AND_MEAN /DNOMINMAX /D_CRT_SECURE_NO_WARNINGS)
endif()

add_library(RobRunInternal SHARED
    src/main.cpp
    src/il2cpp.cpp
    src/hook_engine.cpp
    src/eac_guard.cpp
    src/noclip.cpp
    src/aimbot.cpp
    src/aim_prediction.cpp
    src/aim_control.cpp
    src/target_visibility.cpp
    src/silent_aim.cpp
    src/tools.cpp
    src/world_esp.cpp
    src/character_models.cpp
    src/skin_changer.cpp
    src/stb_image_impl.cpp
    src/weapon_esp.cpp
    src/esp_visuals.cpp
    src/settings.cpp
    src/frame_sync.cpp
    src/entity_identity.cpp
    src/entity_pose.cpp
    src/weapon.cpp
    src/renderer.cpp
    src/menu.cpp
    src/input.cpp
)

target_include_directories(RobRunInternal PRIVATE ${CMAKE_CURRENT_SOURCE_DIR}/src)
target_link_libraries(RobRunInternal PRIVATE kernel32 user32 gdi32)
# Fault offsets are resolved against this map when the guard logs a crash.
# /DEBUG:NONE: no CodeView record (source paths, .pdb references) is left in
# the shipped DLL for in-memory string scanners to match against.
target_link_options(RobRunInternal PRIVATE
    "/DEBUG:NONE"
    "$<$<CONFIG:Release>:/Brepro>"
    "$<$<CONFIG:Release>:/LTCG>"
    "$<$<CONFIG:Release>:/MANIFEST:NO>"
    "/MAP:${CMAKE_CURRENT_BINARY_DIR}/RobRunInternal.map" "/MAPINFO:EXPORTS")
# Function-local statics normally need the CRT's per-thread init guard, which
# lives in TLS. A manually mapped image has no TLS block registered with the
# loader, so the guard faults on first use; without thread-safe statics the
# compiler emits a plain flag byte and the runtime works as intended (all
# statics here are touched from the single render thread anyway).
target_compile_options(RobRunInternal PRIVATE /Zc:threadSafeInit- /GR- "$<$<CONFIG:Release>:/Brepro>" "$<$<CONFIG:Release>:/GL>")
# Keep diagnostic format strings and feature chatter out of the production
# image; unit test targets still compile the full logging implementation.
target_compile_definitions(RobRunInternal PRIVATE RR_QUIET_DIAGNOSTICS)
set_target_properties(RobRunInternal PROPERTIES
    OUTPUT_NAME "RobRunInternal"
    PREFIX ""
    LINK_FLAGS "/DEF:${CMAKE_CURRENT_SOURCE_DIR}/src/exports.def"
)
# MSVC 2022 still emits an IMAGE_DEBUG_TYPE_POGO directory with /DEBUG:NONE;
# strip it after link so the mapped image carries no debug directory.
find_package(Python3 COMPONENTS Interpreter QUIET)
if(Python3_Interpreter_FOUND)
    add_custom_command(TARGET RobRunInternal POST_BUILD
        COMMAND "${Python3_EXECUTABLE}" "${CMAKE_CURRENT_SOURCE_DIR}/scripts/strip_pe_debug.py" "$<TARGET_FILE:RobRunInternal>"
        COMMENT "Stripping PE debug directory from RobRunInternal.dll")
endif()

add_executable(RobRunLoader
    loader/loader_main.cpp
    loader/dll_loader.cpp
    loader/driver_bootstrap.cpp
    KernelDelivery/inject/kernel_inject.cpp
)
target_include_directories(RobRunLoader PRIVATE ${CMAKE_CURRENT_SOURCE_DIR}/KernelDelivery/inject)
target_link_libraries(RobRunLoader PRIVATE kernel32 user32 advapi32 shell32 psapi d3d11 dxgi)
if(MSVC)
    target_compile_options(RobRunLoader PRIVATE /WX /GR- "$<$<CONFIG:Release>:/Brepro>")
    target_link_options(RobRunLoader PRIVATE "/DEBUG:NONE" "/MANIFEST:NO" "$<$<CONFIG:Release>:/Brepro>")
endif()
set_target_properties(RobRunLoader PROPERTIES
    OUTPUT_NAME "RobRunLoader"
)
if(Python3_Interpreter_FOUND)
    add_custom_command(TARGET RobRunLoader POST_BUILD
        COMMAND "${Python3_EXECUTABLE}" "${CMAKE_CURRENT_SOURCE_DIR}/scripts/strip_pe_debug.py" "$<TARGET_FILE:RobRunLoader>"
        COMMENT "Stripping PE debug directory from RobRunLoader.exe")
endif()

option(RR_BUILD_TESTS "Build isolated runtime and renderer regression tests" OFF)
if(RR_BUILD_TESTS)
    enable_testing()
    add_library(RRLoaderTestPayload SHARED tests/loader_test_payload.cpp)
    add_executable(RRCrashReportTests tests/crash_report_tests.cpp)
    target_include_directories(RRCrashReportTests PRIVATE ${CMAKE_CURRENT_SOURCE_DIR}/src)
    add_test(NAME crash_report_format COMMAND RRCrashReportTests)
    set_tests_properties(crash_report_format PROPERTIES TIMEOUT 60)

    add_executable(RRLoaderIntegrationTests tests/loader_integration_tests.cpp)
    target_link_libraries(RRLoaderIntegrationTests PRIVATE psapi)
    if(MSVC)
        target_compile_options(RRLoaderTestPayload PRIVATE /WX)
        target_compile_options(RRLoaderIntegrationTests PRIVATE /WX)
    endif()
    add_dependencies(RRLoaderIntegrationTests RobRunLoader RobRunInternal RRLoaderTestPayload)
    add_test(NAME loader_isolated_integration COMMAND RRLoaderIntegrationTests
        $<TARGET_FILE:RobRunLoader> $<TARGET_FILE:RobRunInternal> $<TARGET_FILE:RRLoaderTestPayload>)
    set_tests_properties(loader_isolated_integration PROPERTIES TIMEOUT 180)
    add_test(NAME loader_launch_help COMMAND RobRunLoader --help)
    set_tests_properties(loader_launch_help PROPERTIES
        PASS_REGULAR_EXPRESSION "--launch +Launch ROB RUN directly and attach DLL"
        FAIL_REGULAR_EXPRESSION "--launch +Launch through Steam without DLL injection")
    add_test(NAME loader_protected_help COMMAND RobRunLoader --help)
    set_tests_properties(loader_protected_help PROPERTIES
        PASS_REGULAR_EXPRESSION "--protected +Launch via start_protected_game.exe and inject DLL"
        FAIL_REGULAR_EXPRESSION "--protected +Launch ROB RUN directly")
    add_library(RRTestRuntime SHARED tests/fake_runtime.cpp)
    set_target_properties(RRTestRuntime PROPERTIES OUTPUT_NAME "GameAssembly" PREFIX "")
    add_executable(RRCoreTests tests/core_tests.cpp src/il2cpp.cpp src/hook_engine.cpp)
    target_include_directories(RRCoreTests PRIVATE src)
    add_test(NAME runtime_and_hooks COMMAND RRCoreTests $<TARGET_FILE:RRTestRuntime>)
    add_executable(RREacGuardTests tests/eac_guard_tests.cpp src/eac_guard.cpp src/hook_engine.cpp)
    target_include_directories(RREacGuardTests PRIVATE src)
    add_test(NAME eac_guard_security_surfacing COMMAND RREacGuardTests)
        add_executable(RRRendererTests tests/renderer_tests.cpp src/renderer.cpp src/menu.cpp src/input.cpp
        src/eac_guard.cpp src/noclip.cpp src/aimbot.cpp src/aim_prediction.cpp src/aim_control.cpp src/target_visibility.cpp src/silent_aim.cpp src/tools.cpp src/world_esp.cpp src/character_models.cpp src/skin_changer.cpp src/stb_image_impl.cpp src/weapon_esp.cpp src/esp_visuals.cpp src/settings.cpp src/frame_sync.cpp src/entity_identity.cpp src/entity_pose.cpp
        src/weapon.cpp src/il2cpp.cpp src/hook_engine.cpp)
    target_include_directories(RRRendererTests PRIVATE src)
    target_compile_definitions(RRRendererTests PRIVATE RR_RENDERER_TESTING RR_SETTINGS_TESTING)
    target_link_libraries(RRRendererTests PRIVATE d3d11 dxgi user32 gdi32)
    add_test(NAME renderer_lifecycle COMMAND RRRendererTests)
    add_executable(RRFeatureTests tests/feature_tests.cpp tests/feature_stubs.cpp
        src/noclip.cpp src/aimbot.cpp src/aim_prediction.cpp src/aim_control.cpp src/target_visibility.cpp src/silent_aim.cpp src/weapon_esp.cpp src/esp_visuals.cpp src/frame_sync.cpp src/entity_identity.cpp src/entity_pose.cpp
        src/weapon.cpp src/il2cpp.cpp src/hook_engine.cpp src/input.cpp)
    target_include_directories(RRFeatureTests PRIVATE src)
    target_compile_definitions(RRFeatureTests PRIVATE RR_AIM_CONTROL_TESTING)
    target_link_libraries(RRFeatureTests PRIVATE user32)
    add_test(NAME feature_scheduling_and_models COMMAND RRFeatureTests)
    set_tests_properties(feature_scheduling_and_models PROPERTIES TIMEOUT 15)
    add_executable(RRIdentityTests tests/entity_identity_tests.cpp
        src/entity_identity.cpp src/il2cpp.cpp src/hook_engine.cpp)
    target_include_directories(RRIdentityTests PRIVATE src)
    target_link_libraries(RRIdentityTests PRIVATE user32)
    add_test(NAME party_clan_identity COMMAND RRIdentityTests)
    add_executable(RRPoseTests tests/entity_pose_tests.cpp src/entity_pose.cpp)
    target_include_directories(RRPoseTests PRIVATE src)
    target_link_libraries(RRPoseTests PRIVATE user32)
    add_test(NAME rendered_character_pose COMMAND RRPoseTests)
    add_library(RRPoseReflectionRuntime SHARED tests/pose_reflection_runtime.cpp)
    set_target_properties(RRPoseReflectionRuntime PROPERTIES
        OUTPUT_NAME "GameAssembly" PREFIX ""
        RUNTIME_OUTPUT_DIRECTORY "${CMAKE_BINARY_DIR}/pose_reflection"
        ARCHIVE_OUTPUT_DIRECTORY "${CMAKE_BINARY_DIR}/pose_reflection")
    add_executable(RRPoseReflectionTests tests/pose_reflection_tests.cpp src/entity_pose.cpp)
    target_include_directories(RRPoseReflectionTests PRIVATE src)
    target_link_libraries(RRPoseReflectionTests PRIVATE user32)
    add_dependencies(RRPoseReflectionTests RRPoseReflectionRuntime)
    add_test(NAME reflected_pose_collections
        COMMAND RRPoseReflectionTests $<TARGET_FILE:RRPoseReflectionRuntime>)
    add_executable(RRESPGeometryTests tests/esp_geometry_tests.cpp)
    target_include_directories(RRESPGeometryTests PRIVATE src)
    add_test(NAME esp_projection_and_motion COMMAND RRESPGeometryTests)
    add_executable(RRESPVisualTests tests/esp_visuals_tests.cpp src/esp_visuals.cpp)
    target_include_directories(RRESPVisualTests PRIVATE src)
    add_test(NAME esp_layout_and_styling COMMAND RRESPVisualTests)
    add_executable(RRAimControlTests tests/aim_control_tests.cpp src/aim_control.cpp src/hook_engine.cpp src/input.cpp)
    target_include_directories(RRAimControlTests PRIVATE src)
    target_compile_definitions(RRAimControlTests PRIVATE RR_AIM_CONTROL_TESTING)
    target_link_libraries(RRAimControlTests PRIVATE user32)
    add_test(NAME aim_input_consumer COMMAND RRAimControlTests)
    add_test(NAME aim_input_consumer_vtable COMMAND RRAimControlTests --vtable)
    add_executable(RRSilentAimTests tests/silent_aim_tests.cpp src/silent_aim.cpp src/hook_engine.cpp)
    target_include_directories(RRSilentAimTests PRIVATE src)
    target_compile_definitions(RRSilentAimTests PRIVATE RR_SILENT_AIM_TESTING)
    target_link_libraries(RRSilentAimTests PRIVATE user32)
    add_test(NAME shot_only_input_capture COMMAND RRSilentAimTests)
    add_test(NAME shot_only_input_capture_vtable COMMAND RRSilentAimTests --vtable)
    add_executable(RRTargetVisibilityTests tests/target_visibility_tests.cpp src/target_visibility.cpp)
    target_include_directories(RRTargetVisibilityTests PRIVATE src)
    target_link_libraries(RRTargetVisibilityTests PRIVATE user32)
    add_test(NAME target_shot_obstructions COMMAND RRTargetVisibilityTests)
    add_executable(RRNoclipSafetyTests tests/noclip_safety_tests.cpp src/noclip.cpp src/input.cpp)
    target_include_directories(RRNoclipSafetyTests PRIVATE src)
    target_link_libraries(RRNoclipSafetyTests PRIVATE user32)
    add_test(NAME noclip_body_lifecycle COMMAND RRNoclipSafetyTests)
    add_executable(RRToolsTests tests/tools_tests.cpp src/tools.cpp src/hook_engine.cpp)
    target_include_directories(RRToolsTests PRIVATE src)
    target_compile_definitions(RRToolsTests PRIVATE RR_TOOLS_TESTING)
    target_link_libraries(RRToolsTests PRIVATE user32)
    add_test(NAME instant_container_reveal COMMAND RRToolsTests)
    add_test(NAME instant_container_reveal_vtable COMMAND RRToolsTests --vtable)
    add_executable(RRSettingsTests tests/settings_tests.cpp src/settings.cpp)
    target_include_directories(RRSettingsTests PRIVATE src)
    target_compile_definitions(RRSettingsTests PRIVATE RR_SETTINGS_TESTING)
    add_test(NAME configuration_profiles COMMAND RRSettingsTests)
    add_executable(RRWeaponEspTests tests/weapon_esp_tests.cpp src/weapon_esp.cpp)
    target_include_directories(RRWeaponEspTests PRIVATE src)
    target_link_libraries(RRWeaponEspTests PRIVATE user32)
    add_test(NAME equipped_weapon_metadata COMMAND RRWeaponEspTests)
    add_executable(RRWorldEspTests tests/world_esp_tests.cpp src/world_esp.cpp src/stb_image_impl.cpp src/hook_engine.cpp)
    target_include_directories(RRWorldEspTests PRIVATE src)
    target_link_libraries(RRWorldEspTests PRIVATE user32)
    add_test(NAME world_esp_and_catalog COMMAND RRWorldEspTests)
    add_executable(RRFrameSyncTests tests/frame_sync_tests.cpp src/frame_sync.cpp)
    target_include_directories(RRFrameSyncTests PRIVATE src)
    target_link_libraries(RRFrameSyncTests PRIVATE user32)
    foreach(RR_FRAME_MODE native metadata fallback failure)
        add_test(NAME camera_sync_${RR_FRAME_MODE} COMMAND RRFrameSyncTests ${RR_FRAME_MODE})
    endforeach()
    add_executable(RRSkinChangerTests tests/skin_changer_tests.cpp
        src/skin_changer.cpp src/stb_image_impl.cpp src/settings.cpp src/il2cpp.cpp src/hook_engine.cpp)
    target_include_directories(RRSkinChangerTests PRIVATE src)
    target_compile_definitions(RRSkinChangerTests PRIVATE RR_SETTINGS_TESTING)
    target_link_libraries(RRSkinChangerTests PRIVATE user32)
    add_test(NAME skinchanger_catalog_atlas_and_settings COMMAND RRSkinChangerTests)
endif()
