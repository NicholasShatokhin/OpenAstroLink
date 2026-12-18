# Windows buildfix4 evidence

Fresh Windows configure з Qt 6.10, Visual Studio 2026, WebRTC, QHY, ZWO та Canon dependencies пройшов. Build після buildfix3 дійшов до 85/95 і впав на одному unresolved symbol: `ApplicationController::setObservationPlan(const ObservationPlan&, QString*)`.

Buildfix4 відновлює definition та persistence contract. Повна static regression matrix після fix: 91/91 PASS. Наступний крок — повторити `cmake --build --preset my-windows-observatory --parallel` на Windows.
