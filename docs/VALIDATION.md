- Canon EOS 550D repeated-restart evidence: `../evidence/hil/canon_evf_restart_2026-10-06/` — physical EVF works, repeated restart failed before current source hardening; post-fix HIL pending.
> **Canon EOS 550D EVF repeated-restart HIL (2026-10-06; post-fix retest pending):** physical EVF/JPEG Live View is confirmed working and the first Start/Stop cycles succeeded, but a later restart wedged: the GUI observed repeated HTTP timeouts and the body remained in Live View until power-cycle. Source analysis found that `camera.liveStop` could be blocked behind the normal per-device loader lane held by `camera.liveFrame`, and that transient `DEVICE_BUSY`/`OBJECT_NOTREADY` during EVF restore could discard the saved pre-Live-View state. The source now gives Canon `camera.liveStop` a lock-bypassing phase-1 path, requests it immediately from operation cancellation, uses a timed camera operation mutex, performs retry+readback verification for `Evf_OutputDevice`/`Evf_Mode`, preserves stale cleanup state on failure, refuses a new Live View until stale state is cleaned, and lets an in-flight frame finish cleanup after observing the stop flag. This is **source-qualified only**; require 10 consecutive Start/Stop cycles, then 20–30 min EVF + Stop + still capture + USB reconnect before Canon EVF is release-qualified.

> **Visual observation / current-sky source delta (2026-09-26; post-build HIL pending):** the desktop source now adds F11 fullscreen Projector Live View, a latest-only 60 Hz GUI presenter with separate capture/encoded-preview/GUI-present/record FPS telemetry, explicit SER ARMED/final-path/Open-folder UX, a live site/time sky with Sun/Moon/planet ephemerides plus the existing star/DSO catalogue, Moon GOTO -> Lunar tracking and tracking-off Stellarium GOTO -> Sidereal tracking, a calibrated Image Lock closed loop for stable wired/native OAL mount backends using core-owned bounded nudges, and a dedicated Moon/planet autofocus metric using limb + surface detail with pre-sweep auto-metering and final micro-refinement. Automatic Image Lock remains intentionally blocked on `synscan-wifi`/`synscan-app` until that transport passes a separate STOP HIL gate. Frozen direct-MC geometry v9 is unchanged. All 82 current `tools/*check.py` static guards pass; focused guards also pass 43/43 high-rate and 21/21 visual/current-sky assertions. This environment has no Qt6 development kit, so no new native build is claimed; fresh Windows/MSVC build and physical HIL remain required.

> **Pending validation added 2026-09-26:** projector/fullscreen Live View present FPS; QHY 10/30/60/MAX preview throughput after duplicate GUI-path removal; Moon/planet AF repeatability; live Sky Map Moon position/tracking; wired/native Image Lock calibration/correction; exact SER final-path/folder UX. SynScan Wi-Fi closed-loop remains excluded until STOP safety is qualified.

> **2026-09-22 night-workflow HIL regression + source hardening (post-buildfix4, rebuild pending):** physical QHY5III462C basic capture/FITS/native Live View are HIL-positive, while three release-critical defects were reproduced. Star/Scene/Bahtinov AF reached near-focus but could stop short; star telemetry repeatedly hit the detector cap `stars=100` on a sparse high-gain field. The star detector is now local-background/MAD/SNR/HFR based, stellar AF uses median HFR, generic AF adds final micro-refinement/verification, and Scene AF final selection is less over-conservative. Direct SynScan/EQDrive Wi-Fi manual motion had a **safety FAIL** under UDP degradation: STOP could not be confirmed and one axis continued until a mount reboot. The source now serializes UDP transactions, drains stale replies, bounds manual/status latency and sends repeated out-of-band instant STOP datagrams to **both axes before any ACK/status wait**; synchronous full-state polling was removed from the press/release hot path. Plate solve correctly found only 0–3 usable matches in the sparse field, but adaptive exposure had been metering the robust-stretched solver image and wrongly reduced a dark exposure `1.5 -> 0.975 -> 0.63375 s`; feedback now uses raw-linear statistics and tracks processed-frame stars separately. Previous baseline static qualification was **94/94 PASS**; targeted guards for these changes plus direct-MC v9/parity, QHY Live and high-rate/Dual-Live pass. Fresh Windows compile and post-fix physical HIL are still required. **Geometry v9, `Axis1Sign=+1`, `Axis2Sign=-1`, Home/Park and serial/Wi-Fi polarity parity are unchanged.**

