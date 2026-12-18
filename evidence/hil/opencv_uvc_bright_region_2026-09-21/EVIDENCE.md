# OpenCV/UVC bright-region HIL — 2026-09-21

## Result

**PASS** for the tested Windows integrated webcam path.

- Main Live View is produced by the physical OpenCV/UVC camera.
- `Highlight brightest region` places the finder marker on the dominant ceiling lamp.
- Reported target coordinates are approximately `x=232, y=24` in the original preview frame, with a meaningful offset from frame centre.
- The historical deterministic `(4,4)` result is absent after the `double bestMean=-1.0` detector fix.
- Current source/static regression remains **94/94 PASS**.

## Boundary

This evidence closes the post-fix bright-region visual HIL gate and confirms basic integrated-webcam Main Live View. It does not yet close camera reconnect/hotplug, simultaneous two-physical-camera Dual Live, high-rate QHY throughput, or WebRTC transport gates. Frozen direct-MC mount geometry v9 is unchanged.

## Evidence

- `postfix_bright_region_pass.png` — supplied Windows runtime screenshot.
