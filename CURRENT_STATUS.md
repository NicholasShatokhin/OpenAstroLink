> **2026-10-09 Canon EDSDK MSVC compile buildfix:** the first clean Windows rebuild after linker-environment hardening reached `oal_driver_canon` compilation and exposed MSVC C3487 in the EVF restore retry lambda: real Canon EDSDK error constants are `long` expressions while `EdsError` is the SDK typedef, so `auto` lambda return deduction mixed two types. `retryProperty` now has an explicit `-> EdsError` return type. The EDSDK test stub now deliberately models Canon's long-valued error constants so `canon_edsdk_compile_check.py` reproduces this class of failure on Linux/Clang/GCC. Targeted Canon/MSVC guards pass; fresh Windows rebuild remains the gate.

> **Canon EOS 550D EVF repeated-restart HIL (2026-10-06; post-fix retest pending):** physical EVF/JPEG Live View is confirmed working and the first Start/Stop cycles succeeded, but a later restart wedged: the GUI observed repeated HTTP timeouts and the body remained in Live View until power-cycle. Source analysis found that `camera.liveStop` could be blocked behind the normal per-device loader lane held by `camera.liveFrame`, and that transient `DEVICE_BUSY`/`OBJECT_NOTREADY` during EVF restore could discard the saved pre-Live-View state. The source now gives Canon `camera.liveStop` a lock-bypassing phase-1 path, requests it immediately from operation cancellation, uses a timed camera operation mutex, performs retry+readback verification for `Evf_OutputDevice`/`Evf_Mode`, preserves stale cleanup state on failure, refuses a new Live View until stale state is cleaned, and lets an in-flight frame finish cleanup after observing the stop flag. This is **source-qualified only**; require 10 consecutive Start/Stop cycles, then 20–30 min EVF + Stop + still capture + USB reconnect before Canon EVF is release-qualified.


## 2026-10-09 Windows MSVC linker-environment hardening

A Windows configure failure was reproduced where `cl.exe` was the correct MSVC compiler but CMake selected `C:/Strawberry/c/bin/ld.exe` as `CMAKE_LINKER`. The Windows build wrapper now resolves `link.exe` directly from `VCToolsInstallDir`, clears GNU binutils environment hints (`LD`, `AR`, `RANLIB`, ...), explicitly passes `CMAKE_LINKER`, prefers Visual Studio Ninja, and automatically discards a contaminated CMake cache. Source guard: `tools/windows_msvc_linker_hardening_check.py` (9/9 PASS). Fresh Windows rebuild remains the qualification step.


- Canon EOS native Live View: dedicated EDSDK EVF-to-PC/JPEG streaming source is now implemented; no repeated still shutter captures and no movie recording are required. EOS 550D sustained Live View/reconnect HIL is pending.
- Sky Map orientation: Stellarium-style observer sky view (east left / west right) is now the default, with a persistent map-view orientation toggle.
> **Visual observation / current-sky source delta (2026-09-26; post-build HIL pending):** the desktop source now adds F11 fullscreen Projector Live View, a latest-only 60 Hz GUI presenter with separate capture/encoded-preview/GUI-present/record FPS telemetry, explicit SER ARMED/final-path/Open-folder UX, a live site/time sky with Sun/Moon/planet ephemerides plus the existing star/DSO catalogue, Moon GOTO -> Lunar tracking and tracking-off Stellarium GOTO -> Sidereal tracking, a calibrated Image Lock closed loop for stable wired/native OAL mount backends using core-owned bounded nudges, and a dedicated Moon/planet autofocus metric using limb + surface detail with pre-sweep auto-metering and final micro-refinement. Automatic Image Lock remains intentionally blocked on `synscan-wifi`/`synscan-app` until that transport passes a separate STOP HIL gate. Frozen direct-MC geometry v9 is unchanged. All 82 current `tools/*check.py` static guards pass; focused guards also pass 43/43 high-rate and 21/21 visual/current-sky assertions. This environment has no Qt6 development kit, so no new native build is claimed; fresh Windows/MSVC build and physical HIL remain required.

