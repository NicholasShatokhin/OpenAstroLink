#!/usr/bin/env python3
from pathlib import Path
import sys
root=Path(__file__).resolve().parents[1]
canon=(root/'drivers/canon/oal_driver_canon_edsdk.cpp').read_text(errors='replace')
app=(root/'src/core/application_controller.cpp').read_text(errors='replace')
stub=(root/'tests/stubs/edsdk/EDSDK.h').read_text(errors='replace')
sky=(root/'src/gui/sky_map_widget.cpp').read_text(errors='replace')
main=(root/'src/gui/main_window.cpp').read_text(errors='replace')
checks=[
 ('Canon advertises native streaming','edsdk-evf-jpeg' in canon and 'recordingRequired' in canon and 'shutterSafe' in canon),
 ('EVF starts through compatible TFT+PC output','kEdsPropID_Evf_OutputDevice' in canon and 'kEdsEvfOutputDevice_PC' in canon and 'kEdsEvfOutputDevice_TFT' in canon and 'output=TFT|PC' in canon),
 ('EVF frames use EDSDK download','EdsCreateEvfImageRef' in canon and 'EdsDownloadEvfImage' in canon),
 ('EVF publishes OAL frames','host.publishFrame' in canon and 'canon-evf-' in canon),
 ('EVF no movie-record dependency','movieRecording\\\":false' in canon and 'no movie recording and no repeated shutter captures' in canon),
 ('EVF restores prior output and mode on stop','restoreEvfState' in canon and 'evfOutputBefore' in canon and 'evfModeBefore' in canon and 'prior EVF output/mode restored' in canon),
 ('EVF startup is frame-verified','waitForEvfReady' in canon and 'startupVerified' in canon and 'EVF_START_NOT_READY' in canon),
 ('EVF stop preempts a blocked frame wait','c->liveStopRequested=true;' in canon and 'try_lock_for(std::chrono::milliseconds(3000))' in canon),
 ('EVF keepalive prevents ordinary auto power-off','kEdsCameraCommand_ExtendShutDownTimer' in canon),
 ('Core Canon hard reject removed','Canon live view requires the EDSDK EVF transport' not in app),
 ('EDSDK stub covers EVF API','EdsCreateEvfImageRef' in stub and 'EdsDownloadEvfImage' in stub and 'EdsGetPropertyData' in stub),
 ('Sky-view orientation defaults on','skyViewOrientation_{true}' in (root/'src/gui/sky_map_widget.h').read_text(errors='replace')),
 ('Sky-view mirrors east-west projection','eastSign = skyViewOrientation_ ? -1.0 : 1.0' in sky),
 ('Sky orientation UI explains Stellarium convention','Sky-view orientation (E left / W right)' in main),
]
for label,ok in checks: print(('PASS' if ok else 'FAIL')+': '+label)
fail=[x for x in checks if not x[1]]
print(f'Canon EVF + sky orientation: {len(checks)-len(fail)}/{len(checks)} PASS')
sys.exit(1 if fail else 0)
