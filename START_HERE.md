> **Windows rebuild note (2026-10-09):** after the MSVC linker environment was repaired, compilation exposed Canon EDSDK C3487 in the EVF restore lambda. The lambda now returns `EdsError` explicitly and the EDSDK compile stub models the real header's long-valued error constants. Re-run a clean Windows build; no source rollback is required.

> **Canon EOS 550D EVF repeated-restart HIL (2026-10-06; post-fix retest pending):** physical EVF/JPEG Live View is confirmed working and the first Start/Stop cycles succeeded, but a later restart wedged: the GUI observed repeated HTTP timeouts and the body remained in Live View until power-cycle. Source analysis found that `camera.liveStop` could be blocked behind the normal per-device loader lane held by `camera.liveFrame`, and that transient `DEVICE_BUSY`/`OBJECT_NOTREADY` during EVF restore could discard the saved pre-Live-View state. The source now gives Canon `camera.liveStop` a lock-bypassing phase-1 path, requests it immediately from operation cancellation, uses a timed camera operation mutex, performs retry+readback verification for `Evf_OutputDevice`/`Evf_Mode`, preserves stale cleanup state on failure, refuses a new Live View until stale state is cleaned, and lets an in-flight frame finish cleanup after observing the stop flag. This is **source-qualified only**; require 10 consecutive Start/Stop cycles, then 20–30 min EVF + Stop + still capture + USB reconnect before Canon EVF is release-qualified.


### Windows build environment note (2026-10-09)
If Strawberry Perl/MinGW/MSYS is installed, use `scripts/build_windows.cmd` / `.ps1`; the wrapper now forces the MSVC `link.exe` from `VCToolsInstallDir` and repairs a cached GNU `ld.exe` linker selection automatically.


> **Visual observation / current-sky source delta (2026-09-26; post-build HIL pending):** the desktop source now adds F11 fullscreen Projector Live View, a latest-only 60 Hz GUI presenter with separate capture/encoded-preview/GUI-present/record FPS telemetry, explicit SER ARMED/final-path/Open-folder UX, a live site/time sky with Sun/Moon/planet ephemerides plus the existing star/DSO catalogue, Moon GOTO -> Lunar tracking and tracking-off Stellarium GOTO -> Sidereal tracking, a calibrated Image Lock closed loop for stable wired/native OAL mount backends using core-owned bounded nudges, and a dedicated Moon/planet autofocus metric using limb + surface detail with pre-sweep auto-metering and final micro-refinement. Automatic Image Lock remains intentionally blocked on `synscan-wifi`/`synscan-app` until that transport passes a separate STOP HIL gate. Frozen direct-MC geometry v9 is unchanged. All 82 current `tools/*check.py` static guards pass; focused guards also pass 43/43 high-rate and 21/21 visual/current-sky assertions. This environment has no Qt6 development kit, so no new native build is claimed; fresh Windows/MSVC build and physical HIL remain required.

> **2026-09-26 visual-observation source delta:** F11 projector Live View, latest-frame FPS presentation, live current-sky solar-system overlay, wired/native Image Lock with node-owned timed nudges, Moon/planet AF metric, explicit Moon tracking shortcut, and SER path/folder UX are implemented. Fresh Windows build and physical HIL remain pending; SynScan Wi-Fi Image Lock stays disabled after the 2026-09-25 STOP safety failure.

> **2026-09-22 night-workflow HIL regression + source hardening (post-buildfix4, rebuild pending):** physical QHY5III462C basic capture/FITS/native Live View are HIL-positive, while three release-critical defects were reproduced. Star/Scene/Bahtinov AF reached near-focus but could stop short; star telemetry repeatedly hit the detector cap `stars=100` on a sparse high-gain field. The star detector is now local-background/MAD/SNR/HFR based, stellar AF uses median HFR, generic AF adds final micro-refinement/verification, and Scene AF final selection is less over-conservative. Direct SynScan/EQDrive Wi-Fi manual motion had a **safety FAIL** under UDP degradation: STOP could not be confirmed and one axis continued until a mount reboot. The source now serializes UDP transactions, drains stale replies, bounds manual/status latency and sends repeated out-of-band instant STOP datagrams to **both axes before any ACK/status wait**; synchronous full-state polling was removed from the press/release hot path. Plate solve correctly found only 0–3 usable matches in the sparse field, but adaptive exposure had been metering the robust-stretched solver image and wrongly reduced a dark exposure `1.5 -> 0.975 -> 0.63375 s`; feedback now uses raw-linear statistics and tracks processed-frame stars separately. Previous baseline static qualification was **94/94 PASS**; targeted guards for these changes plus direct-MC v9/parity, QHY Live and high-rate/Dual-Live pass. Fresh Windows compile and post-fix physical HIL are still required. **Geometry v9, `Axis1Sign=+1`, `Axis2Sign=-1`, Home/Park and serial/Wi-Fi polarity parity are unchanged.**

> **2026-09-21 finder hotfix:** Windows integrated OpenCV/UVC Main Live View is now HIL-positive from supplied runtime evidence. A separate bright-region bug that forced `(4,4)` was traced to an unsigned `best=-1` accumulator and fixed with a dedicated detector + regression test. Source/static matrix: **94/94 PASS**; post-fix Windows visual HIL is now **PASS** with the marker on the dominant lamp at `x≈232,y≈24`.

