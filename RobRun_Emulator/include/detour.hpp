// robrun_eac_emu/detour.hpp
#pragma once

#include <windows.h>

#include <array>
#include <cstddef>
#include <cstdint>

namespace robrun::detour {

inline constexpr size_t kMaxBackupBytes = 32;

class InlineHook {
public:
    InlineHook() noexcept = default;
    ~InlineHook();

    InlineHook(const InlineHook&) = delete;
    InlineHook& operator=(const InlineHook&) = delete;

    InlineHook(InlineHook&& other) noexcept;
    InlineHook& operator=(InlineHook&& other) noexcept;

    bool install(void* target, void* detour, void** original_out = nullptr) noexcept;
    bool remove() noexcept;

    [[nodiscard]] bool is_installed() const noexcept { return installed_; }
    [[nodiscard]] void* target() const noexcept { return target_; }
    [[nodiscard]] void* detour() const noexcept { return detour_; }
    [[nodiscard]] void* trampoline() const noexcept { return trampoline_; }
    [[nodiscard]] const char* last_error() const noexcept { return last_error_; }

private:
    void reset_state() noexcept;

    void* target_{nullptr};
    void* detour_{nullptr};
    void* alloc_base_{nullptr};
    void* relay_{nullptr};
    void* trampoline_{nullptr};
    void** original_slot_{nullptr};

    std::array<uint8_t, kMaxBackupBytes> original_bytes_{};
    size_t stolen_len_{0};
    size_t patch_len_{0};
    bool installed_{false};
    const char* last_error_{"ok"};
};

class EatHook {
public:
    EatHook() noexcept = default;
    ~EatHook();

    EatHook(const EatHook&) = delete;
    EatHook& operator=(const EatHook&) = delete;

    EatHook(EatHook&& other) noexcept;
    EatHook& operator=(EatHook&& other) noexcept;

    bool install(
        HMODULE module,
        const char* export_name,
        void* detour,
        void** original_out = nullptr) noexcept;
    bool remove() noexcept;

    [[nodiscard]] bool is_installed() const noexcept { return installed_; }
    [[nodiscard]] void* relay() const noexcept { return relay_; }
    [[nodiscard]] const char* last_error() const noexcept { return last_error_; }

private:
    void reset_state() noexcept;

    HMODULE module_{nullptr};
    DWORD* rva_slot_{nullptr};
    DWORD original_rva_{0};
    void* relay_{nullptr};
    void** original_slot_{nullptr};
    void* original_va_{nullptr};
    bool installed_{false};
    const char* last_error_{"ok"};
};

// Patches a named function in a loaded module's Import Address Table.
bool patch_iat(
    HMODULE module,
    const char* import_dll,
    const char* func_name,
    void* detour,
    void** original_out = nullptr) noexcept;

// Patches a named export in a loaded module's Export Address Table via an above-base relay stub.
bool patch_eat(
    HMODULE module,
    const char* export_name,
    void* detour,
    void** original_out = nullptr,
    void** relay_alloc_out = nullptr) noexcept;

} // namespace robrun::detour
