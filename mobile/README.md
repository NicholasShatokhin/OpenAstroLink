# OpenAstroLink mobile clients — v0.1 scaffold

OpenAstroLink mobile applications are **remote thin clients**. Hardware drivers,
resource locking, solving, autofocus, guiding, scheduler logic and safety policy
remain on `openastrolink-node`.

Two platform shells intentionally use different Qt generations:

- `android/` — Qt **6.10 target**, Qt Quick Controls, APK/AAB.
- `sailfish/` — Qt **5.6 compatibility target**, Sailfish Silica, RPM.
- `shared/` — Qt 5.6-compatible C++ OAL HTTP/WebSocket client and Live View item.

## v0.1 implemented vertical slice

- Connect to an OAL node by HTTP URL.
- Read node identity and live `/api/v1/state`.
- Subscribe to `/events` and `/video` WebSockets.
- Decode OALV v1 JPEG preview packets without OpenCV.
- Dashboard for Main/Guide camera, mount and focuser state.
- Main-camera Live View with Capture/Preview/Display/Record FPS telemetry.
- Start/stop Live View and optional SER recording; show the finalized server-side SER path.
- Mount emergency STOP, manual Axis 1/Axis 2 press/release control, Sidereal/Lunar tracking and park API.
- Relative focuser movement and HALT.

The first mobile transport deliberately uses the existing binary `/video`
WebSocket fallback on **both** platforms. Android WebRTC/DataChannel is the next
transport milestone; the public `MobileOalClient`/QML contract does not need to
change when it is added.

## Android

Required environment for the helper scripts:

- `OAL_QT_ANDROID_ROOT` — Qt 6 Android `arm64_v8a` kit root.
- `OAL_QT_HOST_PATH` — matching desktop Qt host-tools root when required by the Qt kit.
- Android SDK/NDK/JDK configured as required by that Qt installation.

PowerShell:

```powershell
.\scripts\build_mobile_android.ps1
```

CMD:

```bat
scripts\build_mobile_android.cmd
```

Linux shell:

```bash
./scripts/build_mobile_android.sh
```

Pass `aab` instead of the default `apk` when an Android App Bundle is required.
The Android manifest enables `INTERNET` and local-LAN cleartext HTTP because the
current OAL node baseline is HTTP/WS. Production TLS/auth remains a node/API P0.

## Sailfish OS

Install and configure the Sailfish SDK first. With a default target already
selected:

```powershell
.\scripts\build_mobile_sailfish.ps1
```

```bat
scripts\build_mobile_sailfish.cmd
```

```bash
./scripts/build_mobile_sailfish.sh
```

An optional target name may be passed as the first argument. The project is a
normal `sailfishapp` qmake project with RPM metadata under `mobile/sailfish/rpm/`.

## Qualification boundary

This commit is a **source scaffold**, not a mobile HIL qualification. CI/static
checks verify platform separation, Qt 5.6 compatibility constraints in shared
code, required node endpoints, packaging files and build wrappers. APK/RPM
compilation and device/emulator HIL require the corresponding external SDKs.