> **Bright-region regression / UVC evidence (2026-09-21):** Windows integrated OpenCV/UVC Main Live View is HIL-positive from the supplied screenshot. The same evidence exposed deterministic false target `(4,4)` from an unsigned `best=-1` tile accumulator. The source fix adds `oal-bright-region-smoke` plus `tools/bright_region_detector_check.py`; full Python/static matrix is now **94/94 PASS**. Post-fix Windows HIL: **PASS**. With `Highlight brightest region` enabled, the marker lands on the dominant lamp and reports `x≈232,y≈24` with a meaningful offset from frame centre; the historical `(4,4)` failure is not present.

> **OpenCV/UVC failed-connect regression delta (2026-09-21):** the exact GUI fallback path is now guarded. Operator-edited backend/endpoint selection survives a failed connect instead of being overwritten by the still-active previous camera; the status explicitly says that the selected configuration is not applied. OpenCV first-frame validation now allows up to 1.8 s warm-up per Windows MSMF/DirectShow/auto candidate and failed Main/Guide connect reasons are logged. Full static regression after this delta: **93/93 PASS** (17 `tests/*.py` + 76 `tools/*_check.py`). Basic integrated-webcam Main Live View HIL is now **PASS**; failed-connect/reconnect/hotplug edge cases remain pending.

> **v0.2.10.61-buildfix4 Windows/UI qualification update (2026-09-21):** the current repository now completes a fresh Windows x64 build with Qt 6.10 and Visual Studio 2026/MSVC 19.51 after the Qt-discovery, header-contract, ZWO EAF import-ABI and Scheduler link fixes. The rebuilt OpenAstroSuite launches and the supplied 1920×1080-class screenshots confirm the Adaptive Desktop shell across Devices, Live/Finder, Capture/Solve, Mount & Guide, Focus, Alignment, Scheduler, Operations, OAL Server and Profile. Long Context pages scroll inside the panel and the main application fits the current display. v0.2.10.61-buildfix4 is therefore **fresh-Windows-build-qualified and current-display UI-HIL-positive**. The broader resolution/DPI/persistence matrix and physical-device workflow HIL remain pending. Static regression remains **91/91 PASS**.

> **v0.2.10.61-buildfix4 (2026-09-18):** Windows link at 85/95 exposed a missing definition for `ApplicationController::setObservationPlan()`. The implementation and persistence/resume semantics are restored; static regression is 91/91 PASS. The subsequent v0.2.10.61-buildfix4 fresh Windows build passed on 2026-09-21.

# Validation plan — v0.2.10.61

**Snapshot:** 2026-09-21  
**Master checklist:** `CURRENT_CHECKLIST.md`

> **Post-buildfix4 HIL tooling delta (2026-09-21):** the Beta qualification path is now available from PowerShell (`qualify_windows_beta.ps1`), Windows CMD (`qualify_windows_beta.cmd`) and Linux shell (`qualify_linux_beta.sh` backed by `qualify_beta.py`). The runners automate the native registry/loader gate, QHY camera-max/Preview-60 telemetry capture, exact cancelled-Live-View `recordFrames == SER header == sidecar` verification, and Preview 15/30/60/MAX throughput matrix. `ApplicationController` preserves final Live View counters in a cancelled operation result. This is source/static tooling only; no new physical HIL pass is claimed yet.

## v0.2.10.61-buildfix4 Windows build + Adaptive Desktop UI HIL — 2026-09-21

- Fresh Windows x64 configure/build: **PASS** with Qt 6.10 + Visual Studio 2026/MSVC 19.51.
- The previous Qt-discovery, `HorizontalCoord` header, ZWO EAF I386 import-library and missing `setObservationPlan()` linker blockers are all past the successful build.
- Rebuilt OpenAstroSuite runtime: **PASS** on the current desktop viewport.
- Ten screenshots (1919 px wide, ~1030 px high) cover Devices, Live/Finder, Capture/Solve, Mount & Guide, Focus, Alignment, Scheduler, Operations, OAL Server and Profile/Sky Map.
- Long Context panels visibly scroll inside the panel rather than enlarging the main window.
- Strict Night presentation remains compatible with Adaptive Desktop.
- Evidence: `../evidence/hil/adaptive_desktop_2026-09-21/`.
- Remaining UI acceptance: other resolutions, 100/125/150% scaling, persistence, Workspace-only and dock restore.


