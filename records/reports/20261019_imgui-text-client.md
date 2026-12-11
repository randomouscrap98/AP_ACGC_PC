# ImGui AP text client in the DLL

_Report date: 2026-10-19._

## Summary

The AP text client lives inside `ap_client.dll` as a Dear ImGui UI and is usable by any consumer of the DLL. It starts collapsed as a tiny clickable box and expands into a full text client on the existing AP connection. On PC it is only driven while the pause menu is open; closing the menu stops input but keeps window state.

## Implementation

- The DLL exposes a plain C input/draw-data API (`ap_ui.h`), so it does not link SDL or the game's renderer.
- The game maps SDL mouse/keyboard/text events into the API and renders the returned vertex/index/command lists through GL or the Vulkan backend.
- Tabs: Log, Hints, Items, Checks; later work added search, grouping, hint status changes, command completion and saved window state in `ap_ui.ini`.
- The 0.5.1 release shipped the log tab first; the list tabs followed in the same release line.

## Verification

Unit coverage in `test_ap_messages.cpp`; scripted UI harnesses under `tests/ui_shot/` run the real client with ImGui under Xvfb/Wine and the real game against an AP server.

## Links

- [../research/20261019_imgui-text-client.md](../research/20261019_imgui-text-client.md)
- [0.5.x release report](20261031_v5-compatibility-and-features.md)
