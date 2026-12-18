> **Visual observation / current-sky source delta (2026-09-26; post-build HIL pending):** the desktop source now adds F11 fullscreen Projector Live View, a latest-only 60 Hz GUI presenter with separate capture/encoded-preview/GUI-present/record FPS telemetry, explicit SER ARMED/final-path/Open-folder UX, a live site/time sky with Sun/Moon/planet ephemerides plus the existing star/DSO catalogue, Moon GOTO -> Lunar tracking and tracking-off Stellarium GOTO -> Sidereal tracking, a calibrated Image Lock closed loop for stable wired/native OAL mount backends using core-owned bounded nudges, and a dedicated Moon/planet autofocus metric using limb + surface detail with pre-sweep auto-metering and final micro-refinement. Automatic Image Lock remains intentionally blocked on `synscan-wifi`/`synscan-app` until that transport passes a separate STOP HIL gate. Frozen direct-MC geometry v9 is unchanged. All 82 current `tools/*check.py` static guards pass; focused guards also pass 43/43 high-rate and 21/21 visual/current-sky assertions. This environment has no Qt6 development kit, so no new native build is claimed; fresh Windows/MSVC build and physical HIL remain required.

> **2026-09-26 pending qualification:** visual-observation/projector, current-sky ephemerides, wired/native Image Lock, Moon/planet AF and SER-path UX are implemented and static-guarded. Fresh Windows build/HIL pending; SynScan Wi-Fi STOP remains unsafe/unqualified.

> **2026-09-22 night-workflow HIL regression + source hardening (post-buildfix4, rebuild pending):** physical QHY5III462C basic capture/FITS/native Live View are HIL-positive, while three release-critical defects were reproduced. Star/Scene/Bahtinov AF reached near-focus but could stop short; star telemetry repeatedly hit the detector cap `stars=100` on a sparse high-gain field. The star detector is now local-background/MAD/SNR/HFR based, stellar AF uses median HFR, generic AF adds final micro-refinement/verification, and Scene AF final selection is less over-conservative. Direct SynScan/EQDrive Wi-Fi manual motion had a **safety FAIL** under UDP degradation: STOP could not be confirmed and one axis continued until a mount reboot. The source now serializes UDP transactions, drains stale replies, bounds manual/status latency and sends repeated out-of-band instant STOP datagrams to **both axes before any ACK/status wait**; synchronous full-state polling was removed from the press/release hot path. Plate solve correctly found only 0–3 usable matches in the sparse field, but adaptive exposure had been metering the robust-stretched solver image and wrongly reduced a dark exposure `1.5 -> 0.975 -> 0.63375 s`; feedback now uses raw-linear statistics and tracks processed-frame stars separately. Previous baseline static qualification was **94/94 PASS**; targeted guards for these changes plus direct-MC v9/parity, QHY Live and high-rate/Dual-Live pass. Fresh Windows compile and post-fix physical HIL are still required. **Geometry v9, `Axis1Sign=+1`, `Axis2Sign=-1`, Home/Park and serial/Wi-Fi polarity parity are unchanged.**

> **2026-09-21:** integrated OpenCV/UVC Main Live View is now HIL-positive. Brightest-region `(4,4)` regression is fixed in source with a dedicated detector/test; **94/94 static PASS**, and post-fix Windows visual HIL is now **PASS** (`x≈232,y≈24` on the dominant lamp).

> **OpenCV/UVC role hardening (2026-09-21, source-only):** real-frame validation, Windows MSMF/DirectShow fallback, idempotent camera reconnects, explicit replacement diagnostics and same-UVC-index Main/Guide protection are implemented. Static matrix at that source checkpoint was **93/93 PASS**; subsequent evidence confirms basic Windows integrated-webcam Main Live View, while reconnect/hotplug still need HIL; the post-fix finder marker is now HIL-positive.

> **Post-buildfix4 runtime-qualification tooling (2026-09-21):** the authoritative source now exposes the Beta gates through PowerShell (`scripts/qualify_windows_beta.ps1`), Windows CMD (`scripts/qualify_windows_beta.cmd`) and native Linux shell (`scripts/qualify_linux_beta.sh`, backed by `scripts/qualify_beta.py`), plus final telemetry in cancelled Live View operation results. This closes a measurement/evidence gap for Beta gates 1–4; the current source/static matrix is **93/93 PASS** including the shell-parity guard. It does **not** claim a new Windows/Linux build or physical HIL pass; buildfix4 remains the last qualified binary checkpoint.

> **v0.2.10.61-buildfix4 Windows/UI qualification update (2026-09-21):** the current repository now completes a fresh Windows x64 build with Qt 6.10 and Visual Studio 2026/MSVC 19.51 after the Qt-discovery, header-contract, ZWO EAF import-ABI and Scheduler link fixes. The rebuilt OpenAstroSuite launches and the supplied 1920×1080-class screenshots confirm the Adaptive Desktop shell across Devices, Live/Finder, Capture/Solve, Mount & Guide, Focus, Alignment, Scheduler, Operations, OAL Server and Profile. Long Context pages scroll inside the panel and the main application fits the current display. v0.2.10.61-buildfix4 is therefore **fresh-Windows-build-qualified and current-display UI-HIL-positive**. The broader resolution/DPI/persistence matrix and physical-device workflow HIL remain pending. Static regression remains **91/91 PASS**.

