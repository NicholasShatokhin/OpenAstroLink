# 2026-09-22 supervised night workflow HIL — результати і source hardening

Пакунок містить надані GUI/node logs OpenAstroSuite та сім скриншотів реальної сесії з QHY5III462C, Gemini focuser і direct SynScan/EQDrive Wi-Fi mount.

## Що побачили

- **QHY basic capture + native Live View: PASS.** Фізична QHY5III462C знайшлася, підключилася, віддавала native Live View, FITS captures і adaptive-solve frames. Це ще не окремий MAX-FPS / 5–10 min zero-drop SER qualification gate.
- **Autofocus: PARTIAL / quality regression.** Star, Scene і Bahtinov доходять до околиці фокуса, але можуть зупинятися до візуально найкращої точки. У star mode telemetry майже всюди впиралася в `stars=100`: high-gain noise доходив до detector cap, а не означав 100 реальних зір. Scene AF також відкинув невелике, але повторюване покращення через надто консервативний final acceptance margin.
- **Direct Wi-Fi manual motion: SAFETY FAIL.** Після деградації UDP status/manual requests почали timeout-итися, одна вісь продовжила обертання, STOP confirmation теж не пройшов; знадобився power cycle. Geometry v9/polarity тут не змінюється і лишається frozen.
- **Plate solve: FAIL на протестованому sparse field.** Direct solve мав лише 0–3 matches, adaptive solve коректно повідомляв про менше чотирьох image stars. Але adaptive exposure використовував статистику вже robust-stretched solver image: темний raw frame виглядав дуже світлим і exposure хибно зменшувалась `1.5 -> 0.975 -> 0.63375 s`.

## Source hardening після цього HIL

1. Star detector тепер використовує local background subtraction, robust MAD noise, peak/flux SNR, morphology та HFR gates. Star AF оптимізує median HFR замість brightness-dependent `flux/HFR^2`.
2. Generic AF використовує coarse samples лише як bracket, робить щільніший fine sweep, додає micro-refinement приблизно з 1/4 fine-step і перевіряє exact final position. Scene AF зберігає консервативне bracketing, але перед завершенням повторно ранжує всі вже виміряні локальні точки з точнішим repeatability-aware margin та робить компактний micro-sweep.
3. Adaptive plate-solve exposure feedback тепер рахується на **linear raw capture**. `solverDetectedStars` ведеться окремо від raw detected stars; stretch/equalisation більше не може помилково зменшувати exposure.
4. Direct SynScan/EQDrive Wi-Fi transactions серіалізовано; після timeout виконується quiet drain stale datagrams; manual-command timeout суттєво обмежено.
5. Manual release та Abort спочатку багаторазово шлють **out-of-band instant STOP обом осям до будь-якого ACK/status wait**. Safety STOP bypass-ить звичайний mount resource lock (активна mount operation спочатку cancel-иться), а з press/release hot path прибрано synchronous full-state mount poll, який міг затримати наступний STOP.

## Qualification boundary після source delta

- Попередній baseline: 94/94 static scripts PASS.
- Поточний hardening: фінальний targeted regression набір **12/12 PASS** (AF/star detector, adaptive solve, Wi-Fi emergency STOP, direct-MC v9/parity, QHY Live, high-rate/Dual Live, site/docs і bright-region guard).
- Fresh Windows compile і post-fix physical HIL ще потрібні перед підняттям цих змін до нового qualified build checkpoint.
- Direct-MC coordinate model v9, `Axis1Sign=+1`, `Axis2Sign=-1`, Home/Park convention і serial/Wi-Fi polarity parity не змінювались.
