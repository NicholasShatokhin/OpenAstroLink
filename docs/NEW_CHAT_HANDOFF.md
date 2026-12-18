> **Canon EOS 550D EVF repeated-restart HIL (2026-10-06; post-fix retest pending):** physical EVF/JPEG Live View is confirmed working and the first Start/Stop cycles succeeded, but a later restart wedged: the GUI observed repeated HTTP timeouts and the body remained in Live View until power-cycle. Source analysis found that `camera.liveStop` could be blocked behind the normal per-device loader lane held by `camera.liveFrame`, and that transient `DEVICE_BUSY`/`OBJECT_NOTREADY` during EVF restore could discard the saved pre-Live-View state. The source now gives Canon `camera.liveStop` a lock-bypassing phase-1 path, requests it immediately from operation cancellation, uses a timed camera operation mutex, performs retry+readback verification for `Evf_OutputDevice`/`Evf_Mode`, preserves stale cleanup state on failure, refuses a new Live View until stale state is cleaned, and lets an in-flight frame finish cleanup after observing the stop flag. This is **source-qualified only**; require 10 consecutive Start/Stop cycles, then 20–30 min EVF + Stop + still capture + USB reconnect before Canon EVF is release-qualified.

> **Visual observation / current-sky source delta (2026-09-26; post-build HIL pending):** the desktop source now adds F11 fullscreen Projector Live View, a latest-only 60 Hz GUI presenter with separate capture/encoded-preview/GUI-present/record FPS telemetry, explicit SER ARMED/final-path/Open-folder UX, a live site/time sky with Sun/Moon/planet ephemerides plus the existing star/DSO catalogue, Moon GOTO -> Lunar tracking and tracking-off Stellarium GOTO -> Sidereal tracking, a calibrated Image Lock closed loop for stable wired/native OAL mount backends using core-owned bounded nudges, and a dedicated Moon/planet autofocus metric using limb + surface detail with pre-sweep auto-metering and final micro-refinement. Automatic Image Lock remains intentionally blocked on `synscan-wifi`/`synscan-app` until that transport passes a separate STOP HIL gate. Frozen direct-MC geometry v9 is unchanged. All 82 current `tools/*check.py` static guards pass; focused guards also pass 43/43 high-rate and 21/21 visual/current-sky assertions. This environment has no Qt6 development kit, so no new native build is claimed; fresh Windows/MSVC build and physical HIL remain required.

> **2026-09-26 latest source delta:** see `VISUAL_OBSERVATION_IMAGE_LOCK.md`. Projector Live View/current sky/wired Image Lock/Moon AF/SER UX are source/static-ready, Windows/HIL pending. Do not enable Image Lock on SynScan Wi-Fi until STOP safety passes physical qualification.

> **2026-09-22 night-workflow HIL regression + source hardening (post-buildfix4, rebuild pending):** physical QHY5III462C basic capture/FITS/native Live View are HIL-positive, while three release-critical defects were reproduced. Star/Scene/Bahtinov AF reached near-focus but could stop short; star telemetry repeatedly hit the detector cap `stars=100` on a sparse high-gain field. The star detector is now local-background/MAD/SNR/HFR based, stellar AF uses median HFR, generic AF adds final micro-refinement/verification, and Scene AF final selection is less over-conservative. Direct SynScan/EQDrive Wi-Fi manual motion had a **safety FAIL** under UDP degradation: STOP could not be confirmed and one axis continued until a mount reboot. The source now serializes UDP transactions, drains stale replies, bounds manual/status latency and sends repeated out-of-band instant STOP datagrams to **both axes before any ACK/status wait**; synchronous full-state polling was removed from the press/release hot path. Plate solve correctly found only 0–3 usable matches in the sparse field, but adaptive exposure had been metering the robust-stretched solver image and wrongly reduced a dark exposure `1.5 -> 0.975 -> 0.63375 s`; feedback now uses raw-linear statistics and tracks processed-frame stars separately. Previous baseline static qualification was **94/94 PASS**; targeted guards for these changes plus direct-MC v9/parity, QHY Live and high-rate/Dual-Live pass. Fresh Windows compile and post-fix physical HIL are still required. **Geometry v9, `Axis1Sign=+1`, `Axis2Sign=-1`, Home/Park and serial/Wi-Fi polarity parity are unchanged.**

