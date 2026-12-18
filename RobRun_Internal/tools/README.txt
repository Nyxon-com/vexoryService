RobRunInternal\tools - staged runtime (copies, refreshed from build\Release after each build)

  RobRunLoader.exe     injector/launcher (interactive menu, or --protected / --emulator / --launch / --steam / --wait / --pid)
  rr_mapper.dll        Present-vtable manual-map delivery module (loader expects it beside the exe)
  RobRunInternal.dll   payload the loader maps into the game

Run:  RobRunLoader.exe            (interactive)
      RobRunLoader.exe --protected (start_protected_game.exe + EAC session + threadless manual map)
      RobRunLoader.exe --emulator  (start_protected_game.exe real EAC user-mode handshake, then EasyAntiCheat_EOS
                                    service stopped + start_protected_game.exe killed, then kernel Present-vtable
                                    manual map via WmPort; legacy version.dll/emu_config.ini moved aside)

Notes
- Use --protected against the live EAC session. Direct LoadLibrary delivery registers a
  named module in the game process and is what EAC's module/hash catalogue flags.
- The kernel transport (KernelDelivery\WmPort) is probed relative to this folder
  (..\KernelDelivery\WmPort) and auto-mapped on first run if missing. That folder
  holds driver.sys / kernel-mode.sys, kd2.exe and map-driver.cmd.
- Rebuilds land in ..\build-protected\Release; re-copy the three files above after a build.
- Protected launch markers (cache_<pid>.tmp) and the HKCU mode handoff are one-shot and
  removed on consume or launch failure; no profiles or registry traces persist in tools\.
- Old DLL builds and archived artifacts live in ..\archive\.
