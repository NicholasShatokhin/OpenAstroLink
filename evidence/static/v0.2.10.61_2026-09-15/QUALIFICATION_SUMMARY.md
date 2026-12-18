# v0.2.10.61 Adaptive Desktop Layout — qualification summary

Date: 2026-09-15

## Static result

- 87/87 repository Python regression scripts PASS on the final source tree.
- Adaptive Desktop Layout guard: 39/39 assertions PASS.
- WebRTC transport guard: 43/43 PASS.
- High-rate / Dual Live guard: 43/43 PASS.
- Night Vision guard: 34 assertions PASS.
- Restricted Sky / Assisted Polar guard: 70 assertions + synthetic rotation fit PASS.
- Public site/docs guard: 31/31 PASS.
- Mount-v9 unrestricted-GOTO guard: 6/6 PASS.

## Frozen mount evidence

- `src/core/mount_geometry.cpp` SHA-256: `c349dcab825e519329d8cc5bb379fd7c9607557f11b0ebcb2ec94d99395d87a0`
- `drivers/eqdrive/oal_driver_eqdrive.cpp` SHA-256: `3a99099577aacc082e294d646e176cc7b7a15f626fbaee60f94abdcde27e985b`

Both remain byte-identical to the HIL-qualified v9 base.

## Qualification boundary

v0.2.10.61 is source/static-qualified only. A fresh Windows/MSVC build and UI HIL remain required before build/UI qualification. Required UI matrix: 1366x768, 1600x900, 1920x1080 and 2560x1440, with representative Windows scaling at 100%, 125% and 150%, including Normal/Night/Strict themes, Navigation/Context hide/restore, docked Log, Compact mode, Workspace-only mode and restart persistence.
