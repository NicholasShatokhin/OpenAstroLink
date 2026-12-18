# 2026-09-22 supervised night workflow HIL — findings and source hardening

This evidence bundle contains the supplied OpenAstroSuite GUI log, node log and seven screenshots from the real QHY5III462C + Gemini focuser + direct SynScan/EQDrive Wi-Fi mount session.

## Observed

- **QHY basic capture + native Live View: PASS.** The physical QHY5III462C was discovered, connected, produced native Live View, FITS captures and adaptive-solve frames. This is not yet the separate MAX-FPS / 5–10 minute zero-drop SER qualification.
- **Autofocus: PARTIAL / quality regression.** Star, Scene and Bahtinov modes reach the neighbourhood of focus but may stop short of the visually best point. Star-mode telemetry repeatedly saturated at `stars=100`, showing that high-gain noise was reaching the detector cap rather than representing 100 real stars. Scene AF also rejected a small but repeatable improvement because its final acceptance margin was too conservative.
- **Direct Wi-Fi manual motion: SAFETY FAIL.** After UDP degradation, status/manual requests timed out and an axis continued rotating. STOP confirmation also timed out and the mount required a power cycle. Geometry v9/polarity is not implicated and remains frozen.
- **Plate solve: FAIL on the tested sparse field.** Direct solves obtained only 0–3 matches; adaptive solve correctly reported fewer than four image stars. However the adaptive exposure controller used statistics from the robust-stretched solver image, making a dark raw frame look very bright and incorrectly reducing exposure `1.5 -> 0.975 -> 0.63375 s`.

## Source hardening after this HIL

1. Star detection now uses local background subtraction plus robust MAD noise, peak/flux SNR, morphology and HFR gates. Stellar AF scores median HFR rather than brightness-dependent `flux/HFR^2`.
2. Generic AF treats coarse samples only as a bracket, performs a denser fine sweep, adds a ~1/4-fine-step micro-refinement and verifies the final exact position. Scene AF keeps conservative direction/bracketing logic but uses a tighter repeatability-aware final selection margin.
3. Adaptive plate-solve exposure feedback is now measured on the **linear raw capture**. `solverDetectedStars` is tracked separately from raw detected stars; stretch/equalisation can no longer drive exposure downward.
4. Direct SynScan/EQDrive Wi-Fi traffic is serialized. After a timeout, stale datagrams are quiet-drained. Manual command timeouts are bounded aggressively.
5. Manual release and Abort now transmit repeated **out-of-band instant STOP datagrams to both axes before any ACK/status wait**. The manual press/release hot path no longer performs a synchronous full-state mount poll that could delay the next STOP request.

## Qualification boundary after source change

- Previous source baseline: 94/94 static scripts PASS.
- Current hardening: targeted autofocus, adaptive-solve, direct-MC v9/parity, QHY Live, high-rate/Dual-Live and Wi-Fi emergency-stop guards PASS.
- Fresh Windows compile and post-fix physical HIL remain required before these source changes are promoted to a new qualified build checkpoint.
- Direct-MC coordinate model v9, `Axis1Sign=+1`, `Axis2Sign=-1`, Home/Park convention and serial/Wi-Fi polarity parity were not changed.
