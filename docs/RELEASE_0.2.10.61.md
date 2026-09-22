> **2026-09-22 night-workflow HIL regression + source hardening (post-buildfix4, rebuild pending):** physical QHY5III462C basic capture/FITS/native Live View are HIL-positive, while three release-critical defects were reproduced. Star/Scene/Bahtinov AF reached near-focus but could stop short; star telemetry repeatedly hit the detector cap `stars=100` on a sparse high-gain field. The star detector is now local-background/MAD/SNR/HFR based, stellar AF uses median HFR, generic AF adds final micro-refinement/verification, and Scene AF final selection is less over-conservative. Direct SynScan/EQDrive Wi-Fi manual motion had a **safety FAIL** under UDP degradation: STOP could not be confirmed and one axis continued until a mount reboot. The source now serializes UDP transactions, drains stale replies, bounds manual/status latency and sends repeated out-of-band instant STOP datagrams to **both axes before any ACK/status wait**; synchronous full-state polling was removed from the press/release hot path. Plate solve correctly found only 0–3 usable matches in the sparse field, but adaptive exposure had been metering the robust-stretched solver image and wrongly reduced a dark exposure `1.5 -> 0.975 -> 0.63375 s`; feedback now uses raw-linear statistics and tracks processed-frame stars separately. Previous baseline static qualification was **94/94 PASS**; targeted guards for these changes plus direct-MC v9/parity, QHY Live and high-rate/Dual-Live pass. Fresh Windows compile and post-fix physical HIL are still required. **Geometry v9, `Axis1Sign=+1`, `Axis2Sign=-1`, Home/Park and serial/Wi-Fi polarity parity are unchanged.**

> **Post-buildfix4 bright-region hotfix / UVC HIL evidence (2026-09-21):** supplied Windows runtime evidence confirms integrated OpenCV/UVC Main Live View. The finder brightest-region overlay still returned the first tile centre (`x=4,y=4`) because `best` was accidentally declared as unsigned and initialized with `-1`. The detector is now separated/tested, uses `double bestMean=-1.0`, maps coordinates back after downscale and rejects flat frames. Current source/static regression is **94/94 PASS**; post-fix Windows visual HIL is now **PASS**, with the marker on the dominant lamp at `x≈232,y≈24`.

> **Post-buildfix4 OpenCV/UVC failed-connect hardening delta (2026-09-21):** the desktop no longer silently snaps the backend combo back to the previously active `simulated` camera when an OpenCV connect fails. User-selected backend/endpoint values remain pending and visible until success/disconnect, status text explains that the selected configuration is not applied, core/UI log the real error, and Windows first-frame probing now gives MSMF/DirectShow/auto up to 1.8 s each to warm up. Static regression at that checkpoint was **93/93 PASS**; basic Windows integrated-webcam Main Live View is now physically confirmed, while failed-connect/reconnect/hotplug edge cases remain pending.

> **Post-buildfix4 OpenCV/UVC hardening delta (2026-09-21):** Windows UVC connection now validates actual frame delivery and falls back MSMF -> DirectShow -> auto; repeated camera connects are idempotent, role replacements are logged, invalid OpenCV indices are rejected, and one UVC index cannot occupy both Main and Guide. Repository static matrix is **93/93 PASS**. That hardening was source-only at the time; the subsequent Windows run now confirms integrated-webcam Main Live View and the corrected bright-region marker, while reconnect/hotplug coverage remains pending.

> **Post-buildfix4 qualification-tooling delta (2026-09-21):** Beta qualification now has PowerShell, Windows CMD and native Linux-shell entry points (`qualify_windows_beta.ps1`, `.cmd`, `qualify_linux_beta.sh` with `qualify_beta.py`), and cancelled Live View preserves final counters/paths so QHY/SER HIL can verify telemetry, SER header and sidecar counts exactly. Targeted high-rate regression is 43/43 PASS and the repository-root static matrix is now 93/93 PASS after adding the shell-parity guard; fresh platform builds and physical runs are still required before changing HIL status.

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
- The buildfix4-qualified source had **91/91 PASS**. Post-buildfix4 shell parity added one guard and OpenCV/UVC role hardening added one guard, so the current source/static matrix is **93/93 PASS**; no new physical HIL is claimed by these source-only deltas.
