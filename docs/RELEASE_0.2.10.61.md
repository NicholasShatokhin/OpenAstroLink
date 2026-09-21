> **Post-buildfix4 qualification-tooling delta (2026-09-21):** added `scripts/qualify_windows_beta.ps1` and preserved final counters/paths in cancelled Live View operation results so QHY/SER HIL can verify telemetry, SER header and sidecar counts exactly. Targeted high-rate regression is 43/43 PASS and the corrected repository-root static matrix is 91/91 PASS; a fresh Windows rebuild and physical run are still required before changing HIL status.

> **v0.2.10.61-buildfix4 qualification update (2026-09-21):** the fresh Windows x64 build now succeeds with Qt 6.10 + Visual Studio 2026/MSVC 19.51, and the rebuilt Adaptive Desktop GUI launches successfully. Supplied 1920×1080-class runtime screenshots confirm the principal Navigation/Context workflows and internal scrolling of long panels. The build gate is closed; the broader resolution/DPI/persistence matrix and physical-device HIL remain pending. Static regression: **91/91 PASS**.

> **v0.2.10.61-buildfix4 (2026-09-18):** Windows link at 85/95 exposed a missing definition for `ApplicationController::setObservationPlan()`. The implementation and persistence/resume semantics are restored; static regression is 91/91 PASS. The subsequent v0.2.10.61-buildfix4 fresh Windows build passed on 2026-09-21.

# OpenAstroLink v0.2.10.61 — Adaptive Desktop Layout source checkpoint

v0.2.10.61 restructures the Qt Widgets desktop client so OpenAstroSuite no longer grows beyond practical laptop screens as new observatory workflows are added.

## Added

- Three-area desktop shell: Navigation | Main workspace | Context inspector.
- Dedicated workspace toolbar for Imaging, Dual Live and Sky Map.
- Scrollable Context pages for all long expert workflows.
- Hideable Navigation and Context panels.
- Dockable/hideable Log / diagnostics.
- Compact layout mode without shrinking fonts.
- Workspace-only mode (`Ctrl+Shift+Space`).
- Persistent window geometry, splitter, dock, panel visibility, current workflow and layout mode.
- Smaller responsive preview minimums instead of the previous 420×300 / 360×300 constraints.

## Preserved

- Night Vision / Strict Night Mode and black→red mono/raw preview.
- Assisted Polar Alignment and Observable Sky Region from v0.2.10.60.
- WebRTC/OALV high-rate preview, Dual Live and raw SER recording separation.
- Native-driver architecture and all scheduler/capture semantics.
- Frozen direct-MC mount geometry v9.

## Qualification boundary

The fresh Windows build and baseline current-display UI HIL are now complete; the broader multi-resolution/DPI/persistence UI matrix remains pending. See `ADAPTIVE_DESKTOP_LAYOUT.md` and `VALIDATION.md`.


## Buildfix: resilient Windows Qt discovery

A Windows/Qt Creator configuration was observed passing an empty `CMAKE_PREFIX_PATH`, while a raw preset could also retain a stale hard-coded Qt prefix. The native configure path now imports `OAS_QT_ROOT` from the OpenAstroLink dependency record, checks the dedicated Qt record, scans all `msvc*_64` desktop kits, validates the required Qt modules, and sets `Qt6_DIR` explicitly. `build_windows.ps1` also forwards `OAS_QT_ROOT`. This is a build-system-only fix; Adaptive Desktop and mount/camera runtime behavior are unchanged.


## Buildfix2 / Buildfix3 — Windows qualification hardening

- `application_controller.h` is now self-contained and directly includes the defining header for `HorizontalCoord`.
- ZWO EAF `.lib` selection now validates the actual COFF machine instead of trusting directory names.
- A wrong-architecture/stale staged `EAF_focuser.lib` is automatically replaced with a verified AMD64 DLL import library when available.
- `bootstrap_vendor_sdks.ps1` uses MSVC `dumpbin`/`link /dump /headers`, stages only AMD64 import libraries, and no longer treats `Release` as x64 evidence.
- Current static regression matrix: **91/91 PASS**; the subsequent v0.2.10.61-buildfix4 Windows build and baseline current-display UI HIL passed on 2026-09-21.
