# Nintendont fork and Wii loader

_Report date: 2026-11-21._

## Summary

For real Wii hardware, Nintendont was forked into an Animal Crossing AP loader: it boots the patched ISO directly, exposes the RAM mailbox over the Wii network, and gives each seed its own emulated memory card. A PC-side client finds the Wii and relays AP traffic to the game.

## Implementation

- The fork keeps the upstream Nintendont loader/kernel structure and adds the AP boot screen, config file, branding, kernel sockets and `/wii_iso` upload.
- Milestones 1-5 worked on the user's Wii; the client connects, menus and checks work, and remote quit works.
- The loader keeps a short `/acap_kernel.log`; the client shows loader events and can reconnect when the network comes up late.

## Verification

Dolphin harnesses cover the client/game protocol; real-Wii tests confirmed connection, first play session, `/wii_iso` upload and a 90-second client connection. Longer play, card space, sleep/ping timing and cross-subnet discovery remained open.

## Links

- [../research/20261121_nintendont-fork.md](../research/20261121_nintendont-fork.md)
- [../research/20261121_wii-kernel-networking.md](../research/20261121_wii-kernel-networking.md)
- [../research/20261122_wii-link-review.md](../research/20261122_wii-link-review.md)
- [0.7.0 work report](20261204_v070-gamecube-wii-work.md)
