# SynScan network transports

> Current synchronized snapshot: **v0.2.10.61-buildfix4 (2026-09-21)**. Fresh Windows x64 build and baseline Adaptive Desktop UI HIL are positive; physical-device/restricted-sky workflow HIL remains pending where noted. See `STATUS.md`, `CURRENT_CHECKLIST.md` and `RELEASE_0.2.10.61.md`.



> **Current development checkpoint:** v0.2.10.61-buildfix4. Direct SynScan/EQDrive Wi-Fi and serial EQDrive retain the HIL-qualified v9 Core geometry; do not change polarity/geometry without new HIL evidence.

OpenAstroLink deliberately exposes two different network backends because the
Sky-Watcher Wi-Fi adapter and the SynScan App/Pro application are different
protocol endpoints.

## Direct mount Wi-Fi — `synscan-wifi`

### EQDrive Wi-Fi transport polarity

OpenAstroLink keeps Motor Controller **transport polarity** separate from the mount sky geometry. Generic Sky-Watcher UDP/11880 follows the protocol default `Axis1=+1`, `Axis2=+1`. The HIL-qualified EQDrive Wi-Fi profile reporting `9216000` counts/rev on both axes and timer frequency `53694` uses `Axis1=+1`, `Axis2=-1`; this corrects the physical DEC/polar-distance direction while preserving the v7+ EQMOD GEM sky transform and the same startup Home/Park reference.

For unusual adapters the transport signs can be forced before launching the node:

```text
OAL_SYNSCAN_WIFI_AXIS1_SIGN=1|-1
OAL_SYNSCAN_WIFI_AXIS2_SIGN=1|-1
```

The active signs and their source are exposed in mount diagnostics as `transportAxis1Sign`, `transportAxis2Sign`, and `transportPolaritySource`.


`synscan-wifi` connects **directly to the mount / EQDrive / SynScan Wi-Fi
adapter**. SynScan Pro is not required.

Transport:

```text
OpenAstroLink -> UDP 11880 -> mount/EQDrive Wi-Fi adapter -> motor controller
```

The payload is the official Sky-Watcher **Motor Controller Command Set**. The
same low-level command family is used by EQMOD-compatible controllers.

Examples:

```text
Backend:  synscan-wifi
Endpoint: auto
```

or:

```text
Backend:  synscan-wifi
Endpoint: 192.168.4.1:11880
```

`auto` sends only a read-only motor-controller firmware query on UDP 11880 and
accepts a syntactically valid controller response. The two common AP gateway
addresses `192.168.4.1` and `192.168.0.1` are also tried because some adapters
do not answer broadcast discovery.

Direct RA/DEC coordinates use a conservative sync-anchor model. Sync once on a
known sky position before direct GOTO. Until axis direction/pier handling is HIL
qualified, one direct native GOTO is limited to a small angular delta.

Reference: Sky-Watcher Motor Controller Command Set,
<https://inter-static.skywatcher.com/downloads/skywatcher_motor_controller_command_set.pdf>.

## Through SynScan Pro — `synscan-app`

`synscan-app` is the higher-level compatibility path through a **running
SynScan App/Pro** on a phone or PC.

Transport:

```text
OpenAstroLink -> UDP 11881 -> SynScan Pro (phone/PC) -> mount
```

The endpoint is the IP of the **device running SynScan Pro**, not the mount
Wi-Fi adapter.

```text
Backend:  synscan-app
Endpoint: auto
```

or:

```text
Backend:  synscan-app
Endpoint: 192.168.0.100:11881
```

`auto` broadcasts the harmless `ServerVersion` request on UDP 11881 and uses
the responding SynScan App/Pro host. This backend exposes the richer SynScan
App telescope API: position, asynchronous GOTO, tracking, sync, park/unpark and
pulse guide when the app/mount supports them.

Reference: Sky-Watcher SynScan App Protocol,
<https://inter-static.skywatcher.com/downloads/synscan_app_protocol_20250930.pdf>.

## Port 11882

TCP 11882 is the **SynScan Communication Protocol server exported by SynScan
App/Pro**. It is not the direct mount-Wi-Fi endpoint. OpenAstroLink v0.2.10.18
no longer labels this path `synscan-wifi`; direct Wi-Fi uses UDP 11880 instead.


## Manual-slew repeat-HIL gate

2026-09-06 HIL showed that UDP/11880 manual press/release could intermittently be ignored or remain moving after release even though Core emitted stop commands. Current code adds retry, instant stop, source validation and running/stopped post-condition verification. Geometry v9 is unchanged. Run 30–50 rapid press/release/direction changes before closing this gate.
