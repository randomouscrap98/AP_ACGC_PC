# Render scale and render target

_Report date: 2026-10-17._

## Summary

The PC port gained an offscreen render target so the game draws at a whole multiple of 480 lines and is scaled to the window. This removed uneven 2D texels and single-pixel gaps at non-integer window scales, and made MSAA and GPU-side EFB copies possible.

## Implementation

- Offscreen RGBA8 + depth/stencil FBO with optional multisampling and a resolve target.
- Render scale Auto / 1x-6x / Window; linear blit to the window; GXCopyTex becomes a GPU blit instead of `glReadPixels` plus a CPU row flip.
- Settings > Video exposes render scale and MSAA; fullscreen/borderless use the desktop mode and windowed size is remembered.
- Open questions at the time were the default scale (Auto vs Window), an Integer mode, and whether to keep the debug flags.

## Links

- [../research/20261017_render-target.md](../research/20261017_render-target.md)
- [0.5.x release report](20261031_v5-compatibility-and-features.md)
