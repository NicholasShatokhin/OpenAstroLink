#!/usr/bin/env python3
from pathlib import Path

def need(path, needles):
    text=Path(path).read_text(encoding='utf-8')
    missing=[n for n in needles if n not in text]
    if missing:
        raise SystemExit(f'FAIL {path}: missing {missing}')

need('src/gui/main_window.cpp',[
    'Fullscreen visual observation / projector (F11)',
    'presentPendingLiveFrame()',
    'GUI present %3 fps',
    'Image Lock / visual tracking',
    'nudgeMountAxes(',
    'synscan-wifi',
    'SER file ready:',
])
need('src/core/application_controller.cpp',[
    'bool ApplicationController::nudgeMountAxes',
    'STOP owned by core',
    'publishLivePreview',
])
need('src/core/remote_observatory_controller.cpp',[
    'nudge-axes',
    'emit videoFrameCaptured(image,role,stats);',
])
# High-rate Live View must not also enter the ordinary still-frame GUI signal.
app=Path('src/core/application_controller.cpp').read_text(encoding='utf-8')
block=app[app.index('void ApplicationController::publishLivePreview'):app.index('QString ApplicationController::startLiveView',app.index('void ApplicationController::publishLivePreview'))]
if 'emit frameCaptured(image,f.id)' in block:
    raise SystemExit('FAIL: publishLivePreview still duplicates main Live View into frameCaptured')
remote=Path('src/core/remote_observatory_controller.cpp').read_text(encoding='utf-8')
block=remote[remote.index('void RemoteObservatoryController::consumeVideoPacket'):remote.index('bool RemoteObservatoryController::fetchFramePreview')]
if 'emit frameCaptured(image,f.id)' in block:
    raise SystemExit('FAIL: remote high-rate preview still duplicates frameCaptured')
need('src/gui/sky_map_widget.cpp',[
    'currentObjects() const',
    '"Moon"', '"Mercury"', '"Venus"', '"Mars"', '"Jupiter"', '"Saturn"',
    'LIVE SKY  UTC',
])
need('src/algorithms/autofocus_engine.cpp',[
    'planetFocusScore',
    'limb/texture',
    'effective.mode == AutofocusMode::Scene || effective.mode == AutofocusMode::Planet',
])
need('src/integrations/stellarium_telescope_server.cpp',[
    'tracking auto-enabled: sidereal',
    'Stellarium protocol has no object/rate metadata',
])
print('visual_observation_runtime_check: PASS (projector/latest-frame FPS/Image Lock/SER/live sky/Moon AF/tracking guards present)')
