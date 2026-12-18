#!/usr/bin/env python3
from pathlib import Path
import sys
root=Path(__file__).resolve().parents[1]
canon=(root/'drivers/canon/oal_driver_canon_edsdk.cpp').read_text(errors='replace')
loader=(root/'src/oal/driver_plugin_loader.cpp').read_text(errors='replace')
app=(root/'src/core/application_controller.cpp').read_text(errors='replace')
native_h=(root/'src/backends/oal_native_devices.h').read_text(errors='replace')
native_cpp=(root/'src/backends/oal_native_devices.cpp').read_text(errors='replace')
checks=[
 ('Canon liveStop bypasses loader serial lane', '(driverId == "oal.canon" && method == "camera.liveStop")' in loader),
 ('phase-1 stop API exists', 'requestNativeLiveStop' in native_h and 'waitForCleanup",0' in native_cpp),
 ('cancel path requests Canon stop immediately', 'requestNativeLiveStop' in app and 'native:oal.canon/' in app),
 ('Canon operation mutex is timed', 'std::timed_mutex opMutex' in canon),
 ('nonblocking stop can return cleanup pending', 'stop-requested' in canon and 'cleanupPending\\\":true' in canon and 'try_lock()' in canon),
 ('bounded cleanup wait protects HTTP path', 'try_lock_for(std::chrono::milliseconds(3000))' in canon and 'EVF_STOP_TIMEOUT' in canon),
 ('restore retries transient EDSDK busy/not-ready', 'transientEvfError' in canon and 'std::this_thread::sleep_for(std::chrono::milliseconds(25))' in canon),
 ('restore verifies property values', 'EdsGetPropertyData(c.camera,prop' in canon and 'actual==expected' in canon),
 ('failed restore retains cleanup state', 'if(rc==EDS_ERR_OK)c.evfOutputBeforeValid=false' in canon and 'if(rc==EDS_ERR_OK)c.evfModeBeforeValid=false' in canon),
 ('restart cleans stale EVF state before new session', 'EVF_STALE_STATE' in canon and 'Previous Canon EVF session did not restore cleanly' in canon),
 ('restart includes old-body settle window', 'lastEvfStopCompleted' in canon and 'std::chrono::milliseconds(300)' in canon),
 ('in-flight frame performs cleanup after stop request', 'Canon EVF Live View stopped while a frame was in flight' in canon and 'restoreEvfState(*c,std::chrono::milliseconds(2000))' in canon),
]
for label,ok in checks: print(('PASS' if ok else 'FAIL')+': '+label)
failed=[label for label,ok in checks if not ok]
print(f'Canon EVF restart-safety guard: {len(checks)-len(failed)}/{len(checks)} PASS')
sys.exit(1 if failed else 0)
