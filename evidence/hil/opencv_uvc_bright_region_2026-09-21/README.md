# Windows OpenCV/UVC Main Live View + bright-region regression evidence — 2026-09-21

## Confirmed from the supplied runtime screenshot

- Integrated Windows camera is connected through the `opencv` compatibility backend as the Main camera.
- Main Live View is visibly delivering a real room image in OpenAstroSuite.
- The earlier apparent backend-combo fallback was operational: the previous simulated camera had not been disconnected before selecting OpenCV.
- Therefore basic OpenCV/UVC Main-camera connect + Live View is **HIL-positive** on this host.

## Defect exposed by the same run

`Highlight brightest region` reported approximately `x=4, y=4` even though the dominant bright lamp is well inside the frame. The detector had declared the running tile maximum together with an unsigned counter:

```cpp
quint64 count=0,best=-1;
```

`best=-1` therefore became `UINT64_MAX`; no tile mean could exceed it, leaving the default first-block coordinates. At 320x240/bin2 the first 8x8 block centre is exactly `(4,4)`.

## Source fix

- Bright-region detection moved to `src/algorithms/bright_region_detector.{h,cpp}`.
- The tile maximum is `double bestMean=-1.0`.
- Coordinates are mapped back to the original frame after bounded internal downscale.
- Nearly uniform frames are rejected instead of inventing a target.
- `tests/bright_region_smoke.cpp` explicitly rejects the historical `(4,4)` result and tests large-frame coordinate mapping.
- `tools/bright_region_detector_check.py` adds a static regression guard.

Current source/static matrix after the fix: **94/94 PASS**. A fresh Windows rebuild and post-fix visual HIL of the marker/coordinates are still required before this detector fix is marked HIL-qualified.
