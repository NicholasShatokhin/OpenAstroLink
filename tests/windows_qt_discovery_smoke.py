#!/usr/bin/env python3
from pathlib import Path

root = Path(__file__).resolve().parents[1]
cmake = (root / 'CMakeLists.txt').read_text(encoding='utf-8')
qt_boot = (root / 'scripts' / 'bootstrap_qt_native.ps1').read_text(encoding='utf-8')
win_build = (root / 'scripts' / 'build_windows.ps1').read_text(encoding='utf-8')

# Raw CMake/Qt Creator configure must recover even when the kit passes an
# empty/stale CMAKE_PREFIX_PATH.
for token in [
    'OAS_QT_ROOT',
    'native-qt-windows-x64.json',
    '_oas_qt_prefix_is_complete',
    'C:/Qt/*/msvc*_64',
    'OpenAstroLink/qt/*/msvc*_64',
    'set(Qt6_DIR',
    'OAL Qt6 package:',
    'A complete native Qt >= 6.4 installation was not found',
]:
    assert token in cmake, token

# A complete desktop kit is more than Qt6Config.cmake: modules used by the
# node/GUI must be checked before accepting a prefix.
for module in ['Core', 'Gui', 'Network', 'Widgets', 'Concurrent', 'SerialPort', 'WebSockets', 'HttpServer']:
    assert module in cmake, module

# The PowerShell bootstrap must not assume only the historic msvc2022_64
# suffix when rediscovering an installed kit.
assert "-Filter 'msvc*_64'" in qt_boot
assert "native-qt-windows-x64.json" in qt_boot
assert "OAS_QT_ROOT=$p" in qt_boot

# The supported Windows build wrapper passes the resolved Qt root explicitly,
# not only CMAKE_PREFIX_PATH.
assert "'OAS_QT_ROOT','CMAKE_PREFIX_PATH'" in win_build
assert 'bootstrap_native_dependencies.ps1' in win_build
assert 'vswhere.exe' in win_build
assert 'Visual Studio\\18' in win_build

print('Windows Qt discovery/recovery smoke: PASS')
