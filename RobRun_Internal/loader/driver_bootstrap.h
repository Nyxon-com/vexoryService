#pragma once
#include <windows.h>
#include <string>

// WmPort is a kernel driver mapped into memory by kd2.exe. It has no service
// entry and no persistent registration, so a power cycle removes it. This
// brings it back on demand so the loader is a single double-click again.
namespace rr::bootstrap {

enum class DriverStatus {
    AlreadyLive,   // device answered before we touched anything
    Mapped,        // we elevated the mapper and the device is now answering
    Cancelled,     // the UAC prompt was declined or dismissed
    Missing,       // map-driver.cmd / kd2.exe / kernel-mode.sys not found
    Failed         // the mapper ran but the device still does not answer
};

struct DriverResult {
    DriverStatus status = DriverStatus::Failed;
    DWORD error = ERROR_SUCCESS;
    std::wstring scriptPath;   // populated when the mapper was located
    std::wstring mapperDir;    // directory containing map-driver.cmd
};

// Probes the device; if absent, locates the mapper and runs it elevated through
// a single UAC prompt. Blocks until the mapper exits or the timeout expires.
// Never elevates this process: the loader must stay at normal integrity so the
// game launches the way EAC expects.
DriverResult EnsureWmPortDriver();

// True when this process token carries the elevated flag.
bool IsProcessElevated();

} // namespace rr::bootstrap