> **2026-09-26 visual-observation/current-sky source checkpoint (fresh build/HIL pending):** Added F11 projector Live View with latest-frame presentation and separate capture/preview/GUI-present/record FPS telemetry; removed duplicate high-rate Live View delivery into the still-frame GUI path; added live local-sky Sun/Moon/planet ephemerides, Lunar tracking for Moon Sky Map targets and an explicit Stellarium Moon-rate shortcut; added calibrated Image Lock with core-owned timed `nudge-axes` corrections for wired/native OAL mounts while keeping SynScan Wi-Fi closed-loop disabled; added Moon/planet ROI autofocus metric and pre-sweep auto-meter; and made SER final path/frame count plus locally reachable folder explicit. Source/static guards pass; fresh Windows build and physical retest are still required. The 2026-09-25 SynScan Wi-Fi STOP HIL remains a safety FAIL and is not claimed fixed by this delta.

> **2026-09-22 night-workflow HIL regression + source hardening (post-buildfix4, rebuild pending):** physical QHY5III462C basic capture/FITS/native Live View are HIL-positive, while three release-critical defects were reproduced. Star/Scene/Bahtinov AF reached near-focus but could stop short; star telemetry repeatedly hit the detector cap `stars=100` on a sparse high-gain field. The star detector is now local-background/MAD/SNR/HFR based, stellar AF uses median HFR, generic AF adds final micro-refinement/verification, and Scene AF final selection is less over-conservative. Direct SynScan/EQDrive Wi-Fi manual motion had a **safety FAIL** under UDP degradation: STOP could not be confirmed and one axis continued until a mount reboot. The source now serializes UDP transactions, drains stale replies, bounds manual/status latency and sends repeated out-of-band instant STOP datagrams to **both axes before any ACK/status wait**; synchronous full-state polling was removed from the press/release hot path. Plate solve correctly found only 0–3 usable matches in the sparse field, but adaptive exposure had been metering the robust-stretched solver image and wrongly reduced a dark exposure `1.5 -> 0.975 -> 0.63375 s`; feedback now uses raw-linear statistics and tracks processed-frame stars separately. Previous baseline static qualification was **94/94 PASS**; targeted guards for these changes plus direct-MC v9/parity, QHY Live and high-rate/Dual-Live pass. Fresh Windows compile and post-fix physical HIL are still required. **Geometry v9, `Axis1Sign=+1`, `Axis2Sign=-1`, Home/Park and serial/Wi-Fi polarity parity are unchanged.**

> **Bright-region detector hotfix + UVC HIL evidence (2026-09-21):** the supplied Windows screenshot confirms the integrated OpenCV/UVC camera is delivering a real Main Live View after the previously active simulated camera is disconnected. The same run exposed a real finder defect: `Highlight brightest region` always reported the first tile centre (`x=4,y=4` at 320x240/bin2). Root cause was `quint64 count=0,best=-1`, which converted `best` to `UINT64_MAX`; no tile mean could replace it. Detection is now a standalone tested algorithm with a floating-point maximum, original-frame coordinate mapping and flat-frame rejection. Current source/static matrix: **94/94 PASS**. Post-fix Windows HIL is now **PASS**: the marker lands on the dominant lamp and reports meaningful original-frame coordinates (`x≈232,y≈24`) instead of the historical `(4,4)` failure. Mount geometry v9 is untouched.

> **OpenCV/UVC failed-connect UI + warm-up hardening delta (2026-09-21):** a desktop repro showed that selecting `opencv` and pressing Connect could appear to fall back instantly to legacy `simulated`. Root cause: when the OpenCV connect failed, the previously connected simulated camera correctly remained active, but every state refresh silently rewrote the operator's backend combo to that active backend. The Devices UI now preserves a user-edited backend/endpoint until a connect succeeds or Disconnect is requested, reports `Selected ... is not applied` when the old camera is still active, and logs/shows the actual connection error. Windows UVC probing now uses a bounded 1.8 s first-frame warm-up per MSMF/DirectShow/auto candidate instead of eight immediate reads, avoiding false negatives from asynchronous integrated-camera startup. ApplicationController also logs failed Main/Guide camera connects. Static regression remains **93/93 PASS**. Integrated-webcam Main Live View is now physically confirmed; failed-connect/reconnect/hotplug edge cases remain separate pending gates.

