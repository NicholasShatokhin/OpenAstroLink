#!/usr/bin/env python3
from pathlib import Path
import sys
root=Path(__file__).resolve().parents[1]
checks=[]
def has(path,needle,label):
    text=(root/path).read_text(encoding='utf-8',errors='replace')
    checks.append((needle in text,label))
def lacks(path,needle,label):
    text=(root/path).read_text(encoding='utf-8',errors='replace')
    checks.append((needle not in text,label))

has('src/gui/main_window.cpp','Fullscreen visual observation / projector (F11)','projector Live View control')
has('src/gui/main_window.cpp','setInterval(16)','latest-frame GUI presenter cadence')
has('src/gui/main_window.cpp','pendingMainLiveImage_','latest-only presentation slot')
has('src/gui/main_window.cpp','GUI present %3 fps','capture/preview/present FPS telemetry')
has('src/core/application_controller.cpp','emit videoFrameCaptured(image,role,publishedStats);','single live preview signal')
lacks('src/core/application_controller.cpp','emit frameCaptured(image,f.id);','local live path no duplicate science-frame signal')
lacks('src/core/remote_observatory_controller.cpp','lastFrame_=f;emit frameCaptured(image,f.id);','remote live path no duplicate GUI signal')
has('src/gui/sky_map_widget.cpp','LIVE SKY  UTC','live current-sky label')
has('src/gui/sky_map_widget.cpp','{"Moon",-12.0}','Moon ephemeris object')
has('src/gui/sky_map_widget.cpp','{"Jupiter",-2.2}','planet ephemeris objects')
has('src/gui/main_window.cpp','objectName=="Moon"?TrackingRate::Lunar:TrackingRate::Sidereal','Moon Sky Map GOTO selects lunar tracking')
has('src/gui/main_window.cpp','Track Moon — lunar rate','explicit Stellarium Moon tracking shortcut')
has('src/gui/main_window.cpp','Image Lock / visual tracking','Image Lock UI')
has('src/gui/main_window.cpp','Image Lock calibrated: axis1=','image-to-mount calibration')
has('src/gui/main_window.cpp','synscan-wifi','Wi-Fi closed-loop safety gate')
has('src/algorithms/autofocus_engine.cpp','planetFocusScore','Moon/planet dedicated autofocus metric')
has('src/algorithms/autofocus_engine.cpp','Scene || effective.mode == AutofocusMode::Planet','Moon/planet pre-sweep auto-meter')
has('src/gui/main_window.cpp','SER saved: %1 frames','SER final path/status')
has('src/gui/main_window.cpp','Open SER folder','SER folder UX')
has('src/gui/main_window.cpp','QDir(fi.absolutePath()).exists()','localhost/remote-node local SER path detection')
has('src/integrations/stellarium_telescope_server.cpp','tracking auto-enabled: sidereal','Stellarium GOTO auto-enables tracking when off')

failed=[label for ok,label in checks if not ok]
for ok,label in checks:
    print(('PASS' if ok else 'FAIL')+': '+label)
print(f'Visual observation/current-sky hardening: {len(checks)-len(failed)}/{len(checks)} checks passed')
if failed: sys.exit(1)
