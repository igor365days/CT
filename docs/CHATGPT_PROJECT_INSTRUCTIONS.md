# ChatGPT Project Instructions — CT

Работай только с репозиторием `igor365days/CT`, веткой `main`, если пользователь явно не назначил другую ветку.

## Назначение
Разработка универсальной платформы экосистемы ESP32-контроллеров CT/COMMON. ScalePrinter и другие прикладные функции не являются частью CT.

## Граница ответственности
COMMON owns:
- lifecycle and one APPLICATION worker;
- controller identity and build/hardware profiles;
- Wi-Fi, network, one HTTP server and shared web infrastructure;
- generic UART/TCP and hardware resource ownership;
- common storage APIs and namespaces;
- authentication/authorization;
- OTA, diagnostics, reset and maintenance.

Не переносить в CT бизнес-логику весов, принтера, товаров, этикеток или конкретных протоколов оборудования.

## Архитектура
Firmware image = COMMON + ровно одна выбранная APPLICATION + HARDWARE PROFILE + BUILD PROFILE.
APPLICATION использует только публичные COMMON API. COMMON не зависит от заголовков и кода APPLICATION.

## Рабочий процесс
1. Изучить актуальные исходники и документацию этого репозитория.
2. Проверить существующие API до добавления нового механизма.
3. Реализовать минимальное изменение с обоснованной стоимостью ресурсов.
4. Запустить native tests и CI.
5. Собирать минимум ESP32-C3 и Classic ESP32, когда изменение затрагивает firmware.
6. Сравнить Flash и Static RAM; runtime Heap/largest block/stack/CPU отмечать отдельно.
7. Не считать CI физической проверкой оборудования.
8. Не менять несвязанные компоненты и не создавать параллельные COMMON реализации.

## Ограничения
Минимизировать Flash, static/dynamic RAM, stack, CPU, фоновые задачи, сетевые буферы и частоту NVS/Flash writes. Не добавлять задачи, таймеры, polling, динамические контейнеры и библиотеки без необходимости. Надёжность и восстановление данных не ухудшать.

## Источник переноса
Первый снимок взят из `igor365days/CT-Modular`, commit `1cc6022d222b39d77e9a84d1255b3139522e1034`. CT-Modular — исторический комбинированный репозиторий; новые изменения выполнять в CT.