## Adaptive Desktop Layout v0.2.10.61

Static guard: `tools/adaptive_desktop_layout_check.py`. Fresh Windows HIL must cover 1366×768, 1600×900, 1920×1080 and 2560×1440 with representative 100/125/150% scaling, panel hide/restore, docked Log, Compact, Workspace-only, restart persistence and Night/Strict themes. Source/static qualification does not replace this screen-size HIL.


## Gate R — Restricted-sky source gate — ✅ STATIC / 🟡 HIL

- Assisted Polar manual-target and plate-solve sample paths are implemented.
- Local-horizontal SVD/Kabsch fit reports signed Alt/Az correction, RMS, sky span and confidence.
- Observable Sky two-corner persistence, north-wrap, Sky Map overlay and local/remote API are implemented.
- Automated GOTO rejection covers both synchronous and async operation paths when enabled.
- Scheduler defers outside-region targets only at safe acquisition boundaries; manual joystick remains unrestricted.
- Required next: fresh Windows `.60` build + real-mount/real-sky HIL.

## Gate 0 — current Windows build qualification — ✅ CLOSED

The current fresh Windows x64/MSVC build-qualified base is v0.2.10.61-buildfix4 (2026-09-21). Night Vision remains HIL-positive and Adaptive Desktop has current-display UI HIL; the broader DPI/resolution/persistence matrix is still pending.

Confirmed by the 2026-09-08 host log:

- `LibDataChannel::LibDataChannel` found and enabled.
- Five WebRTC runtime DLLs staged from the per-user vcpkg runtime.
- QHY and ZWO ASI same-architecture vendor runtime staging.
- ZWO EAF static archive rejected/replaced by `EAF_focuser.lib`; same-architecture runtime staged.
- Canon EDSDK `EDSDK_64/Library/EDSDK.lib` paired with `EDSDK_64/Dll` and two AMD64 runtime DLLs staged.
- Configure/generate completed.
- Build reached `Linking CXX executable OpenAstroSuite.exe` with no compile/link failure.

Optional `WrapVulkanHeaders`/Vulkan SDK discovery remains informational and is not required by the current GUI/WebRTC feature set.

## Gate 1 — native vendor plugin runtime — 🟡 IMMEDIATE

The next node startup must verify the buildfix9 runtime pair corrections:

1. Start `openastrolink-node.exe` from the buildfix9 tree.
2. Require both `oal.canon` and `oal.zwo.eaf` in the native driver registry.
3. No `ERROR_BAD_EXE_FORMAT`, `%1 is not a valid Win32 application`, or missing vendor DLL warning.
4. If both load, mark Canon/ZWO EAF Windows ABI/runtime regression closed.

The previous `.58` runtime smoke already confirmed that the node can start after WebRTC runtime staging and that OpenCV/UVC Live View works. The Canon/ZWO EAF retest specifically needs the corrected buildfix9 vendor-runtime pair.

## Gate 2 — WebRTC transport HIL

1. Confirm `/api/v1/node/info` reports WebRTC available.
2. Start remote Live View and require telemetry to report `webrtc-datachannel` rather than only `websocket` fallback.
3. Break/restore one role's peer/channel and verify only that role consumes `/video` fallback.
4. Repeat on LAN without an ICE server; repeat routed/NAT path with configured STUN/TURN when appropriate.
5. Under network loss/congestion, preview drops may increase but capture/record FPS must remain stable and `recordDropped=0`.
6. Repeat with simultaneous Main + Guide streams.

## Gate 3 — high-rate QHY / SER

1. QHY5III462C, short exposure, `Capture FPS=MAX`, `Preview=60`.
2. Record `captureFps`, `recordFps`, `previewFps`, `previewDropped`, and `recordDropped`.
3. Verify measured capture rate can exceed 60 FPS when exposure/ROI/USB hardware permits.
4. Record SER for 5–10 minutes; require `recordDropped=0`.
5. Open the SER in AutoStakkert and reconcile frame count with OAL telemetry/sidecar.
6. Repeat Preview 15/30/60/MAX while recording; capture/record rate must not materially fall because of GUI preview.
7. Generate slow-preview load and verify preview drops grow before recording drops.
8. Stop/cancel must finalize SER cleanly and release camera locks.

## Gate 4 — Dual Live