> **v0.2.10.61-buildfix4 (2026-09-18):** Windows link at 85/95 exposed a missing definition for `ApplicationController::setObservationPlan()`. The implementation and persistence/resume semantics are restored; static regression is 91/91 PASS. The subsequent v0.2.10.61-buildfix4 fresh Windows build passed on 2026-09-21.

> **Windows buildfix3 (2026-09-18):** Qt discovery and the `HorizontalCoord` header issue are past configure/compile. The latest real Windows build reached ZWO EAF linking and exposed an I386 `EAF_focuser.lib` in the staged x64 SDK. CMake/bootstrap now validate the COFF machine of `.lib` archives and recover to a verified AMD64 import library. Static matrix: **90/90 PASS**.

> 2026-09-17 buildfix: Windows Qt discovery is resilient to an empty Qt Creator `CMAKE_PREFIX_PATH` or stale preset path. OAL now resolves/validates `OAS_QT_ROOT`, sets `Qt6_DIR` explicitly and scans all `msvc*_64` kits. Static regression: 88/88 PASS.

> v0.2.10.61 restructures the desktop Qt Widgets client into Navigation | Main workspace | Context, makes all long control pages scrollable, docks the log, and adds persistent Compact/Workspace-only modes. `.61-buildfix4` is fresh-Windows-build-qualified and current-display UI-HIL-positive; broader multi-resolution/DPI/persistence GUI HIL remains pending.

> v0.2.10.60 added Assisted Polar Alignment from manual-recenter/plate-solve samples plus a persisted Observable Sky Region with Sky Map overlay, optional automated-GOTO policy and Scheduler deferral at completed exposure/SER boundaries. `.60` functionality is compile/build-qualified through v0.2.10.61-buildfix4; real-sky/mount HIL remains pending.

# Current status — OpenAstroLink / OpenAstroSuite v0.2.10.61

**Snapshot date:** 2026-09-15  
**Core/source version:** `0.2.10.61`  
**Windows qualification checkpoint:** `buildfix9`  
**Master checklist:** `CURRENT_CHECKLIST.md`

## v0.2.10.61 headline

The Qt Widgets desktop shell is now Navigation | Main workspace | Context inspector. Long workflow pages scroll instead of expanding the main window, the diagnostics Log is dockable, side panels can be hidden, and Compact/Workspace-only modes plus splitter/window state persist across restart. The prior v0.2.10.60 Assisted Polar/Observable Sky functionality is unchanged.

## Current headline

The current Windows x64/MSVC build-qualified tree is `v0.2.10.61-buildfix4` (2026-09-21): Qt 6.10, Visual Studio 2026/MSVC 19.51, WebRTC through `libdatachannel 0.24.5`, successful full build and positive Adaptive Desktop current-display UI HIL. CMake stages the WebRTC runtime DLL set, repairs ZWO EAF linkage to the DLL import library, validates vendor PE architecture, and pairs the AMD64 Canon `EDSDK_64/Library/EDSDK.lib` with the matching `EDSDK_64/Dll` runtime. The final build reaches `Linking CXX executable OpenAstroSuite.exe` without compiler/link errors.

The historical **clean Windows build** blocker is closed for the buildfix9 baseline. The v0.2.10.61 fresh Windows build gate is closed on buildfix4. Remaining UI work is the broader resolution/DPI/persistence matrix; runtime device/WebRTC/QHY qualification continues on the same current tree.

## Physically/build confirmed

- ✅ Adaptive Desktop v0.2.10.61-buildfix4 fresh Windows build + current-display UI HIL; evidence: `evidence/hil/adaptive_desktop_2026-09-21/`.

- ✅ Fresh Windows x64/MSVC configure on 2026-09-08 with `OAL WebRTC preview transport: enabled (LibDataChannel::LibDataChannel)`.
- ✅ WebRTC runtime staging: five non-CRT DLLs from the per-user vcpkg runtime directory are staged into the build.
- ✅ QHY and ZWO ASI same-architecture runtime staging.
- ✅ ZWO EAF CMake recovery from `EAF_focuser-static.lib` to the correct `EAF_focuser.lib` DLL import library; same-architecture runtime staging.
- ✅ Canon EDSDK pair locking: AMD64 `EDSDK_64/Library/EDSDK.lib` is paired with `EDSDK_64/Dll`, replacing the stale x86 `EDSDK/Dll` runtime selection; two AMD64 Canon DLLs are staged.
- ✅ Fresh buildfix9 Windows build reaches the final `OpenAstroSuite.exe` link successfully.
- ✅ Earlier `.58` runtime smoke: node starts after WebRTC DLL staging and OpenCV/UVC Live View works at `Capture FPS=MAX`, `Preview=60`.
- ✅ Direct-MC mount coordinate model **v9** remains HIL-qualified on the real mount with `Axis1Sign=+1`, `Axis2Sign=-1`.
- ✅ Free-point Sky Map GOTO physically moves the real mount.
- ✅ Sky Map target → Scheduler transfer works.
- ✅ QHY5III462C still FITS and native Live View are historically HIL-positive.
- ✅ Gemini focuser basic motion/status and AF cancel/start-position restore are HIL-positive.
- ✅ SER opens in AutoStakkert.
- ✅ Mount GOTO abort is HIL-positive.

