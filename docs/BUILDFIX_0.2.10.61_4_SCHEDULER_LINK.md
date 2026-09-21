# v0.2.10.61-buildfix4 — Scheduler link contract

A fresh Windows/MSVC build reached 85/95 and failed while linking `oal-hardware-probe.exe` because `ApplicationController::setObservationPlan(const ObservationPlan&, QString*)` was declared and referenced but not defined.

The local controller implementation is restored. It rejects empty plans and plan replacement while a session is active, normalizes through `Scheduler::setPlan`, persists the normalized plan, resets the crash-resume cursor to block 0, clears the armed flag, and logs the saved calendar.

A dedicated `application_controller_plan_link_contract_check.py` guard prevents recurrence. Static regression after the fix: **91/91 PASS**. A fresh Windows build completed successfully on 2026-09-21; buildfix4 is now Windows build-qualified. Adaptive Desktop also has positive current-display runtime/UI HIL.
