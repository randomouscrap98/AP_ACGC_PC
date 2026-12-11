# Mayflash GameCube adapter (PC mode) not working (2026-10-22, preliminary, code + web only)

Report: Windows 11, Mayflash 4-port adapter in PC mode; SDL sees the adapter, no input in game.

## Port code
- `pc/src/pc_pad.c` opens ONE controller: the first index with `SDL_IsGameController` (PADInit, and the hotplug
  path only when `g_controller` is NULL). It never switches to another device while that one stays attached.
- No logging of joystick names/GUIDs anywhere.

## SDL 2.30.10 (our pinned version)
- PC mode always exposes 4 joysticks, one per port, even for empty ports.
  - 0079:1843 / 0079:1846: claimed by the HIDAPI GameCube driver (`SDL_hidapi_gamecube.c`, `pc_mode` for
    non-Nintendo vendors), which calls `HIDAPI_JoystickConnected` for all 4 slots at init.
  - 0079:1844 ("Mayflash GameCube Controller"): not in the HIDAPI driver; DInput/RawInput as 4 HID game
    controllers, mapped by `SDL_gamecontrollerdb.h` (Windows entry `03000000790000004418000000000000`).
- So all 4 are game controllers and we open whichever SDL lists first, which is possibly an empty port, or
  another device entirely (virtual pads from DS4Windows/ViGEm, vJoy, Steam, etc.).

## Most likely cause (guess, not reproduced)
We open an empty port / a different device. Port 1 with nothing else connected would probably work.

## Fix idea
Open every game controller and merge them (OR the buttons, use the stick with the largest deflection), or follow
the controller that last had input. Also log the opened controllers' names under `--verbose`.

## Questions for the player
- Which port is the controller in? Does port 1 work?
- Any other controllers or virtual pad software (Steam, DS4Windows, vJoy, x360ce)?
- Adapter PID in Device Manager (1843 / 1844 / 1846)?

Sources: SDL release-2.30.10 `src/joystick/SDL_gamecontrollerdb.h`, `hidapi/SDL_hidapi_gamecube.c`, `usb_ids.h`;
SDL issues #12847, #5145; PR #16351; bazzite #3468; devicehunt 0079:1844.

---
_Migrated from the legacy notes repository (research/mayflash_adapter.md; first committed 2026-11-19). Original content preserved; links and paths adapted to this records layout._
