# Mobile clients — Android Qt 6 / Sailfish Qt 5

Status: **v0.1 source scaffold, build/HIL pending**.

OpenAstroLink mobile is a remote-operator surface over the existing OAL node.
There is no mobile hardware-driver fork. `openastrolink-node` remains the single
owner of observatory devices, resource locking and long-running operations.

## Platform split

| Layer | Android | Sailfish OS |
|---|---|---|
| UI/runtime | Qt 6.10 + Qt Quick Controls | Qt 5.6-compatible + Sailfish Silica |
| Package | APK/AAB | RPM |
| Shared client | `mobile/shared/` | `mobile/shared/` |
| Initial video | OALV v1 `/video` WebSocket | OALV v1 `/video` WebSocket |
| Planned fast transport | WebRTC DataChannel | evaluate after binary-stream HIL |

The shared layer intentionally avoids Qt 6-only APIs. This prevents the Sailfish
baseline from constraining Android UI/graphics while preserving one protocol and
state implementation.

## v0.1 screens

1. **Connect** — node URL, node identity and connection status.
2. **Observatory** — device health, mount STOP/manual/tracking, focuser controls.
3. **Live View** — OALV preview, capture/preview/display/record FPS, optional SER.

See `mobile/README.md` for build commands and the qualification boundary.
