#pragma once
#include "config.h"
#include <atomic>
#include <cstdio>
#include <cstdarg>
#include <cwchar>

namespace rr::diagnostics {

// Log file handle, opened lazily and thread-safely with CreateFileW. The CRT's
// stdio layer assumes a loader-registered file table that a manually mapped
// image does not have; raw Win32 file calls work reliably in both modes.
inline HANDLE LogHandle() {
    static std::atomic<HANDLE> cachedHandle{INVALID_HANDLE_VALUE};
    HANDLE current = cachedHandle.load(std::memory_order_acquire);
    if (current != INVALID_HANDLE_VALUE) return current;

    wchar_t path[MAX_PATH]{};
    if (!GetModuleFileNameW(g_selfModule, path, MAX_PATH) &&
        !GetModuleFileNameW(nullptr, path, MAX_PATH)) return INVALID_HANDLE_VALUE;
    wchar_t* slash = wcsrchr(path, L'\\');
    if (!slash) return INVALID_HANDLE_VALUE;
    static constexpr uint8_t kLogNameEnc[] = {
        0x65, 0x58, 0x55, 0x65, 0x42, 0x59, 0x7E, 0x59, 0x43, 0x52, 0x45, 0x59, 0x56, 0x5B, 0x19, 0x5B,
        0x58, 0x50,
    };
    wchar_t logName[sizeof(kLogNameEnc) + 1]{};
    for (size_t i = 0; i < sizeof(kLogNameEnc); ++i)
        logName[i] = static_cast<wchar_t>(kLogNameEnc[i] ^ 0x37);
    if (wcscpy_s(slash + 1, MAX_PATH - (slash + 1 - path), logName))
        return INVALID_HANDLE_VALUE;

    HANDLE opened = CreateFileW(path, FILE_APPEND_DATA, FILE_SHARE_READ | FILE_SHARE_WRITE, nullptr,
                                OPEN_ALWAYS, FILE_ATTRIBUTE_NORMAL, nullptr);
    if (opened == INVALID_HANDLE_VALUE) return INVALID_HANDLE_VALUE;

    HANDLE expected = INVALID_HANDLE_VALUE;
    if (!cachedHandle.compare_exchange_strong(expected, opened, std::memory_order_acq_rel)) {
        CloseHandle(opened);
        return expected;
    }
    return opened;
}

inline bool LoggingEnabled() {
    if (!g_cfg.silentDiagnostics) return true;
    static std::atomic<int> envChecked{0};
    int state = envChecked.load(std::memory_order_acquire);
    if (state == 0) {
        wchar_t val[8]{};
        const DWORD len = GetEnvironmentVariableW(L"SC_DEBUG", val, 8);
        state = (len > 0 && len < 8 && val[0] == L'1') ? 1 : -1;
        envChecked.store(state, std::memory_order_release);
    }
    return state == 1;
}

// In-memory breadcrumbs kept even while disk logging is suppressed
// (silentDiagnostics is on in protected sessions). The crash report dumps both
// rings so the log still tells us what led up to the fault.
constexpr LONG kLogRingSize = 48;
constexpr size_t kLogRingText = 192;
struct LogRingEntry {
    ULONGLONG ms;
    DWORD tid;
    char text[kLogRingText];
};
inline LogRingEntry g_logRing[kLogRingSize]{};
inline volatile LONG g_logRingSeq = 0;

inline void RecordLogRing(const char* message) {
    if (!message) return;
    const LONG seq = InterlockedIncrement(&g_logRingSeq) - 1;
    LogRingEntry& entry = g_logRing[seq % kLogRingSize];
    entry.ms = GetTickCount64();
    entry.tid = GetCurrentThreadId();
    size_t i = 0;
    for (; i + 1 < kLogRingText && message[i]; ++i) entry.text[i] = message[i];
    entry.text[i] = '\0';
}

constexpr LONG kMarkerRingSize = 64;
struct MarkerRingEntry {
    ULONGLONG ms;
    DWORD tid;
    unsigned long value;
};
inline MarkerRingEntry g_markerRing[kMarkerRingSize]{};
inline volatile LONG g_markerRingSeq = 0;

inline void RecordMarker(unsigned long value) {
    const LONG seq = InterlockedIncrement(&g_markerRingSeq) - 1;
    MarkerRingEntry& entry = g_markerRing[seq % kMarkerRingSize];
    entry.ms = GetTickCount64();
    entry.tid = GetCurrentThreadId();
    entry.value = value;
}

inline void WriteLogLine(const char* message) {
    HANDLE file = LogHandle();
    if (file == INVALID_HANDLE_VALUE) return;

    SYSTEMTIME time{};
    GetLocalTime(&time);
    char line[1200]{};
    const int prefix = snprintf(line, sizeof(line), "%04u-%02u-%02u %02u:%02u:%02u ",
                                time.wYear, time.wMonth, time.wDay, time.wHour,
                                time.wMinute, time.wSecond);
    if (prefix < 0) return;
    const size_t room = sizeof(line) - static_cast<size_t>(prefix) - 2;
    const size_t length = strnlen(message, room);
    memcpy(line + prefix, message, length);
    line[prefix + length] = '\n';
    line[prefix + length + 1] = '\0';

    DWORD written = 0;
    WriteFile(file, line, static_cast<DWORD>(prefix + length + 1), &written, nullptr);
}

// Crash-only override: in protected mode nothing touches disk during normal
// operation. WriteReport opens a temp handle and points this at it so the
// crash report still lands somewhere while the game directory stays clean.
inline HANDLE g_faultFileOverride = INVALID_HANDLE_VALUE;

// Fault/crash lines carry millisecond precision so ordering against the
// breadcrumb rings is unambiguous. When silentDiagnostics is set they are
// dropped unless a crash-report handle override is active.
inline void WriteFaultLine(const char* message) {
    HANDLE file = g_faultFileOverride;
    if (file == INVALID_HANDLE_VALUE) {
        if (g_cfg.silentDiagnostics) return;
        file = LogHandle();
    }
    if (file == INVALID_HANDLE_VALUE) return;

    SYSTEMTIME time{};
    GetLocalTime(&time);
    char line[2048]{};
    const int prefix = snprintf(line, sizeof(line), "%04u-%02u-%02u %02u:%02u:%02u.%03u ",
                                time.wYear, time.wMonth, time.wDay, time.wHour,
                                time.wMinute, time.wSecond, time.wMilliseconds);
    if (prefix < 0) return;
    const size_t room = sizeof(line) - static_cast<size_t>(prefix) - 2;
    const size_t length = strnlen(message, room);
    memcpy(line + prefix, message, length);
    line[prefix + length] = '\n';
    line[prefix + length + 1] = '\0';

    DWORD written = 0;
    WriteFile(file, line, static_cast<DWORD>(prefix + length + 1), &written, nullptr);
}

#ifdef RR_QUIET_DIAGNOSTICS
// Production payload: log calls are compiled to no-ops so diagnostic format
// and feature strings never live in the mapped image for memory-string scans.
template <typename... Args>
inline void Log(const char*, Args&&...) {}
#else
inline void Log(const char* format, ...) {
    char message[1024]{};
    va_list args;
    va_start(args, format);
    vsnprintf(message, sizeof(message), format, args);
    va_end(args);
    RecordLogRing(message);
    if (!LoggingEnabled()) return;
    OutputDebugStringA(message);
    OutputDebugStringA("\n");
    WriteLogLine(message);
}
#endif

inline void LogFaultForce(const char* format, ...) {
    char message[1024]{};
    va_list args;
    va_start(args, format);
    vsnprintf(message, sizeof(message), format, args);
    va_end(args);
    RecordLogRing(message);
    WriteFaultLine(message);
}

} // namespace rr::diagnostics
