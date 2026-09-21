# OpenAstroLink / OpenAstroSuite — new-chat handoff

**Authoritative snapshot:** v0.2.10.61-buildfix4, 2026-09-21.  
**Qualification:** fresh Windows x64 build PASS; Adaptive Desktop baseline UI HIL PASS; static 91/91 PASS.

The full operational prompt is in root `NEW_CHAT_PROMPT.md`. Current facts:

- Post-buildfix4 source adds `scripts/qualify_windows_beta.ps1` plus final cancelled-Live-View telemetry for reproducible Beta gates 1–4; static matrix is 91/91 PASS, but this source delta is not yet Windows-build/HIL-qualified.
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
