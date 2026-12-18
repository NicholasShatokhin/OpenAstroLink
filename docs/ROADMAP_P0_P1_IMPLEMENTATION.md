> **Canon EOS 550D EVF repeated-restart HIL (2026-10-06; post-fix retest pending):** physical EVF/JPEG Live View is confirmed working and the first Start/Stop cycles succeeded, but a later restart wedged: the GUI observed repeated HTTP timeouts and the body remained in Live View until power-cycle. Source analysis found that `camera.liveStop` could be blocked behind the normal per-device loader lane held by `camera.liveFrame`, and that transient `DEVICE_BUSY`/`OBJECT_NOTREADY` during EVF restore could discard the saved pre-Live-View state. The source now gives Canon `camera.liveStop` a lock-bypassing phase-1 path, requests it immediately from operation cancellation, uses a timed camera operation mutex, performs retry+readback verification for `Evf_OutputDevice`/`Evf_Mode`, preserves stale cleanup state on failure, refuses a new Live View until stale state is cleaned, and lets an in-flight frame finish cleanup after observing the stop flag. This is **source-qualified only**; require 10 consecutive Start/Stop cycles, then 20–30 min EVF + Stop + still capture + USB reconnect before Canon EVF is release-qualified.

> **Visual observation / current-sky source delta (2026-09-26; post-build HIL pending):** the desktop source now adds F11 fullscreen Projector Live View, a latest-only 60 Hz GUI presenter with separate capture/encoded-preview/GUI-present/record FPS telemetry, explicit SER ARMED/final-path/Open-folder UX, a live site/time sky with Sun/Moon/planet ephemerides plus the existing star/DSO catalogue, Moon GOTO -> Lunar tracking and tracking-off Stellarium GOTO -> Sidereal tracking, a calibrated Image Lock closed loop for stable wired/native OAL mount backends using core-owned bounded nudges, and a dedicated Moon/planet autofocus metric using limb + surface detail with pre-sweep auto-metering and final micro-refinement. Automatic Image Lock remains intentionally blocked on `synscan-wifi`/`synscan-app` until that transport passes a separate STOP HIL gate. Frozen direct-MC geometry v9 is unchanged. All 82 current `tools/*check.py` static guards pass; focused guards also pass 43/43 high-rate and 21/21 visual/current-sky assertions. This environment has no Qt6 development kit, so no new native build is claimed; fresh Windows/MSVC build and physical HIL remain required.

> **2026-09-26 source delta:** Visual Observation/Projector, live local-sky solar-system overlay, wired/native Image Lock baseline, Moon/planet AF metric and SER-path UX are implemented and await Windows/HIL qualification. SynScan Wi-Fi closed-loop remains blocked by STOP safety.

> **2026-09-22 night-workflow HIL regression + source hardening (post-buildfix4, rebuild pending):** physical QHY5III462C basic capture/FITS/native Live View are HIL-positive, while three release-critical defects were reproduced. Star/Scene/Bahtinov AF reached near-focus but could stop short; star telemetry repeatedly hit the detector cap `stars=100` on a sparse high-gain field. The star detector is now local-background/MAD/SNR/HFR based, stellar AF uses median HFR, generic AF adds final micro-refinement/verification, and Scene AF final selection is less over-conservative. Direct SynScan/EQDrive Wi-Fi manual motion had a **safety FAIL** under UDP degradation: STOP could not be confirmed and one axis continued until a mount reboot. The source now serializes UDP transactions, drains stale replies, bounds manual/status latency and sends repeated out-of-band instant STOP datagrams to **both axes before any ACK/status wait**; synchronous full-state polling was removed from the press/release hot path. Plate solve correctly found only 0–3 usable matches in the sparse field, but adaptive exposure had been metering the robust-stretched solver image and wrongly reduced a dark exposure `1.5 -> 0.975 -> 0.63375 s`; feedback now uses raw-linear statistics and tracks processed-frame stars separately. Previous baseline static qualification was **94/94 PASS**; targeted guards for these changes plus direct-MC v9/parity, QHY Live and high-rate/Dual-Live pass. Fresh Windows compile and post-fix physical HIL are still required. **Geometry v9, `Axis1Sign=+1`, `Axis2Sign=-1`, Home/Park and serial/Wi-Fi polarity parity are unchanged.**

