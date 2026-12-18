# Canon EOS 550D EVF HIL observation — 2026-10-06

Status: **defect reproduced; source hardening prepared; post-fix HIL pending**.

Observed on Windows with `oal.canon` / Canon EOS 550D:

- Canon discovery and EDSDK session connect succeeded.
- Pressing OAL **Start Live View** entered an apparent camera capture/live-view transition, but no usable EVF stream reached OAL until the camera's physical movie/live-view control was activated manually.
- Once the physical camera mode was activated, OAL received a healthy EVF stream (GUI telemetry in the supplied screenshot showed about 17.9 FPS).
- After that, OAL could not reliably stop Live View and the physical camera control could not exit the mode.

Root causes/hardening in this source delta:

1. Older EOS compatibility: OAL now keeps **TFT + PC** as EVF outputs during remote Live View instead of forcing PC-only output. This avoids the PC-only EDSDK camera-UI lock behavior and mirrors the state that made the 550D stream successfully during HIL.
2. Startup is no longer considered successful merely because `EdsSetPropertyData(Evf_OutputDevice)` returned OK. OAL probes `EdsDownloadEvfImage()` for up to 5 s and only then reports Live View ready.
3. OAL preserves and restores both prior `Evf_OutputDevice` and prior `Evf_Mode`.
4. `camera.liveStop` now raises `liveStopRequested` **before** waiting for the EDSDK operation mutex, so an EVF frame wait can be interrupted instead of starving Stop.
5. Disconnect/cleanup uses the same EVF-state restoration path.

No movie recording is started by OAL and no repeated shutter captures are used for Live View.

Post-fix HIL acceptance:

1. Start with EOS 550D connected in an ordinary still-photo mode with Live View shooting enabled in camera settings.
2. Press OAL Start Live View without touching the camera's movie/live-view control.
3. Expect `Canon EDSDK EVF Live View ready: output=TFT|PC ... startup frame verified` and moving frames in the GUI.
4. Press Stop Live View. It must stop within a bounded time and physical camera controls must work immediately afterward.
5. Repeat Start/Stop 10 times.
6. Run 20–30 min Live View, then Stop, take a normal still exposure, and verify no EDSDK/USB transport wedge.
7. Power-cycle or unplug/replug once and verify discovery/reconnect.
