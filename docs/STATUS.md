# CT — текущий статус

Дата проверки: 2026-12-10. GitHub — источник состояния.

## Репозиторий и ветки

- Repository: `igor365days/CT`
- `main`: `223d6e2f97b923461b7d80bcf8d9c1a765f225bc` — не изменялась.
- Рабочая ветка: `refactor/application-web-boundary`
- Проверенный firmware source SHA: `3b748bd0f76477446e6c54437d8b8adc8fdcd07c`
- PR #1 — [документация экосистемы](https://github.com/igor365days/CT/pull/1), открыт.
- PR #2 — [граница CT ↔ APPLICATION и перенос web routes](https://github.com/igor365days/CT/pull/2), открыт; основан на ветке документационного PR #1.
- Ни один PR не объединён; история `main` не переписывалась.

## Реализовано в рабочей ветке

- CT остаётся единственным владельцем WebServer, авторизации и проверки web session.
- Добавлен статический hook `appRegisterWebRoutes()`; standalone binding реализует пустой hook.
- APPLICATION регистрирует защищённые маршруты через CT API из `ct_app_web_routes.h`; реализация CT helpers вынесена в `ct_app_web_routes_impl.h`.
- APPLICATION не получает WebServer object, upload object или внутреннее состояние CT.
- Удалены из CT ScalePrinter-specific страницы, маршруты, обработчики каталога/шаблонов/предпросмотра/веса и upload semantics.
- Upload transport оставлен универсальным: события START/WRITE/FINISH/ABORT и непрозрачный APPLICATION-owned `context`.
- Web action оставлен bounded mailbox с непрозрачными для CT именем, payload, response type и response bytes.
- CT standalone binding не содержит ScalePrinter symbols; текущий APPLICATION остаётся один, без dynamic registry, plugin manager или дополнительных задач.
- Снимок веса и его синхронизация принадлежат ScalePrinter.
- Протоколы весов, печати и проверенные последовательности обмена не менялись.

## Проверки

Все обязательные CI проверки для точной пары исходников прошли:

