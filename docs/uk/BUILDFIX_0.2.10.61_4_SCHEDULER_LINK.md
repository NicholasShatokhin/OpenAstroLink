# v0.2.10.61-buildfix4 — Scheduler link contract

Fresh Windows/MSVC build дійшов до 85/95 і впав під час link `oal-hardware-probe.exe`, бо `ApplicationController::setObservationPlan(const ObservationPlan&, QString*)` був оголошений і використовувався, але не мав визначення.

Локальну реалізацію controller відновлено. Вона відхиляє порожній plan і заміну plan під час активної сесії, нормалізує plan через `Scheduler::setPlan`, зберігає нормалізований plan, скидає crash-resume cursor на block 0, очищає armed flag і записує подію в log.

Додано окремий guard `application_controller_plan_link_contract_check.py`, щоб дефект не повторився. Static regression після fix: **91/91 PASS**. Для build qualification все ще потрібен fresh Windows build.
