# OpenAstroLink / OpenAstroSuite — handoff у новий чат

**Authoritative snapshot:** v0.2.10.61-buildfix4, 2026-09-21.  
**Qualification:** fresh Windows x64 build PASS; Adaptive Desktop baseline UI HIL PASS; static 91/91 PASS.

Повний оперативний prompt лежить у root `NEW_CHAT_PROMPT_UA.md`. Поточні факти:

- Post-buildfix4 source містить `scripts/qualify_windows_beta.ps1` і фінальну telemetry штатно скасованого Live View для відтворюваних Beta gates 1–4; static matrix — 91/91 PASS, але цей source delta ще не Windows-build/HIL-qualified.
- Adaptive Desktop `Navigation | Workspace | Context` реально запускається і вміщується у наданий viewport класу 1920×1080; довгі Context pages мають внутрішній scroll.
- v0.2.10.60 Assisted Polar Alignment та Observable Sky входять у current successful Windows build, але real-sky/mount HIL ще pending.
- Night Vision/Strict Night baseline HIL-positive.
- WebRTC/high-rate/Dual-Live implementation/build-qualified, physical HIL pending.
- Mount geometry v9 (`Axis1Sign=+1`, `Axis2Sign=-1`) frozen/HIL-qualified.

## Обов'язковий порядок читання

1. `CURRENT_STATUS_UA.md`
2. `START_HERE_UA.md`
3. `docs/uk/CURRENT_CHECKLIST.md`
4. `docs/uk/RELEASE_0.2.10.61.md`
5. `docs/uk/ADAPTIVE_DESKTOP_LAYOUT.md`
6. `docs/uk/ASSISTED_POLAR_ALIGNMENT.md`
7. `docs/uk/OBSERVABLE_SKY_REGION.md`
8. `docs/uk/MOUNT_GEOMETRY.md`
9. `docs/uk/HIGH_RATE_STREAMING.md`
10. `docs/uk/WEBRTC_STREAMING.md`
11. `docs/uk/VALIDATION.md`
12. `docs/uk/ROADMAP_P0_P1_IMPLEMENTATION.md`
13. `PROJECT_MANIFEST_UA.md`

## Не відкривати вирішене заново

Не змінювати mount geometry v9, signs, Home/Park semantics або serial/Wi-Fi parity без нових суперечливих HIL-доказів. Observable Sky — visibility/scheduler constraint, не mechanical safety. Manual joystick не повинен блокуватися visibility region.

## Поточний Beta path

Canon/ZWO EAF runtime registry → QHY high-rate/zero-drop SER → WebRTC + Dual Live → Wi-Fi manual slew → Scene AF + still auto-exposure → Scheduler/ASTAP → Planetary → Mosaic → Polar/Assisted Polar/Observable Sky → hotplug → portable Windows package → full supervised night.
