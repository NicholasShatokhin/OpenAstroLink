# Adaptive desktop layout

**Introduced:** v0.2.10.61  
**Status:** fresh-Windows-build-qualified and UI-HIL-positive on the current desktop viewport; the broader resolution/DPI/persistence matrix remains pending.

OpenAstroSuite remains the expert Qt Widgets desktop client. v0.2.10.61 replaces the old two-column, tab-heavy shell with an adaptive three-area desktop layout:

```
menu / compact workspace toolbar
┌──────────────┬──────────────────────────────┬───────────────────┐
│ Navigation   │ Main workspace               │ Context inspector │
│              │                              │                   │
│ Devices      │ Imaging / Live View          │ workflow controls │
│ Camera       │ Dual Live                    │ for the selected  │
│ Mount        │ Sky Map                      │ navigation item   │
│ Focus        │                              │                   │
│ Alignment    │                              │                   │
│ Scheduler    │                              │                   │
└──────────────┴──────────────────────────────┴───────────────────┘
optional dockable Log / diagnostics
```

## Goals

- Keep the main image/Sky Map workspace large even as OAL gains more controls.
- Fit practical laptop resolutions without shrinking fonts or globally scaling the UI.
- Make long control pages vertically scrollable instead of increasing the minimum window height.
- Keep expert controls available without showing every control at once.
- Preserve the current Widgets client while keeping presentation logic separate from the node/core for the planned OAL 1.0 QML mobile client.

## Navigation and context

The left navigation selects a workflow such as Devices, Camera, Mount, Focus, Alignment or Scheduler. The right Context panel contains the corresponding existing controls. Camera Live/Finder and Capture/Solve remain separate contexts because both are large expert workflows.

The Context panel can be hidden from the toolbar or its `Hide ›` button. Hiding it gives the center workspace the released width; the controls are not destroyed and their state is retained.

## Workspace

The center workspace is independent from the context inspector and has three primary views:

- **Imaging** — camera frame, astrometry overlay and star/field view.
- **Dual Live** — independent main and guide camera previews.
- **Sky Map** — offline sky navigation, footprints, mosaics and restricted-sky overlays.

The compact toolbar can switch the workspace directly. Navigation chooses a sensible default workspace, but the operator may override it at any time.

## Compact and workspace-only modes

`Compact` reduces navigation/context width while retaining normal font size and native widget usability.

`Workspace only` (`Ctrl+Shift+Space`) temporarily hides Navigation, Context and Log so Live View or Sky Map can use almost the whole window. Toggling it off restores the previous panel visibility.

Night Vision and Strict Night Mode are orthogonal to the layout modes; for example `Compact + Strict Night` is supported.

## Log

The old permanently embedded log is now a `QDockWidget`. It can be shown/hidden from the toolbar or View menu and docked at the top or bottom. This prevents diagnostics from consuming vertical workspace during normal observing.

## Responsive sizing

The old 420×300 / 360×300 hard preview minimums were removed. Preview surfaces use small safety minimums and `QSizePolicy::Ignored/Expanding`, allowing the central splitter to contract on 1366×768-class displays while the actual preview remains aspect-preserving.

Every long right-side workflow page is hosted in a `QScrollArea`. No workflow is allowed to define the minimum size of the entire main window simply because it contains many controls.

## Persistence

The desktop client persists:

- main-window geometry and dock/toolbar state;
- three-panel splitter position;
- selected workspace and context;
- Navigation, Context and Log visibility;
- Compact mode;
- Workspace-only mode.

Existing Night Vision settings are unchanged.

## Windows UI HIL 2026-09-21

A fresh Windows x64 v0.2.10.61-buildfix4 build completed successfully with Qt 6.10 + Visual Studio 2026/MSVC 19.51. The rebuilt GUI was launched and ten 1920×1080-class runtime screenshots confirm Navigation/Workspace/Context, internal scrolling of long Context pages, and reachability of all major workflows. Evidence: `../evidence/hil/adaptive_desktop_2026-09-21/`.

This closes the build gate and baseline current-display layout HIL. The full matrix below remains an acceptance gate for other laptop sizes/DPI settings.

## Acceptance matrix

Fresh Windows HIL should cover at least:

1. 1366×768 at 100% scaling;
2. 1600×900 at 100/125%;
3. 1920×1080 at 100/125/150%;
4. 2560×1440 at 100/125/150%;
5. Normal, Night Vision and Strict Night Mode;
6. hide/restore Context and Navigation;
7. dock/hide Log;
8. Workspace-only enter/exit;
9. restart and verify layout persistence;
10. Live View, Dual Live, Sky Map, Scheduler and Assisted Polar remain usable without clipped controls.

This checkpoint changes only desktop presentation/layout. Node APIs, capture/recording paths, WebRTC/OALV, scheduler semantics and frozen mount geometry v9 are unchanged.
