RobRunInternal - friend package
================================

Layout (keep it exactly like this):
  tools\RobRunLoader.exe
  tools\RobRunInternal.dll
  tools\rr_mapper.dll
  KernelDelivery\WmPort\map-driver.cmd
  KernelDelivery\WmPort\kd2.exe
  KernelDelivery\WmPort\kernel-mode.sys

Requirements on the target PC
- Windows 10/11 x64.
- ROB RUN installed through Steam (AppID 4262460), same current game build.
- Steam client open and logged into an account that owns ROB RUN.
- No version.dll / emu_config.ini in the game folder (the loader moves them aside).
- Antivirus exclusion for this folder: Defender may quarantine kd2.exe,
  kernel-mode.sys or RobRunInternal.dll.

Run
1. Close ROB RUN and start_protected_game.exe if either is open.
2. Run tools\RobRunLoader.exe normally -- do NOT "Run as administrator".
3. In the menu press [5] (Launch via start_protected_game.exe + emulator mode
   and inject). Or from a command prompt:
       tools\RobRunLoader.exe --emulator
4. Accept the UAC prompt for map-driver.cmd (once per Windows boot).
5. Wait for:
       [OK] Emulator mode active: EasyAntiCheat_EOS STOPPED,
            start_protected_game.exe gone, game session kept alive.
   The loader exits by design once delivery succeeds.
6. In game, INSERT or F4 toggles the menu.

Build check (21/12/2026)
- Use only the RobRunInternal.dll inside this package: 4,616,192 bytes,
  SHA-256 C34C1EE6BC27FE01... (full hash from sender).
- Delete old copies of RobRunInternal.dll from the game/loader folder before
  running; the loader picks the DLL next to its own exe first.
- Skins tab: thumbnails are embedded in the DLL. If the banner shows
  "Preview atlas unavailable", the loaded DLL is old or the atlas failed to
  decode. "GPU texture upload failed" means the PC/driver rejected the
  preview texture.

What [5] does
- Starts ROB RUN through the real start_protected_game.exe so the real EAC
  user-mode client performs the backend handshake.
- As soon as Player.log shows the EAC session initialised, stops the
  EasyAntiCheat_EOS service and terminates start_protected_game.exe.
- Maps RobRunInternal.dll into ROB RUN.exe through the kernel Present-vtable
  path (WmPort mapped via kd2.exe).

Notes
- EasyAntiCheat_EOS service and start_protected_game.exe are gone while playing.
- EasyAntiCheat_EOSSys stays in "Stop Pending" until the game exits.
- If the game sits on an account error, check the Steam login and that the
  game is installed in a standard Steam library; otherwise pass:
      tools\RobRunLoader.exe --emulator --exe "X:\path\ROB RUN.exe" --launcher "X:\path\start_protected_game.exe"
- If the EAC handshake times out, close everything and run the game once via
  Steam, then retry [5].
