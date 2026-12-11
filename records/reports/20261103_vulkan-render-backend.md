# Vulkan / SDL_GPU render backend

_Report date: 2026-11-03._

## Summary

A second renderer was added behind the existing GX-facing interface, motivated by player reports of OpenGL memory growth and GL instability. SDL3 + SDL_GPU is the second backend; OpenGL 3.3 remains the default.

## Implementation

- `pc_gpu.h` abstracts device, texture, draw and readback calls; `pc_gpu_gl.c` is the GL backend and the Vulkan path uses SDL_GPU.
- GX state is captured into uniform blocks; shader variants are generated as specialized GLSL/SPIR-V where possible, with an uber-shader fallback.
- Render target, NES, texture pack, screenshots, crash reports and the AP text client were moved behind the same interface.
- The Vulkan backend is exposed as an in-development option with its own help text.

## Verification

Render scenes compare OpenGL and Vulkan output; the 0.6.0 release report records the remaining unseen cases (real Windows, large texture pack, iGPU, some NES/UI combinations).

## Links

- [../research/20261103_render-backend.md](../research/20261103_render-backend.md)
- [../research/20261104_sdl3-migration.md](../research/20261104_sdl3-migration.md)
- [0.6.0 release report](20261119_v6-sdl3-vulkan-and-bugfixes.md)