> **OpenCV/UVC role hardening source delta (2026-09-21):** a field log showed `OpenCV/UVC camera 0` successfully opening as Guide and then being replaced by `Native OAL simulated star camera`; this was role replacement, not an OpenCV discovery failure. The source now validates a real UVC frame before declaring Connected, uses Windows MSMF -> DirectShow -> auto fallback, makes repeated same-device connects idempotent, logs every camera connect/replacement, rejects one physical UVC index in both Main+Guide roles, validates non-negative OpenCV indices, and labels Main/Guide roles more clearly in the desktop UI. Static qualification is **93/93 PASS**. Integrated-webcam Main Live View is now HIL-positive; reconnect/hotplug and Dual-Live physical-camera coverage remain pending. buildfix4 remains the last full binary-qualified checkpoint.

> **Post-buildfix4 runtime-qualification tooling (2026-09-21):** the authoritative source now exposes the Beta gates through PowerShell (`scripts/qualify_windows_beta.ps1`), Windows CMD (`scripts/qualify_windows_beta.cmd`) and native Linux shell (`scripts/qualify_linux_beta.sh`, backed by `scripts/qualify_beta.py`), plus final telemetry in cancelled Live View operation results. This closes a measurement/evidence gap for Beta gates 1–4; the current source/static matrix is **93/93 PASS** including the shell-parity guard. It does **not** claim a new Windows/Linux build or physical HIL pass; buildfix4 remains the last qualified binary checkpoint.

> **v0.2.10.61-buildfix4 Windows/UI qualification update (2026-09-21):** the current repository now completes a fresh Windows x64 build with Qt 6.10 and Visual Studio 2026/MSVC 19.51 after the Qt-discovery, header-contract, ZWO EAF import-ABI and Scheduler link fixes. The rebuilt OpenAstroSuite launches and the supplied 1920×1080-class screenshots confirm the Adaptive Desktop shell across Devices, Live/Finder, Capture/Solve, Mount & Guide, Focus, Alignment, Scheduler, Operations, OAL Server and Profile. Long Context pages scroll inside the panel and the main application fits the current display. v0.2.10.61-buildfix4 is therefore **fresh-Windows-build-qualified and current-display UI-HIL-positive**. The broader resolution/DPI/persistence matrix and physical-device workflow HIL remain pending. Static regression remains **91/91 PASS**.

> **v0.2.10.61 Windows scheduler-link buildfix4 (2026-09-18):** The fresh Windows build after buildfix3 reached 85/95 and exposed one missing linker symbol: `ApplicationController::setObservationPlan(const ObservationPlan&, QString*)` was declared and used but had no definition after the scheduler/restricted-sky refactor. The implementation is restored with safe plan-replacement semantics: empty plans are rejected, an active session cannot be replaced, the Scheduler normalizes the plan, the normalized plan is persisted, the resume cursor resets to block 0 and the armed flag is cleared. A dedicated linkage-contract regression guard was added. Static regression is **91/91 PASS**; fresh Windows link/build remains the qualification gate.

> **v0.2.10.61 Windows ZWO EAF import-library ABI buildfix3 (2026-09-18):** Fresh Windows configure with Qt 6.10 / Visual Studio 2026 succeeded, and the build reached the ZWO EAF driver link where it exposed the exact ABI blocker: the staged `EAF_focuser.lib` was COFF machine `I386` while the target is `AMD64`. CMake now inspects the actual `.lib` machine through the active MSVC `link /dump /headers`, rejects static/wrong-architecture archives, and automatically searches for a machine-correct import library (including `C:/SDK/ZWO/EAF/lib/Windows/x64/Release/EAF_focuser.lib`). The Windows bootstrap no longer treats `Release` as x64 evidence either: it stages only `.lib` files that actually pass AMD64 COFF validation. A dedicated regression guard was added. Static regression is **90/90 PASS**; a fresh Windows build after buildfix3 remains the qualification gate.

> **v0.2.10.61 Windows header self-containment buildfix2 (2026-09-17):** Fresh Windows configure now reaches compilation with Qt 6.10 and Visual Studio 2026. MSVC/MOC exposed that `application_controller.h` stored `std::optional<HorizontalCoord>` without including `core/equatorial_frames.h`, relying on `.cpp` include order. The header now includes the defining header plus explicit `<optional>`/`<vector>` dependencies. A dedicated regression guard was added. Static regression is 90/90 PASS; the subsequent v0.2.10.61-buildfix4 Windows build passed on 2026-09-21.

