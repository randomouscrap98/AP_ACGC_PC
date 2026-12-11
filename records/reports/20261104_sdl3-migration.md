# SDL2 to SDL3 migration

_Report date: 2026-11-04._

## Summary

The port moved from SDL2 to SDL3 as the prerequisite for SDL_GPU and the Vulkan renderer. The migration was kept as its own GL-only step so rendering changes and the API change could be tested separately.

## Implementation

- API renames and type changes across input, audio, timers, threads, windows and the game's audio layer.
- Windows keeps the dynamic SDL3 DLL; the native Linux build links SDL3 statically.
- SDL2-specific build/package leftovers were removed from the release script.

## Verification

PC and native Linux builds, input/audio smoke tests, and the Vulkan render scenes. A real-hardware Windows pass remained on the 0.6.0 checklist.

## Links

- [../research/20261104_sdl3-migration.md](../research/20261104_sdl3-migration.md)
- [0.6.0 release report](20261119_v6-sdl3-vulkan-and-bugfixes.md)
