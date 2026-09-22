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
