# Post-buildfix4 qualification-tooling static validation — 2026-09-21

Scope: source delta after the qualified `v0.2.10.61-buildfix4` Windows/UI checkpoint.

Changes under validation:

- final frame/FPS/drop/SER-path telemetry is preserved when Live View is stopped normally and the operation transitions to `cancelled`;
- `scripts/qualify_windows_beta.ps1` automates Canon/ZWO EAF registry checks, QHY high-rate SER capture, exact telemetry/header/sidecar frame-count comparison, and Preview 15/30/60/MAX throughput comparison;
- EN canonical documentation and UA mirrors describe the new qualification path.

Results:

- repository-root static matrix: **91/91 PASS**;
- high-rate / Dual Live source guard (part of the matrix): **43/43 PASS**;
- PowerShell ambiguous-interpolation guard: **PASS**, including the new runner;
- clean log: `post_hil_tooling_final_91.log`.

Qualification boundary: this evidence is source/static only. No new Windows compilation, physical Canon/ZWO EAF runtime loader result, QHY capture/SER result, WebRTC transport result, or other physical HIL result is claimed here. The last binary/HIL-qualified checkpoint remains `v0.2.10.61-buildfix4`.
