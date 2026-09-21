from pathlib import Path
import re

root = Path(__file__).resolve().parents[1]
h = (root / 'src/core/application_controller.h').read_text(encoding='utf-8')
cpp = (root / 'src/core/application_controller.cpp').read_text(encoding='utf-8')
settings = (root / 'src/core/settings.cpp').read_text(encoding='utf-8')

checks = [
    ('header declares setObservationPlan', 'setObservationPlan(const ObservationPlan &plan' in h),
    ('cpp defines setObservationPlan', re.search(r'bool\s+ApplicationController::setObservationPlan\s*\(\s*const\s+ObservationPlan\s*&\s*plan\s*,\s*QString\s*\*\s*e\s*\)', cpp) is not None),
    ('empty plan rejected', 'Observation plan has no blocks' in cpp),
    ('active plan replacement rejected', 'Cannot replace the observation plan while a session is active' in cpp),
    ('scheduler receives plan', 'scheduler_.setPlan(plan);' in cpp),
    ('normalized plan persisted', 'settings_.saveObservationPlan(scheduler_.plan());' in cpp),
    ('resume cursor reset', 'settings_.saveSchedulerNextBlockIndex(0);' in cpp),
    ('armed state reset', 'settings_.saveSchedulerArmed(false);' in cpp),
    ('settings persistence implementation exists', 'void AppSettings::saveObservationPlan(const ObservationPlan &plan) const' in settings),
    ('legacy setSessionPlan delegates', 'return setObservationPlan(plan,e);' in cpp),
]
failed = [name for name, ok in checks if not ok]
for name, ok in checks:
    print(f"{'PASS' if ok else 'FAIL'}: {name}")
if failed:
    raise SystemExit(f"{len(failed)} check(s) failed: {', '.join(failed)}")
print(f"APPLICATION_CONTROLLER_PLAN_LINK_CONTRACT_PASS {len(checks)}/{len(checks)}")