1. Connect two distinct physical cameras as Main and Guide.
2. Start both streams simultaneously.
3. Independently change exposure, gain, capture limit, and preview limit.
4. Verify each camera retains its own resource lock and telemetry.
5. Verify WebRTC partial failure/fallback is per role and does not duplicate the healthy role.
6. Verify mount/focuser commands and `/events` remain responsive under both streams.

## Gate 5 — retained mount/focus/exposure HIL

- 30–50 rapid direct-Wi-Fi manual press/release/direction changes: no ignored press and no motion after release.
- Axis inversion checkboxes: state shown in GUI must match physical direction behavior.
- Sky Map target must populate Mount-tab J2000 fields.
- Scene AF near true focus, then from deliberately offset but in-range focus; require repeatable verified improvement and rollback safety.
- Sparse daylight still auto-exposure on the target that previously oscillated near ~0.64/1.43 s; require stable LOCK.
- Night star-field/HFR autofocus.

## Gate 6 — workflow HIL

1. Scheduler DSO block end to end.
2. ASTAP solve + sync/recenter closed loop; target acceptance ~1–2 arcmin unless the selected test defines a tighter tolerance.
3. Planetary block: acquisition → detect → center → AF → ROI → SER; verify ROI tracking/provenance.
4. Mosaic 2×2 with footprint overlay and per-tile solve/recenter/capture.
5. Polar Alignment real-sky workflow, convergence and final solve.
6. Discovery/hotplug/replug regression.
7. Full supervised night session.

## Regression invariants

- Mount geometry v9 remains byte-for-byte/equation-equivalent unless new HIL evidence explicitly reopens it.
- Qualified direct-MC signs remain `Axis1Sign=+1`, `Axis2Sign=-1`.
- Science FITS/RAW and SER remain raw/undebayered where defined by the existing capture path.
- Preview is allowed to drop; recording is not.
- WebRTC congestion must not block camera acquisition/SER.
- One native physical camera cannot be assigned to Main and Guide simultaneously.
- Native drivers remain the default; INDI remains optional/OFF by default.

## Current static evidence — v0.2.10.61

- Full repository Python/static matrix: **93/93 PASS** (includes qualification shell-parity guard).
- Adaptive Desktop Layout guard: **39/39 PASS**.
- Retained WebRTC transport checks: **43/43 PASS**.
- Retained high-rate/Dual-Live checks: **43/43 PASS**.
- Vendor runtime PE-machine and Canon pairing targeted guards: PASS.

Historical `.58` evidence remains preserved in its release/evidence records.


Static checks do not substitute for the HIL gates above.

## v0.2.10.59 Night Vision acceptance

HIL update 2026-09-10:

- ✅ Night Vision and Strict Night Mode visibly switch on Windows.
- ✅ Strict maps custom UI/graphics, including star-map/histogram/reticle surfaces visible in the supplied screenshots, to red-only.
- ✅ Optional black→red monochrome Live View palette works on the simulated star camera.
- ✅ Capture/solve image pixels remain in their original grayscale palette while the surrounding Strict UI remains red-only, visually confirming display-only separation.
- 🟡 Restart while Strict is saved: the core chooser must open in the saved night palette.
- 🟡 True-colour UVC preview must remain colour even when black→red preview is enabled.
- 🟡 RAW/Bayer Debayer OFF + black→red must render black→red; Debayer ON must suppress the transform.
- 🟡 FITS/RAW/SER and OALV/WebRTC payload independence remains an architecture/static invariant; add byte/data-path HIL where practical.

Evidence: `evidence/hil/night_vision_2026-09-10/`.

## v0.2.10.60 static qualification record — 2026-09-14

- 86/86 Python regression scripts passed.
- Restricted-sky / Assisted Polar dedicated guard: 70 assertions plus synthetic 3-D SVD rotation recovery passed.
- `docs/openapi.yaml` parses successfully as OpenAPI 3.x with the new Assisted Polar / Observable Sky routes and `observableSky` profile schema.
- Frozen `src/core/mount_geometry.cpp` and `drivers/eqdrive/oal_driver_eqdrive.cpp` are byte-identical to the v0.2.10.59 HIL1 base.
- The v0.2.10.60 functionality is now compile/build-qualified through the successful v0.2.10.61-buildfix4 Windows build. Real mount/sky HIL is still required for workflow qualification.


## v0.2.10.61 static qualification record — 2026-09-15