- CT native tests: PASS, run [48522058072](https://github.com/igor365days/CT/actions/runs/48522058072). Выполнены lifecycle, storage, web-action, file-upload, UART и TCP native tests.
- Standalone CT firmware: PASS для ESP32-C3 и Classic ESP32, тот же run [48522058072](https://github.com/igor365days/CT/actions/runs/48522058072).
- CT + ScalePrinter integration: PASS для ESP32-C3 и Classic ESP32, run [48522058146](https://github.com/igor365days/CT/actions/runs/48522058146).
- ScalePrinter native tests: PASS, run [48521786132](https://github.com/igor365days/ScalePrinter/actions/runs/48521786132).

Точная интеграционная пара, записанная в build logs:

- CT: `3b748bd0f76477446e6c54437d8b8adc8fdcd07c`
- ScalePrinter: `b47c25de20e856d3bb86a15aa4347b8325292f25`

Build profile: Espressif Arduino core `3.3.12`, `PartitionScheme=min_spiffs`, FQBN `esp32:esp32:esp32` и `esp32:esp32:esp32c3`.

## Flash и Static RAM

Сравнение с предыдущим успешным интеграционным baseline run `48314142958` (CT `b1cf8c0a3376c4670795b30e160a620c91dcdd30`, ScalePrinter `77ece39c3cc17b8fb741ca2b897f47242f0cc30d`). Target, core 3.3.12 и partition profile совпадают.

| Плата | Baseline Flash | Текущий Flash | Δ Flash | Baseline Global RAM | Текущий Global RAM | Δ RAM |
|---|---:|---:|---:|---:|---:|---:|
| Classic ESP32 | 1,252,064 B | 1,253,184 B | +1,120 B | 64,376 B | 64,208 B | −168 B |
| ESP32-C3 | 1,351,061 B | 1,352,871 B | +1,810 B | 54,776 B | 54,600 B | −176 B |

Текущая standalone CT сборка:

| Плата | Flash | Global RAM |
|---|---:|---:|
| Classic ESP32 | 1,134,576 B | 50,072 B |
| ESP32-C3 | 1,221,071 B | 40,488 B |

Web action storage: CT mailbox 516 B + APPLICATION transfer copy 516 B = 1,032 B вместо прежнего CT response buffer 1,200 B. Transfer copy статический, чтобы не занимать HTTP task stack. Indexed product/template records передаются частями до 512 B; template chunk reader использует существующий parser record, не добавляя второй record-sized buffer. Для шаблонной записи это означает повторный проход парсера на следующий chunk — ограниченный CPU/FS tradeoff ради экономии RAM. Новые tasks, timers и polling не добавлены.

## Ограничения и оставшиеся проверки

- Flash и Global RAM — build-time показатели, не runtime Heap measurements.
- Runtime free Heap, largest block, task stack high-water и CPU на устройстве не измерялись.
- Физические испытания ESP32-C3/Classic, OTA, сетевых сценариев, весов и принтера не выполнялись; CI подтверждает компиляцию, а не работу на реальном оборудовании.
- В логах остались прежние предупреждения о deprecated `volatile ++`; такие же предупреждения есть в baseline. Ошибок компиляции/линковки в финальных runs нет.
- `main` пока сохраняет прежнее состояние до отдельного review/merge PR; standalone fix подтверждён именно в рабочей ветке.

## Исправления по дополнительному review

- В публичный CT web API добавлен `commonWebAbortResponse()`. Реализация CT закрывает текущий `server.client()` через `stop()`. APPLICATION вызывает helper только после начала fixed-length ответа, если не удалось получить или проверить следующий chunk. Обычный `sendContent(nullptr, 0)` при таком отказе не вызывается, поэтому клиент видит незавершённый ответ вместо ложного успешного HTTP body.
- Upload transport получил двухбайтовый `CommonAppFileUploadAbortLatch` (opaque context + pending flag). При отказе прямой отправки ABORT CT ставит cleanup в latch. `commonTakeApplicationFileUpload()` сначала отдаёт deferred ABORT, затем обычное mailbox событие; обработка выполняется тем же APPLICATION worker loop.
- При отказе START, WRITE или FINISH CT пытается отправить ABORT. Отказ ABORT не теряет запрос на очистку: latch остаётся до следующего прохода существующего worker. При worker restart in-RAM latch сохраняется; после полного reboot APPLICATION удаляет фиксированные временные файлы и восстанавливает catalog backups.
- Не добавлялись задачи, таймеры, очереди, постоянный polling или новые динамические буферы. CT остаётся единственным владельцем WebServer и TCP client; APPLICATION получает только публичный helper.

CT native tests: PASS, run [48532606637](https://github.com/igor365days/CT/actions/runs/48532606637), CT head `5023b0244a0d7c9888756cf7c501a8723c233b82`. Standalone CT builds: PASS для ESP32-C3 и Classic ESP32 в том же run.

ScalePrinter native tests: PASS, run [48532480436](https://github.com/igor365days/ScalePrinter/actions/runs/48532480436), source head `10db896dd829f97c525b005c94d898b75b9c58b1`; повторная проверка на documentation head также PASS, run [48532915525](https://github.com/igor365days/ScalePrinter/actions/runs/48532915525).

Интеграционная сборка точной пары CT `b102f9628a78b5559c2ef542b4d28ae63eb436df` + ScalePrinter `10db896dd829f97c525b005c94d898b75b9c58b1`: PASS для обеих плат, run [48532606660](https://github.com/igor365days/CT/actions/runs/48532606660).

Сборочный профиль: Espressif Arduino core 3.3.12, partition `min_spiffs`. Flash и Global RAM — результаты компиляции, не runtime heap.

| Target | Standalone CT Flash | Standalone CT Global RAM | CT + ScalePrinter Flash | CT + ScalePrinter Global RAM |
|---|---:|---:|---:|---:|
| ESP32-C3 | 1,221,091 B | 40,488 B | 1,353,457 B | 54,608 B |
| Classic ESP32 | 1,134,584 B | 50,072 B | 1,253,736 B | 64,208 B |

Сравнение интеграционной сборки с предыдущей проверенной парой (run `48522897801`, CT `3324ea029a7a17a5c20e4453d17f5210866736e6`, ScalePrinter `8c33ec589015530755bfcfcb3e743a180154a2c1`):

| Target | Baseline Flash | Current Flash | Δ Flash | Baseline Global RAM | Current Global RAM | Δ Global RAM |
|---|---:|---:|---:|---:|---:|---:|
| ESP32-C3 | 1,352,871 B | 1,353,457 B | +586 B | 54,600 B | 54,608 B | +8 B |
| Classic ESP32 | 1,253,184 B | 1,253,736 B | +552 B | 64,208 B | 64,208 B | 0 B |

Ресурсная оценка: deferred-abort latch занимает 2 байта статической памяти; новых задач, очередей, динамических буферов и фонового polling нет. APPLICATION startup использует локальный upload descriptor (около 84 байт на 32-битной ESP32 ABI) на стеке только во время recovery. Общий Global RAM прирост интеграционной прошивки относительно baseline — 8 байт на C3 и 0 байт на Classic. Runtime free heap, largest block, stack high-water и CPU не измерялись.

Компилятор по-прежнему сообщает deprecated-volatile-increment warnings в существующих участках CT и ScalePrinter parser; сборки завершаются успешно. Новых runtime-измерений или физического подтверждения эти CI-проверки не дают.

## Следующий шаг

Review PR #2 и последующие физические испытания на обеих платах с текущим ScalePrinter сценарием. До отдельного решения пользователя PR не объединять.
