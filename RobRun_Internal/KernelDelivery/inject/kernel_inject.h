#pragma once
#include <windows.h>
#include <string>

namespace rr::kernel {

struct InjectOutcome {
    bool success = false;
    DWORD lastError = ERROR_SUCCESS;
    std::string stage;
    uintptr_t remoteBase = 0;
    DWORD64 threadId = 0;
};

// True when the transport device answers. The driver is mapped by kd2.exe, not
// loaded as a service, so it survives with DSE on and EAC running.
bool DriverAvailable();

// Resolve and cache the local IDXGISwapChain vtable RVAs. Call before the
// protected launcher starts so VtableInject does not create a probe window or
// D3D11 device inside the EAC session.
bool PrimeDxgiProbe();

// Close the local transport handle so the loader does not hold the device
// open while the protected game runs, keeping the mapped driver alive until reboot.
void CloseDevice();

// Close the local handle and ask the mapped driver to unload its device/driver objects.
void ReleaseDevice();

// Load `dllPath` inside `pid` by allocating the path in the target and starting
// a thread at the target's own kernel32!LoadLibraryW. The thread start is
// module-backed, so it does not look like a detached code region.
InjectOutcome InjectByPid(DWORD pid, const std::wstring& dllPath);

// info.txt delivery: map rr_mapper.dll at its preferred base through WmPort,
// resolve its IAT from this process, write the handoff and internal image,
// then fire a one-shot Sleep hook. No LoadLibrary and no new thread.
// mapperPath/internalPath are paths on disk in the injecting process.
InjectOutcome ManualMapInject(DWORD pid,
                              const std::wstring& mapperPath,
                              const std::wstring& internalPath);

// Delivery used against a live EOS session: stage the mapper, point the live
// IDXGISwapChain::Present vtable slot at a stub that runs the mapper on the
// render thread, then swap the slot to the internal's own detour. No thread
// is created and no .text is written.
InjectOutcome VtableInject(DWORD pid,
                           const std::wstring& mapperPath,
                           const std::wstring& internalPath);

} // namespace rr::kernel
