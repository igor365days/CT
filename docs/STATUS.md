# CT — текущий статус

Дата фиксации: 2026-12-10. Источник: текущая ветка `main`, commits и GitHub Actions.

## Репозиторий
- Repository: `igor365days/CT`
- Branch: `main`
- HEAD на момент проверки: `223d6e2f97b923461b7d80bcf8d9c1a765f225bc`
- Код платформы: `projects/ct_transition_v0_1/`
- Native tests: `tests/native/` и `projects/ct_transition_v0_1/tests/`

## Что уже имеется
- Перенесён снимок COMMON/CT из CT-Modular; исходная Git-история не переносилась.
- Реализованы platform lifecycle/runtime control и APPLICATION worker.
- Есть общие API/сервисы для UART, TCP, storage, file upload, web actions и другие механизмы.
- Есть native tests и workflows standalone CT и CT + ScalePrinter.
- Есть ресурсная on-demand диагностика; документированные аппаратные замеры относятся к двум конкретным протестированным платам и не являются универсальными нормативами.
- Добавлены инструкции ChatGPT Project и проектный контекст.

## Последние подтверждённые CI результаты
- Native COMMON tests в CT platform validation: PASS.
- Standalone CT firmware build (ESP32-C3 и Classic ESP32): FAIL. Линковщик сообщает undefined references: `appScaleProfilesPage()`, `appSettingsPage()`, `appTemplateBuilderPage()`. Это означает, что standalone CT пока зависит от прикладных страниц.
- CT + ScalePrinter integration build: PASS для ESP32-C3 и Classic ESP32, run `48314142958`.
- Это результаты запуска от 2026-12-09; после них новых проверок в изученной истории не обнаружено.
- Физическая проверка оборудования данным CI не подтверждается.

## Известные проблемы / ограничения
1. Устранить зависимость COMMON от ScalePrinter-specific web handlers; CT должен собираться независимо от выбранного APPLICATION.
2. Интеграционный workflow checkout'ит ScalePrinter по `main`; точный SHA записывается в summary, но не задаётся как вход сборки. Для воспроизводимой сборки необходимо выбирать/фиксировать revision CT и APPLICATION.
3. Текущая реализация имеет один APPLICATION worker и один выбранный основной APPLICATION в firmware. Многоприложенческая работа на одном контроллере — не реализована и требует отдельного обоснования/дизайна при появлении реального сценария.
4. Нельзя считать существующие описания API полной реализацией: проверять фактические сигнатуры в исходниках и bindings.

## Следующий приоритет
Исправить standalone build boundary (общие маршруты должны вызывать нейтральные CT hooks/default handlers, а application routes — подключаться через публичный binding/registry, без ScalePrinter символов в CT). Затем добиться PASS standalone CI на обеих платах и повторить integration CI. После этого сформировать resource build baseline по каждой плате.

## Проверка
- Standalone CT validation: https://github.com/igor365days/CT/actions/runs/48313992339
- CT + ScalePrinter integration: https://github.com/igor365days/CT/actions/runs/48314142958