> **v0.2.10.61 Windows Qt discovery buildfix (2026-09-17):** Qt Creator was observed passing an empty `CMAKE_PREFIX_PATH`, while a raw user preset could retain a stale hard-coded Qt prefix. Native configure now imports `OAS_QT_ROOT`, reads the dedicated Qt record, scans all `msvc*_64` kits, validates required Qt modules, and sets `Qt6_DIR` explicitly. `build_windows.ps1` forwards `OAS_QT_ROOT` and can discover current Visual Studio C++ tools via `vswhere`. Static regression is now 90/90 PASS; fresh Windows configure/build remains the qualification gate.

> **Historical v0.2.10.61 source checkpoint (2026-09-15):** the adaptive desktop shell was source/static-qualified before Windows build qualification. That build gate is now closed by buildfix4 on 2026-09-21; only the broader resolution/DPI/persistence matrix remains.

> **v0.2.10.60 Assisted Polar / Observable Sky source checkpoint (2026-09-14):** Added manual-recenter Assisted Polar Alignment with local-horizontal 3-D rotation fitting, fit RMS/sky-span/confidence diagnostics, and both selected-target and plate-solved sampling. Added a persisted two-corner local Alt/Az Observable Sky Region, Sky Map overlay, automated-GOTO visibility policy, and scheduler deferral/transition at safe exposure/SER boundaries. These features are included in the successfully built v0.2.10.61-buildfix4 tree; real-mount/real-sky HIL remains pending. Frozen direct-MC geometry v9 is unchanged.

> **v0.2.10.59 Night Vision HIL update (2026-09-10):** Desktop OpenAstroSuite Night Vision and Strict Night Mode are now Windows runtime/HIL-positive. The supplied HIL screenshots confirm red-only Strict custom graphics and a black→red monochrome Live View while a capture/solve image remains in its original grayscale palette. This confirms the intended display-only separation. Persistence across restart, true-colour UVC protection and RAW/Debayer gating still need explicit acceptance. The last fully logged fresh Windows build-qualified tree remains v0.2.10.58-buildfix9.

# Current status — OpenAstroLink / OpenAstroSuite v0.2.10.61

**Snapshot date:** 2026-09-22  
**Core/source version:** `0.2.10.61`  
**Last fresh Windows build-qualified checkpoint:** `v0.2.10.61-buildfix4`  
**Master checklist:** `docs/CURRENT_CHECKLIST.md`

## v0.2.10.61 headline

The desktop client no longer exposes the main workspace and every expert control page side-by-side as two permanently wide tab columns. The new shell separates Navigation, the central Imaging/Dual Live/Sky Map workspace and a hideable Context inspector. Long control pages are scrollable; diagnostics are a dock; Compact and Workspace-only modes are persistent. This checkpoint is presentation-only and does not alter node APIs, science capture, WebRTC/OALV, scheduler semantics or mount geometry.

## Current headline

The current Windows x64/MSVC observatory tree (`v0.2.10.61-buildfix4`) now configures and builds successfully with Qt 6.10, Visual Studio 2026/MSVC 19.51 and WebRTC enabled through `libdatachannel 0.24.5`. The rebuilt Adaptive Desktop GUI also launches successfully and is UI-HIL-positive on the supplied 1920×1080-class desktop capture. CMake stages the WebRTC runtime DLL set, repairs ZWO EAF linkage to the DLL import library, validates vendor PE architecture, and pairs the AMD64 Canon `EDSDK_64/Library/EDSDK.lib` with the matching `EDSDK_64/Dll` runtime. The final build reaches `Linking CXX executable OpenAstroSuite.exe` without compiler/link errors.

The historical **clean Windows build** blocker is closed on the current buildfix4 tree. The fresh v0.2.10.61 Windows build gate is now closed. Remaining Adaptive Desktop work is the broader screen-size/DPI/persistence matrix; runtime device/WebRTC/QHY qualification continues on this same current tree.

## Physically/build confirmed

- ✅ Adaptive Desktop v0.2.10.61-buildfix4 fresh Windows build + current-display UI HIL; evidence: `evidence/hil/adaptive_desktop_2026-09-21/`.

