> **2026-09-22 night HIL:** Star/Scene/Bahtinov autofocus доходив до near-focus, але міг зупинитися раніше optimum. На sparse high-gain star frames telemetry постійно впиралася в історичний cap `maxStars=100`. Current source замінює global-noise-sensitive detector на local-background/MAD/SNR/HFR gating, оцінює stellar focus через median HFR, використовує coarse sweep лише як bracket, додає final micro-refinement/verification і послаблює лише *final* Scene-AF repeatability margin. Post-fix Windows/real-sky repeatability HIL pending.

> **Windows HIL update — 2026-09-21:** integrated OpenCV/UVC Main Live View і post-fix `Highlight brightest region` тепер HIL-positive. На наданій сцені marker стоїть на домінуючій лампі приблизно в `x=232,y=24`; історичний regression `(4,4)` закрито. Static matrix лишається **94/94 PASS**.

# Live View, Scene Autofocus та юстування шукача

> Поточний synchronized snapshot: **v0.2.10.61-buildfix4 (2026-09-21)**. Fresh Windows x64 build і базовий Adaptive Desktop UI HIL позитивні; physical-device/restricted-sky workflow HIL лишається pending там, де це зазначено. Див. `STATUS.md`, `CURRENT_CHECKLIST.md` та `RELEASE_0.2.10.61.md`.



> **Поточний development checkpoint:** v0.2.10.61-buildfix4. Live View/finder/scene-autofocus workflow лишається реалізованим; найближча Beta робота — HIL convergence і repeatability.

OpenAstroLink v0.2.10.35 додає operational-preview workflow для налаштування телескопа, захоплення цілі, юстування шукача, кадрування Місяця/планет і денного фокусування.

## Live View operation

`POST /api/v1/cameras/main/live-view` запускає cancellable operation `camera.live-view`. Вона утримує ресурс головної камери до скасування, циклічно отримує короткі кадри й публікує їх через звичайний WebSocket `frameReady` + HTTP preview path.

Live-кадри є **тільки preview**:

- примусово використовується `saveRaw=false`;
- QHY/ASI-подібні кадри не пишуться у FITS;
- вони оновлюють RAM preview-cache та GUI;
- типові GUI-параметри: 50 ms, gain 100, 2x2 bin, target 5 fps.

Фактичний FPS обмежують витримка, readout камери, PNG encoding, мережа і binning.

### Безпека Canon DSLR

Native Canon EDSDK driver тепер має окремий **EVF-to-PC Live View transport**. Він вмикає `kEdsPropID_Evf_OutputDevice` для PC, читає EVF JPEG через `EdsDownloadEvfImage()` і публікує кадри через той самий native OAL streaming interface, що використовує desktop/mobile Live View. Це **не** запускає запис відеофайлу і **не** спрацьовує механічним затвором на кожний preview-кадр. Старого repeated-still fallback як і раніше немає. Canon EVF source-qualified; для EOS 550D ще потрібен HIL тривалої роботи, FPS, нагріву й reconnect/transport-loss.

## Вкладка Live / Finder

Вкладка **Live / Finder** має:

- exposure, gain, binning і target FPS;
- auto-stretch preview;
- перехрестя по центру сенсора;
- пошук найяскравішої області та приблизне зміщення від центра в пікселях;
- Scene autofocus із поточними Live View параметрами;
- п'ятикроковий Finder Alignment wizard.

Пошук яскравої області — це інструмент acquisition, а не астрометричний centroid. Використовується block-energy пошук на зменшеному кадрі, стійкіший до одиничних hot pixels, ніж пошук одного найяскравішого пікселя.

## Scene autofocus

`AutofocusMode::Scene` фокусується по структурованому незоряному зображенню через gradient-energy метрику. Типові цілі:

- далека антена або щогла при денному налаштуванні;
- деталі поверхні Місяця;
- диск планети, коли зоряних PSF немає;
- інші достатньо текстуровані оптичні об'єкти.

Exposure і gain автофокуса тепер є явними параметрами request, а не жорстко 50 ms / gain 0.

Star autofocus лишається PSF-орієнтованим і тепер вимагає щонайменше `minStars` придатних зір на focus-frame. Якщо критерій не виконується, operation повертає зрозуміле `No suitable stars detected`, а не шумовий «кращий фокус».


## Опційний camera-neutral debayer (v0.2.10.35)

Live View може опційно виконувати software debayer одноканального CFA-preview. Це **лише preview**: RAW-пікселі сенсора та science FITS/RAW ніколи не змінюються.

- `AUTO` бере `bayerPattern` із metadata активного native-драйвера.
- QHY визначає sequence через SDK `CAM_COLOR`, тому підтримуються різні кольорові моделі QHY без hardcode конкретної камери.
- ZWO ASI використовує `ASI_CAMERA_INFO::BayerPattern`.
- RGGB, BGGR, GRBG і GBRG можна вибрати вручну як vendor-neutral fallback для інших RAW/Bayer-камер.
- Для debayer потрібна рідна 1x1 CFA-решітка, тому при його увімкненні Live View примусово використовує 1x1.
- Якщо камера вже повертає RGB, preview проходить без повторного debayer.

Пересвічений чи недоекспонований кадр залишається валідним кадром камери. GUI може показати warning якості експозиції, але це не transport failure і не disconnect.

## Візуальний feedback під час autofocus (v0.2.10.35)

Autofocus публікує один preview-кадр для кожної sampled позиції фокусера у головну панель камери. Ці operational previews не замінюють останній science-frame. На Focus також є coarse/fine jog кнопки та STOP.

Scene autofocus зберігає сильний coarse-пік, якщо fine-pass виявився слабшим, відкидає майже пласкі криві й може розширити scan, якщо максимум потрапив на край.

## Workflow юстування шукача

1. Наведіть телескоп на далекий контрастний наземний об'єкт і запустіть Live View.
2. Зупиніть Live View і запустіть Scene autofocus. Після завершення знову ввімкніть Live View.
3. Рухом телескопа поставте впізнавану деталь точно під camera crosshair.
4. Телескоп більше не рухайте. Регулюйте тільки гвинти шукача, доки та сама деталь не стане в центрі його перехрестя.
5. Перевірте: трохи відведіть телескоп і поверніться на ціль. Уночі уточніть по яскравій зорі та зробіть Star autofocus на нескінченності.

Ніколи не спрямовуйте телескоп або камеру на Сонце без відповідного фільтра перед апертурою.

## Подальший acquisition

Bright-region detector v0.2.10.33 є основою для майбутнього `Acquire bright target`. Automatic mount centering та spiral search навмисно не вмикаються, доки native mount coordinate/sign/tracking model не завершить HIL-кваліфікацію.

## Science-файли та remote GUI

Кадри Live View і autofocus навмисно залишаються preview-only. Звичайний користувацький **Capture** може вимагати збереження science-файлу. У v0.2.10.34 remote GUI передає `saveRaw` та необов’язковий `savePath` на node; тому native host-frame камери на кшталт QHY зберігаються node у FITS у science spool, а Canon і далі зберігає оригінальний RAW з камери.
