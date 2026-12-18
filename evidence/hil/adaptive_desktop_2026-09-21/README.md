# Adaptive Desktop Windows UI HIL — 2026-09-21

**Checkpoint:** OpenAstroLink v0.2.10.61-buildfix4  
**Platform:** Windows x64, Qt 6.10, Visual Studio 2026/MSVC 19.51  
**Result:** PASS for the current desktop viewport; the broader resolution/DPI matrix remains pending.

The user reported that the build now completes and supplied ten runtime screenshots from the rebuilt OpenAstroSuite. The screenshots are 1919 px wide and approximately 1030 px high (1920×1080-class desktop capture; Windows scaling was not recorded).

The evidence confirms:

- the adaptive `Navigation | Workspace | Context` shell launches successfully;
- all principal navigation contexts can be selected: Devices, Live/Finder, Capture/Solve, Mount & Guide, Focus, Alignment, Scheduler, Operations, OAL Server and Profile;
- the central Imaging/Sky Map workspace remains usable while Context is present;
- long Context pages use their own vertical scrollbars rather than forcing the main window beyond the screen;
- Assisted Polar controls are present in the Alignment context;
- Scheduler, Mount, Profile and camera pages remain reachable in the new shell;
- Strict Night/red presentation remains compatible with the adaptive layout.

This evidence upgrades v0.2.10.61-buildfix4 from source/static-only to **fresh-Windows-build-qualified and current-display UI-HIL-positive**. It does **not** close the full 1366×768 / 1600×900 / 1920×1080 / 2560×1440 and 100/125/150% scaling matrix, layout persistence, Workspace-only, or physical-device HIL.

## Files

- `devices.png` — Devices context.
- `live_finder.png` — Camera Live / Finder context.
- `capture_solve.png` — Camera Capture / Solve context.
- `mount_guide.png` — Mount & Guide context.
- `focus.png` — Focus context.
- `alignment.png` — Alignment context with Automatic/Manual/Assisted Polar controls.
- `scheduler.png` — Scheduler context.
- `operations.png` — Operations context.
- `oal_server.png` — OAL Server context.
- `profile_skymap.png` — Profile context with Sky Map workspace.
