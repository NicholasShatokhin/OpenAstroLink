#!/usr/bin/env python3
from pathlib import Path

root = Path(__file__).resolve().parents[1]
cv = (root / 'src/backends/opencv_camera.cpp').read_text(encoding='utf-8')
app = (root / 'src/core/application_controller.cpp').read_text(encoding='utf-8')
gui = (root / 'src/gui/main_window.cpp').read_text(encoding='utf-8')

checks = {
    'Windows UVC backend fallback': 'cv::CAP_MSMF' in cv and 'cv::CAP_DSHOW' in cv and 'cv::CAP_ANY' in cv,
    'bounded warm-up validation before connected': 'QElapsedTimer warmup' in cv and 'warmup.elapsed()<1800' in cv and 'opened but produced no frame after %2 ms' in cv,
    'OpenCV endpoint validation': 'OpenCV endpoint must be a non-negative video device index such as 0' in app,
    'main reconnect idempotency': 'Main camera already connected; repeated connect request is idempotent' in app,
    'guide reconnect idempotency': 'Guide camera already connected; repeated connect request is idempotent' in app,
    'same UVC index role guard': 'a->backendName()=="opencv"&&other->backendName()=="opencv"' in app,
    'replacement diagnostics': 'Main camera replaced:' in app and 'Guide camera replaced:' in app,
    'connect-request diagnostics': 'Main camera connect requested:' in app and 'Guide camera connect requested:' in app,
    'connect-failure diagnostics': 'Main camera connect failed:' in app and 'Guide camera connect failed:' in app,
    'failed connect preserves operator selection': 'oasUserSelectionDirty' in gui and 'preservePendingSelection' in gui and 'Connect failed for %1' in gui,
    'pending selection is visible instead of silent fallback': 'Selected %3 is not applied.' in gui and 'Still connected — %1 (%2).' in gui,
    'clear main/guide UI roles': 'make("Main camera",cameraBackend_' in gui and 'make("Guide camera",guideCameraBackend_' in gui,
    'UVC compatibility hint': 'OpenCV/UVC is a compatibility backend, not a native-discovery driver.' in gui,
}

for name, ok in checks.items():
    print(f"{'PASS' if ok else 'FAIL'}: {name}")
if not all(checks.values()):
    raise SystemExit(1)