> **Latest source delta (2026-09-21):** integrated OpenCV/UVC Main Live View is HIL-positive; deterministic brightest-region `(4,4)` bug fixed in source. Current static matrix **94/94 PASS**; post-fix Windows visual HIL is **PASS**, with the bright-region marker on the dominant lamp at `x≈232,y≈24`.

# OpenAstroLink / OpenAstroSuite — new-chat handoff

**Authoritative snapshot:** v0.2.10.61-buildfix4, 2026-09-21.  
**Qualification:** fresh Windows x64 build PASS; Adaptive Desktop baseline UI HIL PASS; current source static 94/94 PASS.

The full operational prompt is in root `NEW_CHAT_PROMPT.md`. Current facts:

- Post-buildfix4 source exposes reproducible Beta gates 1–4 through PowerShell, Windows CMD and Linux shell (`qualify_windows_beta.ps1`, `.cmd`, `qualify_linux_beta.sh` / `qualify_beta.py`) plus final cancelled-Live-View telemetry; current static matrix is 94/94 PASS; the qualification tooling itself remains source/static-only.
- Adaptive Desktop `Navigation | Workspace | Context` launches and fits the supplied 1920×1080-class viewport; long Context pages scroll internally.
- v0.2.10.60 Assisted Polar Alignment and Observable Sky are included in the current successful Windows build, but real-sky/mount HIL is still pending.
- Night Vision/Strict Night baseline is HIL-positive.
- WebRTC/high-rate/Dual-Live implementation/build is qualified; physical HIL is pending.
- Mount geometry v9 (`Axis1Sign=+1`, `Axis2Sign=-1`) is frozen/HIL-qualified.

## Mandatory read order

1. `CURRENT_STATUS.md`
2. `START_HERE.md`
3. `docs/CURRENT_CHECKLIST.md`
4. `docs/RELEASE_0.2.10.61.md`
5. `docs/ADAPTIVE_DESKTOP_LAYOUT.md`
6. `docs/ASSISTED_POLAR_ALIGNMENT.md`
7. `docs/OBSERVABLE_SKY_REGION.md`
8. `docs/MOUNT_GEOMETRY.md`
9. `docs/HIGH_RATE_STREAMING.md`
10. `docs/WEBRTC_STREAMING.md`
11. `docs/VALIDATION.md`
12. `docs/ROADMAP_P0_P1_IMPLEMENTATION.md`
13. `PROJECT_MANIFEST.md`

## Do not reopen solved history

Do not change mount geometry v9, signs, Home/Park semantics or serial/Wi-Fi parity without new contradictory HIL evidence. Observable Sky is a visibility/scheduler constraint, not mechanical safety. Manual joystick motion must remain available outside the visibility region.

## Current Beta path

Canon/ZWO EAF runtime registry → QHY high-rate/zero-drop SER → WebRTC + Dual Live → Wi-Fi manual slew → Scene AF + still auto-exposure → Scheduler/ASTAP → Planetary → Mosaic → Polar/Assisted Polar/Observable Sky → hotplug → portable Windows package → full supervised night.

### 2026-10-06 source delta
Canon EDSDK EVF Live View is implemented and no longer hard-rejected by the core. It streams EVF JPEG frames to the native OAL Live View interface and restores the prior EVF output on stop. Physical EOS 550D HIL is pending. Sky Map defaults to Stellarium-style observer orientation (east left, west right) with a persisted toggle.

## 2026-10-06 Canon EOS 550D EVF HIL defect / current source delta
Physical HIL showed that the first Canon EVF implementation streamed only after manual camera live/movie activation and then could become difficult to stop. Current source hardens this with TFT+PC EVF output, startup-frame verification, preserved/restored EVF output+mode, and a preemptive live-stop flag that interrupts frame retry before taking the driver operation mutex. Post-fix Windows HIL is pending; do not mark Canon EVF qualified yet.
