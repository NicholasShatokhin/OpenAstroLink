> **2026-10-09 Canon EDSDK MSVC compile buildfix:** a clean Windows rebuild exposed C3487 in the EVF restore retry lambda because Canon EDSDK error constants and `EdsError` do not have the same deduced C++ type. The lambda now declares `-> EdsError`, and the compile-test stub mirrors Canon's long-valued error constants so this regression is caught cross-platform. Fresh Windows rebuild pending.

> **Canon EOS 550D EVF repeated-restart HIL (2026-10-06; post-fix retest pending):** physical EVF/JPEG Live View is confirmed working and the first Start/Stop cycles succeeded, but a later restart wedged: the GUI observed repeated HTTP timeouts and the body remained in Live View until power-cycle. Source analysis found that `camera.liveStop` could be blocked behind the normal per-device loader lane held by `camera.liveFrame`, and that transient `DEVICE_BUSY`/`OBJECT_NOTREADY` during EVF restore could discard the saved pre-Live-View state. The source now gives Canon `camera.liveStop` a lock-bypassing phase-1 path, requests it immediately from operation cancellation, uses a timed camera operation mutex, performs retry+readback verification for `Evf_OutputDevice`/`Evf_Mode`, preserves stale cleanup state on failure, refuses a new Live View until stale state is cleaned, and lets an in-flight frame finish cleanup after observing the stop flag. This is **source-qualified only**; require 10 consecutive Start/Stop cycles, then 20–30 min EVF + Stop + still capture + USB reconnect before Canon EVF is release-qualified.

> **Visual observation / current-sky source delta (2026-09-26; post-build HIL pending):** the desktop source now adds F11 fullscreen Projector Live View, a latest-only 60 Hz GUI presenter with separate capture/encoded-preview/GUI-present/record FPS telemetry, explicit SER ARMED/final-path/Open-folder UX, a live site/time sky with Sun/Moon/planet ephemerides plus the existing star/DSO catalogue, Moon GOTO -> Lunar tracking and tracking-off Stellarium GOTO -> Sidereal tracking, a calibrated Image Lock closed loop for stable wired/native OAL mount backends using core-owned bounded nudges, and a dedicated Moon/planet autofocus metric using limb + surface detail with pre-sweep auto-metering and final micro-refinement. Automatic Image Lock remains intentionally blocked on `synscan-wifi`/`synscan-app` until that transport passes a separate STOP HIL gate. Frozen direct-MC geometry v9 is unchanged. All 82 current `tools/*check.py` static guards pass; focused guards also pass 43/43 high-rate and 21/21 visual/current-sky assertions. This environment has no Qt6 development kit, so no new native build is claimed; fresh Windows/MSVC build and physical HIL remain required.

> **2026-09-26 visual-observation/current-sky source delta:** F11 projector Live View, latest-frame GUI presentation/FPS telemetry, live Sun/Moon/planet Sky Map, Moon Lunar tracking shortcut, calibrated core-timed Image Lock for wired/native OAL mounts, Moon/planet autofocus metric, and explicit SER final path/folder UX are implemented. SynScan Wi-Fi Image Lock remains disabled after the 2026-09-25 STOP safety failure. Fresh Windows build/HIL pending.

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

## Post-buildfix source hardening: Canon EVF + sky-view orientation
- Added native Canon EDSDK EVF-to-PC/JPEG Live View (`camera.liveStart/liveFrame/liveStop`). It does not use repeated still captures and does not require movie recording. EOS 550D HIL is pending.
- Sky Map now defaults to the observer-looking-up convention used by Stellarium (E left / W right), with a persistent map-view toggle.

### Canon EOS 550D EVF follow-up hardening
The first physical EVF trial exposed two older-EOS issues: PC-only output could leave the body UI effectively locked, and Stop could starve behind the frame-retry mutex. The source now uses TFT+PC output, verifies a transferable EVF frame before reporting startup success, restores both EVF mode/output, and signals Stop before waiting for the frame mutex. Physical post-fix HIL is pending.