> **Finder delta 2026-09-21:** OpenCV/UVC Main Live View is physically confirmed. The post-fix finder check is now closed: Windows HIL places the brightest-region marker on the known dominant lamp at `x≈232,y≈24`. Scene-AF repeatability HIL can proceed using this corrected target acquisition.

> **2026-09-21:** v0.2.10.61-buildfix4 fresh Windows build and baseline Adaptive Desktop runtime/UI HIL are closed. Immediate P0 is no longer build plumbing: physical-device/WebRTC/QHY qualification, Wi-Fi manual-control robustness, Scene AF/auto-exposure, and end-to-end Scheduler/Astrometry/Planetary/Mosaic/Polar HIL. The multi-resolution/DPI desktop matrix remains UI hardening but does not reopen the old compile blocker.

# OpenAstroLink roadmap — immediate execution after v0.2.10.61

**Snapshot:** 2026-09-21  
**Master checklist:** `CURRENT_CHECKLIST.md`

The previous `fresh Windows build` blocker is closed. The exact current Windows x64/MSVC build now configures and links successfully with WebRTC enabled, WebRTC runtime staging active, ZWO EAF using the correct DLL import library, and Canon EDSDK locked to the AMD64 `EDSDK_64` runtime pair.

The immediate program is now **runtime/HIL qualification**, not another broad architecture rewrite.

## v0.2.10.61 adaptive-desktop acceptance

1. Fresh Windows configure/build of `.61`.
2. Verify 1366×768, 1600×900, 1920×1080 and 2560×1440 layouts.
3. Repeat representative checks at 100%, 125% and 150% Windows scaling.
4. Verify Navigation and Context hide/restore without shrinking or clipping the central workspace.
5. Verify Compact mode and Workspace-only mode, including `Ctrl+Shift+Space`.
6. Verify Log dock hide/show and restore.
7. Restart and require geometry, splitter positions, selected workspace/context and layout mode to persist.
8. Repeat in Normal, Night Vision and Strict Night Mode.

## v0.2.10.60 restricted-sky acceptance

1. Fresh Windows configure/build of `.60` functionality as part of the current `.61` tree.
2. Assisted Polar: 3–5 manual-recenter/plate-solve samples on real sky.
3. Apply reported physical Alt/Az correction and repeat; error should decrease.
4. Observable Sky: capture two corners and verify Sky Map overlay, including north-wrap if available.
5. Enable automated-GOTO rejection and verify an outside target is rejected before motion.
6. Verify manual joystick still moves outside the visibility region.
7. Scheduler: let a target leave the region during FITS/SER; active acquisition must finish before deferral.
8. Verify another due/visible target is selected, then deferred partial work can resume when visible again.

## v0.2.10.61-buildfix4 execution order


Qualification helpers expose the same gates through PowerShell (`scripts/qualify_windows_beta.ps1`), Windows CMD (`scripts/qualify_windows_beta.cmd`) and Linux shell (`scripts/qualify_linux_beta.sh` / `scripts/qualify_beta.py`). They capture gates 1–4 as JSON/CSV/SER evidence and do not replace the physical HIL requirement.

1. Runtime-regression the native plugin registry: `oal.canon` and `oal.zwo.eaf` must load with no Win32 error 193.
2. QHY high-rate HIL at short exposure: `Capture FPS=MAX`, `Preview=60`; record capture/record/preview FPS and drops.
3. 5–10 minute SER with `recordDropped=0`; verify AutoStakkert frame count against OAL telemetry/sidecar.
4. Preview 15/30/60/MAX while recording; GUI preview must not materially reduce recording throughput.
5. Confirm actual WebRTC DataChannel transport, then failure/fallback/reconnect behavior.
6. Run Main + Guide Dual Live with two physical cameras and per-role fallback.
7. Repeat 30–50 direct-Wi-Fi manual press/release/direction changes.
8. Repeat Scene AF and sparse-scene still auto-exposure HIL; then night HFR AF.
9. Scheduler DSO + ASTAP/recenter HIL.
10. Planetary SER/ROI executor HIL.
11. Mosaic 2×2 + footprint overlay HIL.
12. Polar Alignment real-sky HIL.
13. Discovery/hotplug regression.
14. Portable Windows package + clean-machine test.
15. Full supervised night qualification and deploy the **current** `site/` source to the already-live `openastro.link` DNS/HTTPS endpoint.

