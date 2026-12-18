# Protected launch — WmPort kernel delivery

`start_protected_game.exe` boots EAC. DSE must stay **on** for that to work, so
a self-signed driver loaded through `sc` is not usable here (EAC error 30007).
`kd2.exe` maps the WmPort driver from usermode using a signed vulnerable driver,
leaves DSE alone, and cleans its own traces.

Everything below is already built and verified on this rig.

## Files

- `WmPort/wm_drv.c`, `WmPort/wm.h` — kernel transport. `WM_IO_ALLOC`,
  `WM_IO_WRITE`, `WM_IO_PEB` and the added `WM_IO_THREAD`.
- `WmPort/build_driver.bat` — builds `driver.sys` with MSVC + WDK headers.
- `WmPort/kd2.exe`, `WmPort/kernel-mode.sys` — mapper and the image it maps.
- `inject/kernel_inject.cpp` — client used by `RobRunLoader`.

## Map the driver

Once per boot, elevated:

```cmd
cd C:\Users\space\Documents\lo\RobRunInternal\KernelDelivery\WmPort
map-driver.cmd
```

Output should end with `DriverEntry STATUS_SUCCESS (0x0)` and
`vulnerable driver unloaded`. Verify:

```cmd
reg query HKLM\SYSTEM\WmPort /v BootState
```

`BootState = 0x0` and `Stage = 0x3` means the device is live. `kd2.exe` exits
after mapping but can hang on its console; the script kills it.

If the driver was mapped more than once in one boot, the client probes
`\Device\WmPort9` down to `\Device\WmPort1` and uses the newest image. The DOS
link `\\.\WmPort` can point at an older mapping, which is why the client opens
NT device names first.

## Run

```cmd
cd C:\Users\space\Documents\lo\RobRunInternal\build-protected\Release
RobRunLoader.exe
```

Pick `[1]`. Usermode `VirtualAllocEx` fails with `GetLastError=5` under EAC;
the loader prints `Usermode injection unavailable; switching to WmPort kernel
delivery`, then `Kernel injection committed`.

## Mechanism

`LoadLibraryW` is resolved from the target's own PEB module list (kernel32's
export table is parsed only if its base differs from ours). The driver only
allocates the path buffer, writes it, and starts a thread at that
module-backed function. No `.text` patches, no detached RWX thread start.

The DLL is loaded by the game's own loader, so its worker thread begins inside
a loaded module. In protected mode the DLL leaves `HasAntiCheat` alone and
uses data/vtable hooks only.
