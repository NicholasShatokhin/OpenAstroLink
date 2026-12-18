> **Canon EOS 550D EVF repeated-restart HIL (2026-10-06; post-fix retest pending):** physical EVF/JPEG Live View is confirmed working and the first Start/Stop cycles succeeded, but a later restart wedged: the GUI observed repeated HTTP timeouts and the body remained in Live View until power-cycle. Source analysis found that `camera.liveStop` could be blocked behind the normal per-device loader lane held by `camera.liveFrame`, and that transient `DEVICE_BUSY`/`OBJECT_NOTREADY` during EVF restore could discard the saved pre-Live-View state. The source now gives Canon `camera.liveStop` a lock-bypassing phase-1 path, requests it immediately from operation cancellation, uses a timed camera operation mutex, performs retry+readback verification for `Evf_OutputDevice`/`Evf_Mode`, preserves stale cleanup state on failure, refuses a new Live View until stale state is cleaned, and lets an in-flight frame finish cleanup after observing the stop flag. This is **source-qualified only**; require 10 consecutive Start/Stop cycles, then 20–30 min EVF + Stop + still capture + USB reconnect before Canon EVF is release-qualified.

# OpenAstroLink v0.2.10.61-buildfix4 — handoff — 2026-09-21

This repository is the authoritative continuation point. It is the user's current source tree with documentation synchronized after the successful Windows build and Adaptive Desktop runtime/UI screenshots.

Current qualification:
- fresh Windows x64 build: **PASS** (Qt 6.10, Visual Studio 2026/MSVC 19.51);
- static regression: **91/91 PASS**;
- Adaptive Desktop on the supplied 1920×1080-class viewport: **UI HIL PASS**;
- Night Vision/Strict Night baseline: **HIL-positive**;
- Assisted Polar Alignment + Observable Sky: **built/static-qualified, real-sky HIL pending**;
- physical QHY/WebRTC/Dual-Live/AF/Scheduler workflow qualification: pending.

Read `CURRENT_STATUS.md`, `START_HERE.md`, `docs/CURRENT_CHECKLIST.md` and `docs/NEW_CHAT_HANDOFF.md` first. Evidence for the latest GUI run is in `evidence/hil/adaptive_desktop_2026-09-21/`.

Mount geometry v9 is frozen/HIL-qualified. Native drivers remain default; INDI remains opt-in. Do not reconstruct code from old chat snippets when this repository contains a newer file.