Do not reopen mount coordinate model v9 without new contradictory HIL evidence. Smart Telescope UX and broad unattended-observatory automation remain OAL 1.0 scope.

# OpenAstroLink roadmap — implementation status after v0.2.10.52

Legend: ✅ done; 🟡 partial/HIL pending; ⏳ not done.

- **Sky Map framing — ✅ implemented / HIL pending**: measured solved rectangle, predicted main/guide footprints, Scheduler-synchronized mosaic grid and optional Stellarium Remote Control export are in v0.2.10.53. Keep full planetarium/Smart Telescope presentation for 1.0.
## P0 — must be closed before OAL can be called a robust modern observatory protocol

### 1. Capabilities, identity and discovery — 🟡

Done: native registry, identity, per-device typed capability publication, native driver discovery.  
Remaining: freeze normative schemas/versioning across every device profile and compatibility adapter.

### 2. Asynchronous operations — 🟡

Done: operation manager, async slew, main/guide exposure, autofocus, progress/cancel/result.  
Remaining: migrate remaining long solve/session/polar/park-style workflows; durable operation recovery after node restart.

### 3. Idempotency and resource locking — 🟡

Done: lock manager, camera/focuser/mount locks, separate guide-camera lock, queueing.  
Remaining: `Idempotency-Key`, persistent replay-safe command records, complete cross-device lock graph (meridian flip, filter wheel, guider, roof, safety).

### 4. Security and safety interlocks — ⏳

Remaining: TLS, authentication, roles/scopes, audit log, observatory emergency stop, weather/roof/power policy engine and explicit safety priority over user workflows.

### 5. Separate science data plane — 🟡

Done: native driver frame publication, preview cache/endpoint, Canon original file path.  
Remaining: durable FITS/RAW/SER store, checksums, range/resumable download, shared memory/zero-copy local path, object storage, planetary ring buffer and drop accounting.

### 6. Reliable WebSocket events — ⏳

Existing channel is functional but not recovery-complete. Add stream ID, monotonic sequence, `lastSequence`, replay window and explicit snapshot fallback.

### 7. Unified error model — 🟡

Operation problems are structured. Complete HTTP API migration to RFC 9457 Problem Details and define a stable OAL error-code registry.

### 8. Conformance suite and simulators — 🟡

Simulator and many structural checks exist. Build the black-box public suite for driver/device/API/event/error/cancellation/reconnect/data-plane/safety conformance.

## P1 — after P0 core semantics stabilize
### Sky Map navigation — ✅ MVP

v0.2.10.51 introduced the offline left-side navigation map: bright stars/selected DSOs, horizon projection, pan/zoom/search, telescope/solved/FOV overlays and controller-backed mount actions. v0.2.10.52 adds arbitrary visible-sky point selection with the same Slew/Sync/Scheduler contract. Catalogue-object → Scheduler transfer is confirmed in the running GUI; free-point UI/HIL smoke remains. Full planetarium/Smart Telescope presentation remains later scope.


### Device profiles — ⏳

Filter wheel, rotator, dome/roof, weather/safety, power/switch, cover/calibrator, GPS/time.

### Solver adapters — 🟡

ASTAP path exists, HIL pending. Add production astrometry.net adapter; keep the own indexed blind solver as an independent research/implementation path.

### Durable mixed-mode scheduler — 🟡 supervised DSO executor / ⏳ durable + planetary

v0.2.10.46 implements the first `ObservationPlan`/`ObservationBlock` executor for DSO FITS/RAW: async slew, adaptive solve/recenter with tolerance and retry limit, autofocus, science capture, and per-N-frame recenter/autofocus. v0.2.10.47 adds planetary SER blocks, full-frame acquisition, hardware ROI tracking, ROI provenance and an optional calibrated slow mount recenter loop. Next stages are temperature-triggered/in-exposure focus compensation, plan constraints, durable checkpoints/restart resume, meridian flip, weather interruption/recovery and solve/recenter/reguide recovery.

