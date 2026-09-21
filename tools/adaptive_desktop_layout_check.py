from pathlib import Path

root = Path(__file__).resolve().parents[1]
cpp = (root/'src/gui/main_window.cpp').read_text(encoding='utf-8')
hdr = (root/'src/gui/main_window.h').read_text(encoding='utf-8')
cmake = (root/'CMakeLists.txt').read_text(encoding='utf-8')
checks = []

def need(text, needle, name):
    assert needle in text, f'missing {name}: {needle}'
    checks.append(name)

need(cmake, 'VERSION 0.2.10.61', 'v61 version')
need(cpp, 'oasDesktopSplitter', 'three-panel splitter')
need(cpp, 'oasNavigationPanel', 'navigation panel')
need(cpp, 'oasWorkspaceStack', 'workspace stack')
need(cpp, 'oasContextPanel', 'context panel')
need(cpp, 'makeScrollableContext(buildDevicesTab())', 'scrollable context pages')
need(cpp, 'leftTabs_->findChild<QTabBar*>()', 'hidden workspace tab bar')
need(cpp, 'tabs_->findChild<QTabBar*>()', 'hidden context tab bar')
for label in ['Devices','Camera · Live / Finder','Camera · Capture / Solve','Mount & Guide','Focus','Alignment','Scheduler','Operations','OAL Server','Profile']:
    need(cpp, f'addNav("{label}"', f'navigation {label}')
for label in ['Imaging','Dual Live','Sky Map','Navigation','Context','Log','Compact','Workspace only']:
    need(cpp, f'addAction("{label}")', f'toolbar {label}')
need(cpp, 'QDockWidget("Log / diagnostics"', 'dockable log')
need(cpp, 'Ctrl+Shift+Space', 'workspace-only shortcut')
need(cpp, 'ui/desktopSplitter', 'splitter persistence')
need(cpp, 'ui/windowGeometry', 'geometry persistence')
need(cpp, 'ui/windowState', 'dock/toolbar persistence')
need(cpp, 'ui/compactLayout', 'compact persistence')
need(cpp, 'availableGeometry().width()<1500', 'small-screen compact default')
need(cpp, 'ui/workspaceOnly', 'workspace-only persistence')
need(hdr, 'void closeEvent(QCloseEvent *event) override;', 'close persistence hook')
need(cpp, 'setMinimumSize(160,120)', 'responsive preview minimum')
assert 'setMinimumSize(420,300)' not in cpp, 'legacy oversized preview minimum remains'
assert 'setMinimumSize(360,300)' not in cpp, 'legacy dual-preview minimum remains'
checks.append('legacy oversized minima removed')
need((root/'docs/ADAPTIVE_DESKTOP_LAYOUT.md').read_text(encoding='utf-8'), 'navigation', 'desktop layout documentation')
need((root/'docs/uk/ADAPTIVE_DESKTOP_LAYOUT.md').read_text(encoding='utf-8'), 'навіга', 'UA desktop layout documentation')
print(f'PASS v0.2.10.61 adaptive desktop layout: {len(checks)} assertions')
