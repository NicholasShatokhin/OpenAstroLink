# Visual observation, current sky, Image Lock and Moon autofocus

**Source checkpoint:** 2026-09-26, v0.2.10.61-buildfix4 post-HIL hardening.  
**Qualification:** source/static PASS; fresh Windows build and physical HIL pending.

## Fullscreen visual observation

OpenAstroSuite now exposes an F11 **Projector** mode from Live / Finder. The selected display is filled by the latest main-camera preview and an optional compact HUD. This is intended for outreach/visual observation (for example showing the Moon on a projector) without exposing the engineering controls.

The GUI presenter is latest-only. Incoming high-rate preview frames replace a pending frame instead of queuing every frame on the Qt event loop. Main Live View is rendered through the dedicated high-rate `videoFrameCaptured` path only; science/still frames keep the normal `frameCaptured` path. The Live / Finder panel reports capture FPS, encoded-preview FPS, GUI-present FPS, record FPS, preview drops and transport so acquisition, transport and display bottlenecks can be separated.

## Current-sky map

Sky Map is now explicitly time/site aware. It recomputes the visible horizon from the configured observing site and current UTC and adds low-precision offline ephemerides for the Sun, Moon, Mercury, Venus, Mars, Jupiter, Saturn, Uranus and Neptune to the existing star/DSO catalogue. No Internet connection is required.

A Moon GOTO launched from OAL Sky Map automatically selects **Lunar** tracking. A Stellarium GOTO cannot identify the object/rate from the legacy telescope protocol, so if tracking was off OAL enables Sidereal tracking; for the Moon the operator should select Lunar tracking explicitly or launch the Moon GOTO from OAL Sky Map. One-click Sun GOTO remains blocked outside a dedicated solar-safety workflow.

## Image Lock

Image Lock is a visual drift-correction loop for a bright extended/compact target. It deliberately calibrates the image-to-mount response rather than assuming camera rotation or mount-axis signs:

1. Start Main Live View on a stable target.
2. Use **Calibrate image→mount directions** with a stable wired/native OAL mount backend.
3. OAL applies bounded positive/negative axis nudges and measures image `dx/dy` for each mount axis.
4. The resulting 2×2 response matrix is inverted to translate later image drift into short corrective nudges.
5. Enabling Auto-correct keeps the calibrated image location inside the configured pixel threshold.

Timed nudges are node/core owned: the start command contains a duration and the core schedules the STOP, so a transient GUI disconnect does not intentionally leave an unbounded correction running. `synscan-wifi` and `synscan-app` are blocked from automatic Image Lock until the network STOP path passes its own physical safety qualification. The frozen direct-MC geometry v9 is not modified by Image Lock calibration.

## Moon / planet autofocus

Planet autofocus no longer treats the Moon like a star field. The dedicated metric:

- auto-meters exposure before the sweep and then keeps it fixed;
- finds the dominant Moon/planet ROI without per-frame min/max normalization;
- scores limb gradient plus surface/crater texture;
- rejects excessively dark/clipped frames;
- inherits the coarse → fine → micro-refinement → final verification sequence.

Bahtinov remains a separate mode. A future dedicated diffraction-spike offset solver may replace the current generic Bahtinov sharpness score if physical HIL shows a residual systematic offset.

## SER visibility

When SER is enabled, Live / Finder shows **ARMED / writing on node** while recording. After Stop it displays the exact final `.ser` path returned by the node and enables **Open SER folder** for local paths. The raw SER path remains upstream of droppable preview work.

## Required HIL

Before promotion, run a fresh Windows/MSVC build and verify: projector/F11 on the second display; QHY capture/encoded/display FPS with camera-max capture and Preview 60; a 5–10 minute SER with zero record drops and exact header/sidecar count; Moon/planet AF repeatability from both sides of focus; current Moon position against Stellarium; Moon GOTO + Lunar tracking; and Image Lock calibration/recovery on the stable wired/native OAL mount. Wi-Fi Image Lock remains out of scope until STOP HIL passes.

## Sky-map orientation

The default all-sky horizon projection is the observer-looking-up convention used by Stellarium: north at the top, south at the bottom, east on the left and west on the right. A persistent GUI toggle restores terrestrial-map orientation (east right / west left) when desired. Projection and inverse click-to-sky conversion change together, so GOTO coordinates are unaffected.
