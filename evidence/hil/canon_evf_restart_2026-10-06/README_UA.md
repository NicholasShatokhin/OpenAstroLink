# Canon EOS 550D EVF repeated Start/Stop HIL — 2026-10-06

Статус: **PARTIAL / FAIL на repeated-restart robustness**.

Фізичний EOS 550D підтвердив, що EDSDK EVF/JPEG transport працює: Live View стартує і дає рухомі кадри. Перші два цикли Start/Stop у наданому HIL пройшли, але наступний restart завис: GUI почав отримувати HTTP timeout, камера лишилась у Live View і фізичні органи керування не дозволили завершити режим до power-cycle.

Source analysis знайшов дві restart-safety прогалини:

1. `camera.liveFrame` тримав per-device serialization lane у `OalDriverPluginLoader`, а `camera.liveStop` не мав safety bypass, тому Stop міг навіть не потрапити в Canon driver, поки frame call не повернеться.
2. `restoreEvfState()` очищав `evfOutputBeforeValid/evfModeBeforeValid` навіть якщо EDSDK тимчасово повертав `DEVICE_BUSY`/`OBJECT_NOTREADY`, тобто наступний Start міг початися поверх не до кінця відновленого EVF state.

Post-HIL source hardening:

- Canon `camera.liveStop` bypasses the normal per-device loader lane;
- cancel path sends a phase-1 nonblocking native EVF stop immediately;
- Canon `opMutex` is timed and a blocking cleanup has a bounded 3 s lock wait;
- EVF output/mode restore retries transient busy/not-ready errors and verifies the property values by reading them back;
- failed restore keeps cleanup state instead of forgetting it;
- a new Live Start first cleans any stale previous EVF state and includes an old-body settle interval;
- an in-flight EVF frame completes cleanup itself when it observes the stop flag.

Post-fix physical HIL is pending. Required next check: at least 10 consecutive Start/Stop cycles without touching the camera, then 20–30 min Live View, Stop, still capture, unplug/replug.