## Immediate pending runtime/HIL

1. Fresh Windows configure/build of v0.2.10.61; verify the adaptive shell at 1366×768 through 2560×1440 and representative 100/125/150% scaling.

2. Restart buildfix9 node and require `oal.canon` + `oal.zwo.eaf` in the native registry with no `ERROR_BAD_EXE_FORMAT` / `%1 is not a valid Win32 application`.
3. Confirm Live View telemetry reports actual `webrtc-datachannel`, not only `/video` fallback.
4. QHY short-exposure HIL at `Capture FPS=MAX`, `Preview=60`; measure capture/record/preview FPS and drop counters.
5. 5–10 minute SER with `recordDropped=0`, then reconcile AutoStakkert frame count with telemetry/sidecar.
6. Preview 15/30/60/MAX while recording; preview policy must not reduce acquisition/recording throughput.
7. Main + Guide Dual Live on two physical cameras with independent exposure/gain/rates and per-role WebRTC fallback.
8. 30–50 rapid direct-Wi-Fi manual slew press/release/direction changes; no ignored press and no continued motion after release.
9. Repeat Scene AF and sparse-scene still auto-exposure HIL; then night star/HFR AF.
10. Scheduler → ASTAP/recenter → planetary → mosaic → Polar Alignment → full supervised night.

## High-rate/WebRTC architecture

- `captureFpsLimit=0` means camera maximum; preview has an independent limit, default 60 FPS.
- Raw SER is appended before preview/debayer/JPEG/network work.
- `/events` carries JSON control/state.
- `/video` carries binary OALV v1 fallback preview.
- `/webrtc` carries signaling; `oalv-main` and `oalv-guide` are independent unordered, partially reliable DataChannels.
- OALW v1 fragments carry the existing OALV/JPEG packet. RTP H.264/H.265/AV1 media tracks are not implemented yet.
- Slow networking is allowed to drop preview; it must not silently drop SER recording.

Current v0.2.10.61 static evidence: **91/91 repository regression scripts PASS**, including **39/39 Adaptive Desktop Layout**, **43/43 WebRTC**, and **43/43 high-rate/Dual-Live** checks.

## Implemented but awaiting current HIL

- 🟡 Direct SynScan/EQDrive Wi-Fi manual-slew retry + instant-stop + post-condition verification + fail-safe stop.
- 🟡 Stateful mount-axis inversion checkboxes.
- 🟡 Sky Map target synchronization into Mount tab.
- 🟡 Scene AF bright-tail metering + tiled contrast + compact search + repeatability gate.
- 🟡 Sparse-scene still auto-exposure P99.5 controller + hysteresis/crossing + gain-change reset.
- 🟡 Camera footprints, mosaic overlay and Stellarium FOV export.
- 🟡 Actual WebRTC transport/fallback, high-rate QHY, zero-drop SER and simultaneous Main+Guide Dual Live.

## Frozen mount facts

- Coordinate model: **v9**.
- Qualified signs: `Axis1Sign=+1`, `Axis2Sign=-1`.
- Native serial EQDrive and direct UDP/11880 SynScan/EQDrive Wi-Fi share the same Core geometry/GOTO planning.
- **Do not change** v9 geometry, axis meaning, Home/Park convention, serial/Wi-Fi parity or polarity without new contradictory HIL evidence.
- The hidden `maxNativeGotoDeg`/15° qualification gate is removed. Operator sky-safety and explicit raw-axis mechanical guards remain separate mechanisms.

## Mobile client work started early (source scaffold)

The OAL 1.0 mobile/touch track has now started without changing the current 0.3 Beta release boundary. `mobile/` contains a first functional thin-client vertical slice:

- Android: Qt 6.10 / Qt Quick Controls, standalone CMake APK/AAB target;
- Sailfish OS: Qt 5.6-compatible / Sailfish Silica, qmake + RPM target;
- shared Qt-5.6-compatible C++ client for HTTP state/commands, `/events`, OALV `/video`, Live View/SER, mount STOP/manual/tracking and focuser controls.

This is **source/static only** until Android and Sailfish SDK builds plus device/emulator HIL are completed. Mobile work is not a blocker for 0.3 Beta. See `docs/MOBILE_CLIENTS.md`.

## Beta boundary

The old Windows compilation blocker is closed. The supervised `0.3 Beta` gate is now predominantly **runtime/HIL qualification**, not missing core implementation. See `CURRENT_CHECKLIST.md` for the complete master checklist and `ROADMAP_P0_P1_IMPLEMENTATION.md` for the execution order.

Smart Telescope UX remains OAL 1.0 scope.