> **OpenCV/UVC hardening (2026-09-21, source only):** after a runtime log showed UVC index 0 connecting successfully and then being replaced in the Guide role by the native simulated camera, camera-role diagnostics and UVC validation were hardened. Windows now probes MSMF/DirectShow/auto and requires a readable frame before Connected; duplicate connects are idempotent and replacements are explicit in logs. Static matrix at that source checkpoint: **93/93 PASS**; subsequent evidence confirms basic integrated-webcam Main Live View.

# START HERE — OpenAstroLink / OpenAstroSuite v0.2.10.61-buildfix4

> **Shell parity note (2026-09-21):** Beta runtime qualification is callable from PowerShell, Windows CMD, and native Linux shell; see `docs/HIGH_RATE_STREAMING.md`.


> **Post-buildfix4 source delta (2026-09-21):** Beta gates 1–4 now have reproducible PowerShell, Windows CMD and Linux-shell qualification entry points (`scripts/qualify_windows_beta.ps1`, `.cmd`, `scripts/qualify_linux_beta.sh` / `scripts/qualify_beta.py`), and a normally cancelled Live View preserves final frame/FPS/drop/SER-path telemetry. Current source static regression is 94/94 PASS; physical Beta qualification remains pending.

**Authoritative snapshot:** 2026-09-21  
**Qualification:** fresh Windows x64 build PASS; Adaptive Desktop baseline UI HIL PASS; current source static regression 94/94 PASS.

## Read first

1. `CURRENT_STATUS.md`
2. `docs/CURRENT_CHECKLIST.md`
3. `docs/RELEASE_0.2.10.61.md`
4. `docs/ADAPTIVE_DESKTOP_LAYOUT.md`
5. `docs/ASSISTED_POLAR_ALIGNMENT.md`
6. `docs/OBSERVABLE_SKY_REGION.md`
7. `docs/NEW_CHAT_HANDOFF.md`
8. `docs/MOUNT_GEOMETRY.md`
9. `docs/HIGH_RATE_STREAMING.md`
10. `docs/WEBRTC_STREAMING.md`
11. `docs/VALIDATION.md`
12. `docs/ROADMAP_P0_P1_IMPLEMENTATION.md`
13. `PROJECT_MANIFEST.md`

English documentation is canonical; `docs/uk/` and `*_UA.md` are Ukrainian mirrors.

## Frozen facts

- Direct-MC mount geometry **v9** is HIL-qualified: `Axis1Sign=+1`, `Axis2Sign=-1`.
- Do not change geometry v9, Home/Park convention, axis meaning, polarity or serial/Wi-Fi parity without new contradictory HIL evidence.
- The hidden 15° driver GOTO limit is removed; operator sky-safety and raw-axis mechanical guard remain separate mechanisms.
- Native OAL drivers are default; INDI is optional compatibility and OFF by default.
- Smart Telescope UX remains OAL 1.0 scope. The mobile Qt Quick/QML track has started early as a non-Beta-blocking source scaffold: Android Qt 6.10 + Sailfish Qt 5.6-compatible; see `docs/MOBILE_CLIENTS.md`.

## Current Windows state

- ✅ Qt 6.10 discovery works even with stale/empty Qt Creator `CMAKE_PREFIX_PATH`; Visual Studio 2026/MSVC 19.51 is detected.
- ✅ WebRTC/libdatachannel configure and runtime DLL staging.
- ✅ ZWO EAF wrong-architecture import-library recovery to verified AMD64 `.lib`.
- ✅ Canon EDSDK AMD64 import/runtime pairing.
- ✅ `ApplicationController::setObservationPlan()` scheduler link/persistence contract restored.
- ✅ Fresh v0.2.10.61-buildfix4 build succeeds and OpenAstroSuite launches.
- ✅ Adaptive Desktop fits the supplied 1920×1080-class viewport; all major Context pages are reachable and long pages scroll internally.
- 🟡 Broader 1366×768…2560×1440 and 100/125/150% DPI/persistence matrix remains.

## Immediate Beta sequence

1. Canon + ZWO EAF node-registry runtime load on buildfix4.
2. QHY MAX/Preview-60 high-rate HIL and 5–10 min zero-drop SER.
3. Actual WebRTC transport/fallback/reconnect and Main+Guide Dual Live.
4. 30–50 rapid direct-Wi-Fi press/release/direction-change HIL.
5. Scene AF and sparse-scene still auto-exposure repeatability/LOCK; then night HFR AF.
6. Scheduler DSO + ASTAP/recenter.
7. Planetary SER/ROI.
8. Mosaic 2×2 + framing overlays.
9. Automatic + Assisted Polar Alignment and Observable Sky real-sky HIL.
10. Discovery/hotplug, portable Windows package, clean-machine test and full supervised night.

### Current source delta — Canon EVF / Sky orientation
Native Canon EDSDK Live View now uses EVF-to-PC JPEG streaming instead of repeated still captures. EOS 550D HIL is pending. Sky Map defaults to observer-looking-up orientation (E left / W right), matching Stellarium.

### Canon EOS 550D EVF retest required
The 2026-10-06 HIL exposed an older-EOS EVF start/stop state-machine defect. The current source uses TFT+PC output, verifies a real EVF frame before declaring Live View ready, and preempts blocked frame waits during Stop. Rebuild before retesting; Canon EVF remains HIL-pending.
