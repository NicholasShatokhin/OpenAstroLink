#!/usr/bin/env python3
from pathlib import Path
import sys

ROOT = Path(__file__).resolve().parents[1]
checks = []

def check(name, cond, detail=""):
    checks.append((name, bool(cond), detail))

required = [
    'mobile/shared/mobile_oal_client.h', 'mobile/shared/mobile_oal_client.cpp',
    'mobile/shared/live_frame_item.h', 'mobile/shared/live_frame_item.cpp',
    'mobile/android/CMakeLists.txt', 'mobile/android/main.cpp',
    'mobile/android/qml/Main.qml', 'mobile/android/qml/ConnectPage.qml',
    'mobile/android/qml/DashboardPage.qml', 'mobile/android/qml/LiveViewPage.qml',
    'mobile/android/android/AndroidManifest.xml',
    'mobile/sailfish/harbour-openastrolink.pro', 'mobile/sailfish/main.cpp',
    'mobile/sailfish/qml/Main.qml', 'mobile/sailfish/qml/ConnectPage.qml',
    'mobile/sailfish/qml/DashboardPage.qml', 'mobile/sailfish/qml/LiveViewPage.qml',
    'mobile/sailfish/qml/SlewButton.qml', 'mobile/sailfish/qml/CoverPage.qml',
    'mobile/sailfish/rpm/harbour-openastrolink.yaml',
    'mobile/sailfish/rpm/harbour-openastrolink.spec',
    'scripts/build_mobile_android.ps1', 'scripts/build_mobile_android.cmd',
    'scripts/build_mobile_android.sh', 'scripts/build_mobile_sailfish.ps1',
    'scripts/build_mobile_sailfish.cmd', 'scripts/build_mobile_sailfish.sh',
    'docs/MOBILE_CLIENTS.md', 'docs/uk/MOBILE_CLIENTS.md',
    'mobile/README.md', 'mobile/README_UA.md',
]
for rel in required:
    check('exists ' + rel, (ROOT / rel).is_file())

shared = '\n'.join((ROOT / p).read_text(errors='replace') for p in [
    'mobile/shared/mobile_oal_client.h', 'mobile/shared/mobile_oal_client.cpp',
    'mobile/shared/live_frame_item.h', 'mobile/shared/live_frame_item.cpp'])
android_cmake = (ROOT/'mobile/android/CMakeLists.txt').read_text()
sailfish_pro = (ROOT/'mobile/sailfish/harbour-openastrolink.pro').read_text()
android_manifest = (ROOT/'mobile/android/android/AndroidManifest.xml').read_text()

check('shared has no Qt6 namespace linkage', 'Qt6::' not in shared)
check('shared has no Qt6 include path', '<Qt6/' not in shared)
check('shared uses OAL node state endpoint', 'QStringLiteral("state")' in shared)
check('shared uses OAL event websocket', 'QStringLiteral("/events")' in shared)
check('shared uses OAL video websocket', 'QStringLiteral("/video")' in shared)
check('shared decodes OALV v1', 'QByteArray("OALV")' in shared)
check('shared supports main Live View API', 'cameras/main/live-view' in shared)
check('shared supports operation cancel', 'operations/%1/cancel' in shared)
check('shared supports mount STOP', 'mounts/main/abort' in shared)
check('shared supports manual mount slew', 'mounts/main/manual-slew' in shared)
check('shared supports focuser relative move', 'focusers/main/move-relative' in shared)
check('shared keeps finalized SER path', 'serPath' in shared and 'pollLiveOperationFinal' in shared)
check('Android target is Qt6', 'find_package(Qt6' in android_cmake and 'Qt6::Quick' in android_cmake)
check('Android target requests modern package id', 'link.openastro.mobile' in android_cmake)
check('Android manifest has INTERNET', 'android.permission.INTERNET' in android_manifest)
check('Android manifest permits current local HTTP node', 'android:usesCleartextTraffic="true"' in android_manifest)
check('Sailfish target is sailfishapp', 'CONFIG += sailfishapp' in sailfish_pro)
check('Sailfish target links Qt5 WebSockets', 'websockets' in sailfish_pro.lower())
check('Sailfish installs qml', '/usr/share/harbour-openastrolink/qml' in sailfish_pro)
check('Android QML uses Qt Quick Controls', 'import QtQuick.Controls' in (ROOT/'mobile/android/qml/Main.qml').read_text())
check('Sailfish QML uses Silica', 'import Sailfish.Silica 1.0' in (ROOT/'mobile/sailfish/qml/Main.qml').read_text())
check('Android has FPS telemetry UI', 'captureFps' in (ROOT/'mobile/android/qml/LiveViewPage.qml').read_text())
check('Sailfish has FPS telemetry UI', 'captureFps' in (ROOT/'mobile/sailfish/qml/LiveViewPage.qml').read_text())
check('Android mount has explicit STOP', 'abortMount()' in (ROOT/'mobile/android/qml/DashboardPage.qml').read_text())
check('Sailfish mount has explicit STOP', 'abortMount()' in (ROOT/'mobile/sailfish/qml/DashboardPage.qml').read_text())
check('Sailfish manual slew stops on release/cancel', 'onReleased: oalClient.stopManualSlew()' in (ROOT/'mobile/sailfish/qml/SlewButton.qml').read_text() and 'onCanceled: oalClient.stopManualSlew()' in (ROOT/'mobile/sailfish/qml/SlewButton.qml').read_text())

failed = [x for x in checks if not x[1]]
for name, ok, detail in checks:
    print(('PASS ' if ok else 'FAIL ') + name + ((': ' + detail) if detail else ''))
print(f'\nmobile_clients_scaffold_check: {len(checks)-len(failed)}/{len(checks)} PASS')
sys.exit(1 if failed else 0)