### Guiding — 🟡

Guide camera role and pulse-guide primitives exist. Add calibration, centroid loop, RMS telemetry, dither/settle, backlash handling, star-loss recovery and post-flip recovery.

### Bahtinov solver — ⏳

Implement geometric diffraction-spike solver rather than relying only on high-frequency focus metrics.

### Sandboxed driver host and SDKs — ⏳

Implement out-of-process driver host/crash isolation. Stabilize public C++ SDK first; add Python and Rust SDK bindings after the ABI/protocol is frozen enough.

## Immediate engineering sequence

1. Fresh build of the current high-rate branch.
2. High-rate main-camera + SER zero-drop HIL.
3. Dual Live main+guide HIL.
4. Repeat direct-Wi-Fi manual-slew HIL.
5. Repeat scene autofocus and still auto-exposure HIL; then night star/HFR AF.
6. Scheduler HIL.
7. Mosaic HIL.
8. Polar Alignment HIL.
9. Full supervised night qualification.
10. Continue production guiding, durable session/data-plane and remaining P0 hardening after the Beta workflow gates.
11. Keep Smart Telescope UX in the OAL 1.0 track.

## Release gates

**Supervised first-light:** clean build + device HIL + ASTAP + autofocus.  
**Full intended imaging workflow:** add closed-loop GOTO, polar alignment, durable DSO storage and planetary SER.  
**Autonomous observatory:** add production guiding, durable scheduler, safety policy and recovery.  
**Public OAL protocol/driver ecosystem:** close all P0 protocol items and conformance suite.

## OAL 1.0 autonomous-observatory target

Specified/planned but not yet complete: TLS/auth/roles/audit, idempotency, durable operations, replayable events, safety/weather/roof/power interlocks, emergency stop, production guiding, durable mixed DSO/planetary scheduler, automatic meridian flip recovery, durable science data/provenance, driver isolation and public conformance. These are explicit 1.0 roadmap items rather than claims about the current beta implementation.

## Immediate Windows gate after buildfix8
Before the high-rate/QHY WebRTC throughput sequence, clear the two native vendor plugin loader failures: run the AMD64 runtime repair/diagnostic, require Canon EDSDK and ZWO EAF to load without `ERROR_BAD_EXE_FORMAT`, then continue with camera-max/Preview-60 and zero-record-drop SER HIL.

## Desktop night UI and OAL 1.0 mobile GUI

- **v0.2.10.59 / Beta:** Qt Widgets Normal + Night Vision + Strict Night Mode; optional monochrome/raw black→red display palette; complete Windows/UI HIL.
- **OAL 1.0:** keep the Widgets expert desktop client and mature the separate mobile/touch frontend. A v0.1 source scaffold now exists: Android Qt 6.10 + Sailfish Qt 5.6-compatible, sharing one OAL HTTP/events/OALV client. Android WebRTC, Sky Map, target workflows, Night/Strict Night and device HIL remain. Hardware ownership stays in the OAL Node.

### OpenCV/UVC compatibility hardening

- Source hardening: readable-frame connect validation, Windows MSMF -> DirectShow -> auto fallback, idempotent reconnect/replacement diagnostics, and Main/Guide same-index guard — implemented; **93/93 static PASS**.
- Remaining gate: fresh Windows build and integrated-webcam HIL (connect, Live View, restart persistence, true-colour path).

- Canon EOS EVF Live View: source implementation complete; next gate is EOS 550D sustained HIL (FPS, 20–30 min thermal/power stability, stop/restart, USB loss/reconnect).
- Sky Map orientation: observer sky-view is now default; retain map-view as an operator preference.

### P0 Canon EVF compatibility follow-up
- Source hardening complete for EOS 550D TFT+PC EVF startup verification and interruptible Stop.
- Remaining gate: 10x Start/Stop, 20–30 min sustained EVF, still-capture-after-stop, USB reconnect on physical EOS 550D.
