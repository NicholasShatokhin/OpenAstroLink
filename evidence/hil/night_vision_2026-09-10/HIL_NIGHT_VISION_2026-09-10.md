# Night Vision HIL — 2026-09-10

## Environment

- OpenAstroSuite v0.2.10.59 Night Vision checkpoint.
- Windows desktop Qt Widgets GUI.
- Simulated star camera used for the displayed monochrome Live View evidence.

## Confirmed

- Night Vision and Strict Night Mode switch and render correctly.
- Strict Night Mode maps custom graphics/overlays visible in the UI to red-only.
- Optional black→red monochrome Live View palette works.
- The capture/solve image remains in its original grayscale palette while the surrounding Strict UI and histogram are red-only. This is the intended display-only boundary: night rendering does not globally recolour image/science pixels.

## Still pending

- Saved Strict mode survives restart and colours the startup/core chooser before it appears.
- A true-colour UVC stream remains colour when black→red preview is enabled.
- RAW/Bayer acceptance: Debayer OFF + black→red transforms display only; Debayer ON suppresses the transform.
- Byte/data-path confirmation that FITS/RAW/SER and OALV/WebRTC payloads are unaffected, where practical.

## Evidence

- `strict_night_live_black_red.png` — Strict UI plus black→red monochrome Live View.
- `strict_night_capture_solve_grayscale.png` — Strict red-only UI/histogram while the capture/solve image remains grayscale.
