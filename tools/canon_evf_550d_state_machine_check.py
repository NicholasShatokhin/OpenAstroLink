#!/usr/bin/env python3
from pathlib import Path
import sys
root=Path(__file__).resolve().parents[1]
s=(root/'drivers/canon/oal_driver_canon_edsdk.cpp').read_text(errors='replace')
start=s.find('if(m=="camera.liveStart")')
frame=s.find('if(m=="camera.liveFrame")')
stop=s.find('if(m=="camera.liveStop")')
cap=s.find('if(m!="camera.capture")')
start_block=s[start:frame]
frame_block=s[frame:stop]
stop_block=s[stop:cap]
checks=[
 ('live start keeps camera TFT while adding PC', 'kEdsEvfOutputDevice_TFT|kEdsEvfOutputDevice_PC' in start_block),
 ('live start preserves prior EVF output', 'evfOutputBeforeValid' in start_block and 'evfOutputBefore=' in start_block),
 ('live start preserves prior EVF mode', 'evfModeBeforeValid' in start_block and 'evfModeBefore=' in start_block),
 ('startup waits for a real EVF frame', 'waitForEvfReady' in start_block and 'EVF_START_NOT_READY' in start_block),
 ('startup advertises verification only after probe', 'startupVerified' in start_block),
 ('live path does not issue shutter press', 'PressShutterButton' not in start_block and 'PressShutterButton' not in frame_block),
 ('live path does not start movie recording', 'kEdsPropID_Record' not in start_block and 'movieRecording\\\":false' in frame_block),
 ('frame loop observes asynchronous stop request', 'liveStopRequested||c->abortRequested' in frame_block),
 ('stop requests cancellation before opMutex', stop_block.find('c->liveStopRequested=true;') >= 0 and stop_block.find('c->liveStopRequested=true;') < min(x for x in [stop_block.find('std::lock_guard<std::timed_mutex> oplock(c->opMutex);'),stop_block.find('std::unique_lock<std::timed_mutex> oplock(c->opMutex')] if x>=0)),
 ('stop restores both EVF output and mode', 'restoreEvfState(*c' in stop_block),
 ('stop releases physical camera controls', 'physical camera controls released' in stop_block),
 ('close/disconnect also restores EVF state', 'restoreEvfState(c)' in s[s.find('void closeCamera'):s.find('EdsDirectoryItemRef waitForItem')]),
]
for label,ok in checks:
    print(('PASS' if ok else 'FAIL')+': '+label)
failed=[label for label,ok in checks if not ok]
print(f'Canon EOS 550D EVF state-machine guard: {len(checks)-len(failed)}/{len(checks)} PASS')
sys.exit(1 if failed else 0)