- ✅ Fresh Windows x64/MSVC configure on 2026-09-08 with `OAL WebRTC preview transport: enabled (LibDataChannel::LibDataChannel)`.
- ✅ WebRTC runtime staging: five non-CRT DLLs from the per-user vcpkg runtime directory are staged into the build.
- ✅ QHY and ZWO ASI same-architecture runtime staging.
- ✅ ZWO EAF CMake recovery from `EAF_focuser-static.lib` to the correct `EAF_focuser.lib` DLL import library; same-architecture runtime staging.
- ✅ Canon EDSDK pair locking: AMD64 `EDSDK_64/Library/EDSDK.lib` is paired with `EDSDK_64/Dll`, replacing the stale x86 `EDSDK/Dll` runtime selection; two AMD64 Canon DLLs are staged.
- ✅ Fresh buildfix9 Windows build reaches the final `OpenAstroSuite.exe` link successfully.
- ✅ Earlier `.58` runtime smoke: node starts after WebRTC DLL staging and OpenCV/UVC Live View works at `Capture FPS=MAX`, `Preview=60`.
- ✅ v0.2.10.59 Windows UI HIL: Night Vision and Strict Night Mode visibly switch and Strict custom graphics render red-only.
- ✅ v0.2.10.59 monochrome Live View black→red palette HIL on the simulated star camera.
- ✅ Display-only separation visually confirmed: the capture/solve image remains grayscale while the surrounding Strict UI/histogram are red-only.
- ✅ Direct-MC mount coordinate model **v9** remains HIL-qualified on the real mount with `Axis1Sign=+1`, `Axis2Sign=-1`.
- ✅ Free-point Sky Map GOTO physically moves the real mount.
- ✅ Sky Map target → Scheduler transfer works.
- ✅ QHY5III462C still FITS and native Live View are historically HIL-positive.
- ✅ Gemini focuser basic motion/status and AF cancel/start-position restore are HIL-positive.
- ✅ SER opens in AutoStakkert.
- ✅ Mount GOTO abort is HIL-positive.

## Public site/documentation

- ✅ `openastro.link` and `www.openastro.link` are currently reachable and serve HTTPS.
- 🟡 The live deployment observed on 2026-09-09 still serves an older site snapshot, so DNS is no longer the blocker; **deploying the current site source is**.
- ✅ Current repository site source now includes the project rationale, public manifesto, user/astronomer documentation, OAL core developer documentation, third-party integration documentation and driver-SDK entry points, with Ukrainian mirrors.

## Immediate pending runtime/HIL

1. Fresh Windows configure/build of v0.2.10.61; verify the adaptive shell at 1366×768 through 2560×1440 and representative 100/125/150% scaling.

Night Vision core visual HIL is now positive. Remaining Night Vision acceptance is: saved Strict mode across restart/core chooser, true-colour UVC remaining colour with black→red enabled, and RAW/Debayer OFF/ON gating.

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
- ✅ Night Vision / Strict Night Mode core visual behaviour and monochrome black→red Live View palette are Windows HIL-positive.
- 🟡 Night Vision persistence, true-colour UVC protection and RAW/Debayer gating remain explicit acceptance items.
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

The old Windows compilation blocker is closed. The supervised `0.3 Beta` gate is now predominantly **runtime/HIL qualification**, not missing core implementation. See `docs/CURRENT_CHECKLIST.md` for the complete master checklist and `docs/ROADMAP_P0_P1_IMPLEMENTATION.md` for the execution order.

Smart Telescope UX remains OAL 1.0 scope.

## 2026-10-06 Canon EOS 550D EVF HIL follow-up

- 🟡 EOS 550D EVF transport reached ~17.9 FPS only after the physical camera live/movie control was activated during HIL; Stop then failed to release the session cleanly.
- ✅ Source root cause hardening: TFT+PC compatibility output, startup frame verification, preserved/restored EVF output+mode, and preemptive `liveStopRequested` before the EDSDK operation mutex.
- 🟡 Post-fix Windows HIL is required before Canon EVF is release-qualified.
- ✅ Sky Map Stellarium-style observer-looking-up orientation (E left / W right) is visually HIL-positive.