- 87/87 Python regression scripts passed on the final source tree.
- Adaptive Desktop Layout dedicated guard: 39/39 assertions passed.
- Navigation | Workspace | Context shell, scrollable Context pages, dockable Log, Compact mode, Workspace-only mode and QSettings persistence are covered by static guards.
- Frozen `src/core/mount_geometry.cpp` and `drivers/eqdrive/oal_driver_eqdrive.cpp` retain the HIL-qualified v9 hashes.
- v0.2.10.61-buildfix4 is now fresh-Windows-build-qualified and current-display UI-HIL-positive. The remaining UI qualification is the broader 1366×768 / 1600×900 / 1920×1080 / 2560×1440 and 100/125/150% scaling/persistence matrix.


## Windows Qt discovery buildfix — 2026-09-17

Observed failure: Qt Creator supplied an empty `CMAKE_PREFIX_PATH`, while a raw user preset still referenced a Qt prefix that CMake could not use. The build system now imports `OAS_QT_ROOT` from `.oal/native-deps-windows-x64.json`, falls back to `.oal/native-qt-windows-x64.json`, validates complete Qt module configs, scans `C:/Qt/*/msvc*_64` and the OAL per-user Qt cache, and sets `Qt6_DIR` explicitly. `scripts/build_windows.ps1` forwards `OAS_QT_ROOT` and discovers current Visual Studio C++ tools through `vswhere` before legacy path fallbacks.

Static guard: `tests/windows_qt_discovery_smoke.py`. Full repository Python regression matrix after this buildfix: **90/90 PASS**. The subsequent v0.2.10.61-buildfix4 Windows configure/build passed on 2026-09-21.


## Windows header self-containment buildfix2 — 2026-09-17

Fresh Windows configure with Qt 6.10 and Visual Studio 2026 reached compilation. MSVC/MOC exposed that `src/core/application_controller.h` used `std::optional<HorizontalCoord>` without directly including `core/equatorial_frames.h`. The header is now self-contained: the defining include plus explicit `<optional>`/`<vector>` dependencies were added. Static guard: `tests/application_controller_header_smoke.py`. Full Python regression matrix after the fix: **90/90 PASS**. A subsequent v0.2.10.61-buildfix4 fresh Windows build passed on 2026-09-21.


## Windows ZWO EAF import-library ABI buildfix3 — 2026-09-18

Fresh Windows configure with Qt 6.10 / Visual Studio 2026 completed successfully. The build passed the earlier Qt/header blockers and reached `oal_driver_zwo_eaf.dll` linking, where MSVC reported the definitive `LNK4272: library machine type 'x86' conflicts with target machine type 'x64'` for the staged `EAF_focuser.lib`. Buildfix3 adds CMake inspection of the actual `.lib` COFF machine through the active MSVC linker/dump mode, automatic recovery to a machine-correct AMD64 DLL import library, and paired runtime-DLL validation. The Windows vendor bootstrap now applies the same COFF validation and no longer uses `Release` as architecture evidence for `.lib` selection. Static guard: `tools/windows_zwo_eaf_import_abi_check.py` (**24 assertions PASS**). Full Python regression matrix: **90/90 PASS**. The subsequent v0.2.10.61-buildfix4 fresh Windows build passed on 2026-09-21.

- OpenCV/UVC role hardening guard: **PASS** — real-frame connect validation, Windows backend fallback, idempotent reconnect/replacement diagnostics and Main/Guide UVC identity guard are present; basic physical webcam Main Live View and bright-region marker HIL are PASS; reconnect/hotplug remains pending.

## Canon EVF / Sky Map orientation — source qualification
- `tools/canon_edsdk_compile_check.py`: EDSDK API-shape compile PASS using the repository stub.
- `tools/canon_evf_live_view_check.py`: verifies EVF start/download/publish/stop/keepalive and sky-view projection/toggle.
- Physical EOS 550D sustained EVF Live View and reconnect/transport-loss remain HIL-pending.

## Canon EOS 550D EVF state-machine source qualification — 2026-10-06

- `tools/canon_evf_live_view_check.py`: 14/14 PASS.
- `tools/canon_evf_550d_state_machine_check.py`: 12/12 PASS.
- `tools/canon_edsdk_compile_check.py`: PASS against the repository EDSDK API-shape stub.
- Existing Canon capture/discovery/native-driver/pairing guards remain PASS.
- Physical post-fix EOS 550D Start/Stop/sustained-EVF HIL remains pending.
