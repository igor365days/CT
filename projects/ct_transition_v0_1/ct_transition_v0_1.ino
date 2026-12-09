// ============================================================
// COMMON v0.42 WIFI - TECHNICAL STABILIZATION
// Wi-Fi-only technical stabilization baseline derived from optimized COMMON v0.41 WIFI.
// Bluetooth Classic implementation and lifecycle calls are excluded.
// Wi-Fi, web server, configuration, recovery and OTA logic are preserved.
// ============================================================

// ============================================================
// ESP32 CONTROLLER PLATFORM
// COMMON v0.42 WIFI - TECHNICAL STABILIZATION
// APPLICATION: ScalePrinter v0.1.0-dev (UART bring-up)
//
// Target boards: ESP32-C3 and classic ESP32 DevKit 30-pin
// Arduino IDE 2.3.10
//
// COMMON:
// - Device ID
// - Serial Number
// - Device Name
// - Controller Type
// - Wi-Fi
// - Wi-Fi scan
// - DHCP / Static IP
// - Setup AP
// - Recovery AP
// - COMMON NVS
// - Web Server
// - Web authentication
// - Service authentication
// - Service / Reset
//
// APPLICATION:
// - device-specific functionality
// ============================================================


// ============================================================
// COMMON — LIBRARIES
// ============================================================

#include <WiFi.h>
#include <WebServer.h>
#include <Preferences.h>
#include <Update.h>
#include <esp_system.h>
#include <string.h>
#include <stdio.h>
#include <stdlib.h>
#include <string>
#include <freertos/FreeRTOS.h>
#include <freertos/task.h>
#include <freertos/queue.h>

// COMMON-owned generic logical UART service and target pin mapping.
#include "ct_build_info.h"
#include "ct_uart_service.h"
#include "ct_tcp_service.h"
#include "ct_app_storage.h"
#include "ct_app_file_storage.h"
#include "ct_app_web_action_contract.h"
#include "ct_app_file_upload_contract.h"
// Large, immutable UI translation engine is stored in flash and streamed to clients.
// Shared interface stylesheet stored in flash.
static const char COMMON_UI_CSS[] PROGMEM = R"COMMONCSS(body{font-family:Arial,sans-serif;background:#f2f2f2;margin:0;padding:0 12px 12px;}.container{max-width:700px;margin:0 auto;background:white;padding:14px;border-radius:8px;}h1{margin-top:0;margin-bottom:12px;font-size:1.35em;}.topbar{position:sticky;top:0;z-index:1000;display:flex;flex-direction:column;gap:7px;margin:0 -14px 12px -14px;padding:8px 14px;background:white;border-radius:8px 8px 0 0;box-sizing:border-box;}.header-title{display:flex;align-items:baseline;flex-wrap:wrap;gap:8px;font-size:.95em;line-height:1.3;color:#172033;font-weight:600;}.header-title .app-info{font-weight:normal;color:#5b6472;}.common-heap{font:11px Arial,sans-serif;color:#64748b;line-height:1.2;}.header-controls{display:flex;align-items:center;gap:6px;width:100%;min-width:0;}nav{display:flex;align-items:center;gap:6px;flex:0 1 auto;min-width:0;margin:0;}nav a{display:block;flex:0 1 auto;text-align:center;text-decoration:none;font-weight:500;font-size:.88em;line-height:1.2;padding:6px 9px;border:1px solid #d7dde5;border-radius:6px;background:#f8fafc;color:#263244;margin:0;white-space:nowrap;}nav a.active{background:#e8edf5;border-color:#cbd5e1;color:#172033;}.dashboard{display:grid;grid-template-columns:repeat(2,minmax(0,1fr));gap:8px;margin-top:10px;}.dashcard{display:block;min-height:58px;padding:10px;border:1px solid #d8dee8;border-radius:7px;text-decoration:none;color:#172033;background:#fff;box-sizing:border-box;}.dashcard strong{display:block;margin-bottom:4px;font-size:.95em;}.dashcard span{display:block;color:#5b6472;font-size:.86em;line-height:1.3;}.home-info{padding:7px 9px;font-size:13px;line-height:1.25;}.home-info-grid{display:grid;grid-template-columns:minmax(0,1fr) minmax(0,1fr);gap:4px 18px;}.home-info-col{min-width:0;}.home-info-col .status-good{font-size:inherit;}.language-form{display:flex;align-items:center;justify-content:flex-end;gap:5px;margin:0 0 0 auto;flex:0 0 auto;}.language-form label{display:block;margin:0;white-space:nowrap;font-size:.82em;color:#5b6472;}.language-form select{width:auto;max-width:120px;min-width:0;margin:0;padding:5px 6px;font-size:.85em;}@media(max-width:560px){body{padding:0 8px 8px}.container{padding:10px}.dashboard{grid-template-columns:1fr}.home-info-grid{grid-template-columns:1fr;gap:4px}.topbar{margin:0 -10px 10px -10px;padding:7px 10px}.header-controls{flex-wrap:wrap}.language-form{margin-left:auto}.language-form label{display:none}nav{gap:5px}nav a{padding:6px 7px;font-size:.82em;white-space:normal}.header-title{font-size:.9em}}label{display:block;margin-top:12px;}input,select{width:100%;box-sizing:border-box;padding:7px;margin-top:5px;}button{padding:8px 14px;margin-top:12px;}.info{background:#eee;padding:9px;margin:7px 0;border-radius:5px;}.button{display:inline-flex;align-items:center;justify-content:center;box-sizing:border-box;padding:7px 11px;border:1px solid #d7dde5;border-radius:6px;background:#f8fafc;color:#263244;text-decoration:none;font:inherit;font-size:.88em;font-weight:500;line-height:1.25;text-align:center;cursor:pointer;min-height:34px;}.button:hover{background:#e8edf5;border-color:#cbd5e1;}button{box-sizing:border-box;padding:7px 11px;margin-top:8px;border:1px solid #d7dde5;border-radius:6px;background:#f8fafc;color:#263244;font:inherit;font-size:.88em;font-weight:500;line-height:1.25;min-height:34px;cursor:pointer;}button:hover:not(:disabled){background:#e8edf5;border-color:#cbd5e1;}button:disabled{opacity:.55;cursor:default;}.profile-card{background:#f8fafc;border:1px solid #d8dee8;border-radius:7px;padding:10px;margin:9px 0;}.profile-title{font-size:1.02em;font-weight:600;line-height:1.3;color:#172033;margin-bottom:4px;}.profile-meta{font-size:.86em;line-height:1.4;color:#5b6472;margin:2px 0;}.profile-actions{display:flex;gap:7px;flex-wrap:wrap;margin-top:9px;align-items:center;}.form-actions{display:flex;gap:8px;align-items:center;flex-wrap:wrap;margin-top:12px;}.form-actions button{margin-top:0;}.form-actions .button{min-width:82px;}.network-page-title{font-size:1.16em;line-height:1.25;margin-bottom:8px;font-weight:600;}.maintenance-page>.network-page-title{margin:2px 0 12px;}.maintenance-section{margin:0 0 12px;padding:10px;background:#f8fafc;border:1px solid #d8dee8;border-radius:7px;}.maintenance-section h2{font-size:1.02em;line-height:1.3;margin:0 0 7px;color:#172033;}.maintenance-section p{font-size:.9em;line-height:1.4;color:#475569;margin:0 0 8px;}.maintenance-section button{margin-top:2px;}.status-info-grid{display:grid;grid-template-columns:repeat(2,minmax(0,1fr));gap:4px 18px;}.status-info-grid>div{min-width:0;font-size:13px;line-height:1.3;overflow-wrap:anywhere;}.status-info-grid b{color:#263244;}@media(max-width:560px){.status-info-grid{grid-template-columns:1fr;gap:4px;}}.page-intro{font-size:.84em;color:#5b6472;margin:0 0 8px;}.profile-title{font-size:.96em;font-weight:600;line-height:1.25;color:#172033;margin-bottom:3px;}form label{font-size:.86em;color:#263244;margin-top:8px;}form input,form select{font-size:.88em;border:1px solid #cbd5e1;border-radius:5px;background:#fff;}form input:focus,form select:focus{outline:2px solid #dbeafe;border-color:#94a3b8;}.network-info{padding:7px 9px;font-size:13px;line-height:1.25;margin:7px 0;}.network-info h2{font-size:1em;line-height:1.25;margin:0 0 5px;font-weight:600;}.network-info-grid{display:grid;grid-template-columns:repeat(3,minmax(0,1fr));gap:4px 18px;}.network-info small{font-size:inherit;color:#5b6472;}.network-info p{margin:5px 0 0;}.network-form-grid{display:grid;grid-template-columns:repeat(2,minmax(0,1fr));gap:0 14px;}.network-form-grid .field{min-width:0;}.show-password,.inline-checkbox{display:flex;align-items:center;justify-content:flex-start;gap:6px;font-size:.86em;margin-top:5px!important;line-height:1.25;}.show-password input,.inline-checkbox input{flex:0 0 auto;width:auto;margin:0;padding:0;}.profile-actions .button,.profile-actions button{min-height:34px;margin:0;vertical-align:middle;}.profile-actions form{display:flex;align-items:center;margin:0;}.network-subheading{font-size:1.05em;line-height:1.25;margin:14px 0 5px;font-weight:600;color:#172033;}.network-form-grid .field label{margin-top:6px;}.network-form-grid .field input,.network-form-grid .field select{margin-top:3px;}.network-form-grid label{display:block;margin-top:8px;}.network-form-grid input,.network-form-grid select{width:100%;}@media(max-width:560px){.network-form-grid{grid-template-columns:1fr;gap:0;}}@media(max-width:560px){.network-info-grid{grid-template-columns:repeat(2,minmax(0,1fr));gap:4px 10px;}}.network-profile-link{margin:7px 0;}.profile-active{color:#187a35;font-weight:bold;}.profile-delete-form{margin:0;}.network-actions-grid{display:grid;grid-template-columns:repeat(auto-fit,minmax(230px,1fr));gap:8px;margin-top:10px;}.network-actions-grid .button{display:block;width:100%;}.warning{background:#fff0c2;padding:9px;margin:7px 0;border-radius:5px;}.scan{background:#eef5ff;padding:9px;margin:7px 0;border-radius:5px;}.wifi-scan-status{margin-top:8px;font-weight:bold;}.wifi-replace-card{display:flex;align-items:flex-start;gap:10px;margin:8px 0;padding:10px;border:1px solid #d4dce8;border-radius:6px;}.wifi-replace-radio{width:auto;margin-top:4px;} .network-replace-actions{display:flex;gap:8px;flex-wrap:wrap;margin-top:14px;}.checkbox-inline-control{width:auto;margin:0 6px 0 0;} .port-forward-warning{margin-top:6px;padding:7px;font-size:.86em;}.service-modal-overlay{display:none;position:fixed;inset:0;background:rgba(0,0,0,.45);z-index:9999;align-items:center;justify-content:center;}.service-modal-panel{background:white;padding:20px;border-radius:8px;max-width:420px;width:90%;}.service-modal-actions{margin-top:15px;}.security-service-form{margin-top:20px;}.ota-status{display:none;}.ota-progress{display:none;width:100%;height:24px;})COMMONCSS";

static const char COMMON_UI_JS[] PROGMEM = R"COMMONUI(
const D={
'Системные настройки и обслуживание контроллера.':['System settings and controller maintenance.','Системні налаштування та обслуговування контролера.','Системные настройки и обслуживание контроллера.'],
'Wi-Fi подключён':['Wi-Fi connected','Wi-Fi підключено','Wi-Fi подключён'],
'не подключён':['not connected','не підключено','не подключён'],
'не подключен':['not connected','не підключено','не подключен'],
'Точка доступа:':['Access point:','Точка доступу:','Точка доступа:'],
'IP точки доступа:':['Access point IP:','IP точки доступу:','IP точки доступа:'],
'Wi-Fi, DHCP, IP-адрес, шлюз и DNS':['Wi-Fi, DHCP, IP address, gateway and DNS','Wi-Fi, DHCP, IP-адреса, шлюз і DNS','Wi-Fi, DHCP, IP-адрес, шлюз и DNS'],
'Идентификация':['Identity','Ідентифікація','Идентификация'],
'Имя, серийный номер и тип контроллера':['Name, serial number and controller type','Ім’я, серійний номер і тип контролера','Имя, серийный номер и тип контроллера'],
'Пароль администратора и сервисный пароль':['Administrator and service passwords','Пароль адміністратора та сервісний пароль','Пароль администратора и сервисный пароль'],
'Состояние':['Status','Стан','Состояние'],
'Сетевая информация и диагностика контроллера':['Network information and controller diagnostics','Мережева інформація та діагностика контролера','Сетевая информация и диагностика контроллера'],
'Обновление':['Updates','Оновлення','Обновление'],
'Обновление прошивки через OTA':['Firmware update via OTA','Оновлення прошивки через OTA','Обновление прошивки через OTA'],
'Перезагрузка и сброс настроек':['Restart and reset settings','Перезапуск і скидання налаштувань','Перезагрузка и сброс настроек'],
'Состояние контроллера':['Controller status','Стан контролера','Состояние контроллера'],
'← Вернуться в COMMON':['← Back to COMMON','← Повернутися до COMMON','← Вернуться в COMMON'],
'Версия COMMON:':['COMMON version:','Версія COMMON:','Версия COMMON:'],
'Режим:':['Mode:','Режим:','Режим:'],
'Настройка COMMON:':['COMMON setup:','Налаштування COMMON:','Настройка COMMON:'],
'завершена':['complete','завершено','завершена'],
'не завершена':['incomplete','не завершено','не завершена'],
'Device ID:':['Device ID:','Device ID:','Device ID:'],
'Serial Number:':['Serial Number:','Серійний номер:','Серийный номер:'],
'не задан':['not set','не задано','не задан'],
'Имя:':['Name:','Ім’я:','Имя:'],
'Тип контроллера:':['Controller type:','Тип контролера:','Тип контроллера:'],
'Сеть':['Network','Мережа','Сеть'],
'Состояние: подключён':['Status: connected','Стан: підключено','Состояние: подключён'],
'Состояние: подключен':['Status: connected','Стан: підключено','Состояние: подключен'],
'Маска:':['Subnet mask:','Маска підмережі:','Маска:'],
'Шлюз:':['Gateway:','Шлюз:','Шлюз:'],
'DNS:':['DNS:','DNS:','DNS:'],
'Состояние: нет подключения к Wi-Fi':['Status: not connected to Wi-Fi','Стан: немає підключення до Wi-Fi','Состояние: нет подключения к Wi-Fi'],
'Открыть настройки сети':['Open network settings','Відкрити налаштування мережі','Открыть настройки сети'],
'Контроллер работает через точку доступа настройки.':['Controller is using the setup access point.','Контролер працює через точку доступу налаштування.','Контроллер работает через точку доступа настройки.'],
'Пароль:':['Password:','Пароль:','Пароль:'],
'Доступные Wi-Fi сети':['Available Wi-Fi networks','Доступні мережі Wi-Fi','Доступные Wi-Fi сети'],
'Обновить список':['Refresh list','Оновити список','Обновить список'],
'Сканирование...':['Scanning...','Сканування...','Сканирование...'],
'Идёт сканирование Wi-Fi сетей...':['Scanning for Wi-Fi networks...','Виконується пошук мереж Wi-Fi...','Идёт сканирование Wi-Fi сетей...'],
'Выберите сеть':['Select a network','Виберіть мережу','Выберите сеть'],
'-- выбрать сеть --':['-- select a network --','-- виберіть мережу --','-- выбрать сеть --'],
'(скрытая сеть)':['(hidden network)','(прихована мережа)','(скрытая сеть)'],
'Список ещё не обновлялся.':['The list has not been refreshed yet.','Список ще не оновлювався.','Список ещё не обновлялся.'],
'Выбранный Wi-Fi SSID':['Selected Wi-Fi SSID','Вибраний SSID Wi-Fi','Выбранный Wi-Fi SSID'],
'Выберите сеть выше':['Select a network above','Виберіть мережу вище','Выберите сеть выше'],
'Безопасность выбранной сети':['Selected network security','Захист вибраної мережі','Безопасность выбранной сети'],
'Не определена':['Not determined','Не визначено','Не определена'],
'SSID вручную':['Manual SSID','SSID вручну','SSID вручную'],
'Для скрытой сети':['For a hidden network','Для прихованої мережі','Для скрытой сети'],
'Wi-Fi password':['Wi-Fi password','Пароль Wi-Fi','Пароль Wi-Fi'],
'Показать пароль':['Show password','Показати пароль','Показать пароль'],
'Получение IP':['IP assignment','Отримання IP','Получение IP'],
'Статический IP':['Static IP','Статична IP-адреса','Статический IP'],
'Маска':['Subnet mask','Маска підмережі','Маска'],
'Внешний доступ':['External access','Зовнішній доступ','Внешний доступ'],
'Доступ через проброс порта':['Access via port forwarding','Доступ через перенаправлення порту','Доступ через проброс порта'],
'Внешний IP':['External IP','Зовнішня IP-адреса','Внешний IP'],
'например, 172.17.12.110':['e.g. 172.17.12.110','наприклад, 172.17.12.110','например, 172.17.12.110'],
'Внешний порт':['External port','Зовнішній порт','Внешний порт'],
'например, 9080':['e.g. 9080','наприклад, 9080','например, 9080'],
'Внимание: контроллер будет доступен через проброс порта.':['Warning: the controller will be accessible through port forwarding.','Увага: контролер буде доступний через перенаправлення порту.','Внимание: контроллер будет доступен через проброс порта.'],
'Сохранить и Подключиться':['Save and connect','Зберегти та підключитися','Сохранить и подключиться'],
'Текущее состояние:':['Current status:','Поточний стан:','Текущее состояние:'],
'Wi-Fi не подключен':['Wi-Fi not connected','Wi-Fi не підключено','Wi-Fi не подключен'],
'Ошибка':['Error','Помилка','Ошибка'],
'Для внешнего доступа укажите корректный IP и порт.':['Enter a valid IP and port for external access.','Для зовнішнього доступу вкажіть правильні IP і порт.','Для внешнего доступа укажите корректный IP и порт.'],
'Вернуться к настройкам сети':['Return to network settings','Повернутися до налаштувань мережі','Вернуться к настройкам сети'],
'Wi-Fi подключен':['Wi-Fi connected','Wi-Fi підключено','Wi-Fi подключен'],
'Wi-Fi не подключён':['Wi-Fi not connected','Wi-Fi не підключено','Wi-Fi не подключён'],
'Новая конфигурация сохранена. Контроллер будет перезапущен через 3 секунды.':['New configuration saved. The controller will restart in 3 seconds.','Нову конфігурацію збережено. Контролер перезапуститься за 3 секунди.','Новая конфигурация сохранена. Контроллер будет перезапущен через 3 секунды.'],
'После перезапуска:':['After restart:','Після перезапуску:','После перезапуска:'],
'Старый адрес 192.168.4.1 после смены сети использоваться не будет.':['The old address 192.168.4.1 will no longer be used after changing the network.','Стара адреса 192.168.4.1 після зміни мережі більше не використовуватиметься.','Старый адрес 192.168.4.1 после смены сети использоваться не будет.'],
'Ошибка подключения':['Connection error','Помилка підключення','Ошибка подключения'],
'Новая конфигурация не сохраняли. Предыдущая рабочая конфигурация сохранена.':['The new configuration was not saved. The previous working configuration has been preserved.','Нову конфігурацію не збережено. Попередню робочу конфігурацію збережено.','Новую конфигурацию не сохраняли. Предыдущая рабочая конфигурация сохранена.'],
'Сеть сохранена':['Network saved','Мережу збережено','Сеть сохранена'],
'Настройки сохранены':['Settings saved','Налаштування збережено','Настройки сохранены'],
'Контроллер будет перезапущен для подключения к новой сети.':['The controller will restart to connect to the new network.','Контролер перезапуститься для підключення до нової мережі.','Контроллер будет перезапущен для подключения к новой сети.'],
'После подключения IP-адрес и параметры соединения будут выведены в Serial Monitor.':['After connection, the IP address and connection details will be shown in Serial Monitor.','Після підключення IP-адресу та параметри з’єднання буде показано в Serial Monitor.','После подключения IP-адрес и параметры соединения будут выведены в Serial Monitor.'],
'Устройство':['Device','Пристрій','Устройство'],
'Сохранить':['Save','Зберегти','Сохранить'],
'Сохранено':['Saved','Збережено','Сохранено'],
'Вернуться':['Back','Назад','Вернуться'],
'Пароль должен содержать не менее 4 символов.':['The password must contain at least 4 characters.','Пароль має містити щонайменше 4 символи.','Пароль должен содержать не менее 4 символов.'],
'Пароли не совпадают.':['Passwords do not match.','Паролі не збігаються.','Пароли не совпадают.'],
'Пароль изменён':['Password changed','Пароль змінено','Пароль изменён'],
'Пароль администратора изменён':['Administrator password changed','Пароль адміністратора змінено','Пароль администратора изменён'],
'Новый пароль будет использоваться при следующем запросе авторизации.':['The new password will be used at the next authentication request.','Новий пароль буде використано під час наступного запиту авторизації.','Новый пароль будет использоваться при следующем запросе авторизации.'],
'Вернуться в раздел Безопасность':['Back to Service','Повернутися до сервісу','Вернуться в раздел Безопасность'],
'Неверный сервисный пароль.':['Incorrect service password.','Неправильний сервісний пароль.','Неверный сервисный пароль.'],
'Сервисный пароль изменён':['Service password changed','Сервісний пароль змінено','Сервисный пароль изменён'],
'Сервис':['Service','Сервіс','Сервис'],
'Обновление прошивки':['Firmware update','Оновлення прошивки','Обновление прошивки'],
'Загрузка новой прошивки через текущий веб-интерфейс.':['Upload new firmware through the current web interface.','Завантаження нової прошивки через поточний вебінтерфейс.','Загрузка новой прошивки через текущий веб-интерфейс.'],
'Требуется файл .bin, экспортированный Arduino IDE.':['A .bin file exported by Arduino IDE is required.','Потрібен файл .bin, експортований з Arduino IDE.','Требуется файл .bin, экспортированный Arduino IDE.'],
'Обслуживание':['Maintenance','Обслуговування','Обслуживание'],
'Перезапуск':['Restart','Перезапуск','Перезапуск'],
'Перезапустить':['Restart now','Перезапустити','Перезапустить'],
'Сброс настроек?':['Reset settings?','Скинути налаштування?','Сбросить настройки?'],
'Выполнить Factory Reset?':['Perform factory reset?','Виконати скидання до заводських налаштувань?','Выполнить Factory Reset?'],
'Безопасность':['Security','Безпека','Безопасность'],
'Web-пароль используется для входа в Web-интерфейс.':['The web password is used to sign in to the web interface.','Вебпароль використовується для входу до вебінтерфейсу.','Web-пароль используется для входа в Web-интерфейс.'],
'Сервисный пароль требуется для смены Wi-Fi и операций сброса.':['The service password is required to change Wi-Fi settings and reset options.','Сервісний пароль потрібен для зміни Wi-Fi та скидання налаштувань.','Сервисный пароль требуется для смены Wi-Fi и операций сброса.'],
'Новый пароль администратора':['New administrator password','Новий пароль адміністратора','Новый пароль администратора'],
'Повторите пароль администратора':['Confirm administrator password','Повторіть пароль адміністратора','Повторите пароль администратора'],
'Изменить пароль администратора':['Change administrator password','Змінити пароль адміністратора','Изменить пароль администратора'],
'Текущий сервисный пароль':['Current service password','Поточний сервісний пароль','Текущий сервисный пароль'],
'Новый сервисный пароль':['New service password','Новий сервісний пароль','Новый сервисный пароль'],
'Повторите сервисный пароль':['Confirm service password','Повторіть сервісний пароль','Повторите сервисный пароль'],
'Изменить сервисный пароль':['Change service password','Змінити сервісний пароль','Изменить сервисный пароль'],
'Подтвердить':['Confirm','Підтвердити','Подтвердить'],
'Отмена':['Cancel','Скасувати','Отмена'],
'Настройки сброшены':['Settings reset','Налаштування скинуто','Настройки сброшены'],
'Контроллер будет перезапущен и перейдет в режим первоначальной настройки.':['The controller will restart and enter initial setup mode.','Контролер перезапуститься та перейде в режим початкового налаштування.','Контроллер будет перезапущен и перейдет в режим первоначальной настройки.'],
'После перезапуска подключитесь к Wi-Fi сети контроллера и откройте:':['After restart, connect to the controller Wi-Fi network and open:','Після перезапуску підключіться до Wi-Fi мережі контролера та відкрийте:','После перезапуска подключитесь к Wi-Fi сети контроллера и откройте:'],
'Страница текущего подключения после сброса недоступна, поскольку сетевые настройки удаляются.':['The current connection page will be unavailable after reset because network settings are deleted.','Сторінка поточного підключення буде недоступна після скидання, оскільки мережеві налаштування видаляються.','Страница текущего подключения после сброса недоступна, поскольку сетевые настройки удаляются.'],
'Factory Reset выполнен':['Factory reset completed','Скидання до заводських налаштувань виконано','Factory Reset выполнен'],
'Контроллер перезапускается.':['Controller is restarting.','Контролер перезапускається.','Контроллер перезапускается.'],
'Страница автоматически обновится после восстановления контроллера.':['The page will refresh automatically when the controller is back online.','Сторінка автоматично оновиться після відновлення роботи контролера.','Страница автоматически обновится после восстановления контроллера.'],
'Прикладные функции конкретного контроллера.':['Functions specific to this controller.','Функції, специфічні для цього контролера.','Прикладные функции конкретного контроллера.'],
'Прикладной модуль пока не установлен.':['The application module is not installed yet.','Модуль застосунку ще не встановлено.','Прикладной модуль пока не установлен.'],
'Вход в контроллер':['Controller login','Вхід до контролера','Вход в контроллер'],
'Неверный пароль администратора.':['Incorrect administrator password.','Неправильний пароль адміністратора.','Неверный пароль администратора.'],
'Для доступа к веб-интерфейсу требуется пароль администратора.':['The administrator password is required to access the web interface.','Для доступу до вебінтерфейсу потрібен пароль адміністратора.','Для доступа к веб-интерфейсу требуется пароль администратора.'],
'Войти':['Sign in','Увійти','Войти'],
'Пароль администратора':['Administrator password','Пароль адміністратора','Пароль администратора'],
'Требуется сервисный пароль':['Service password required','Потрібен сервісний пароль','Требуется сервисный пароль'],
'Для выполнения этой операции требуется сервисный пароль.':['The service password is required for this operation.','Для виконання цієї операції потрібен сервісний пароль.','Для выполнения этой операции требуется сервисный пароль.']
,'Сервисная авторизация':['Service authentication','Сервісна авторизація','Сервисная авторизация']
,'Для выполнения этой операции требуется сервисный пароль.':['The service password is required for this operation.','Для виконання цієї операції потрібен сервісний пароль.','Для выполнения этой операции требуется сервисный пароль.']
,'Сканирование...':['Scanning...','Сканування...','Сканирование...']
,'selectedSecurityDisplay.value=option.dataset.security||\'Не определена\';':['selectedSecurityDisplay.value=option.dataset.security||\'Not determined\';','selectedSecurityDisplay.value=option.dataset.security||\'Не визначено\';','selectedSecurityDisplay.value=option.dataset.security||\'Не определена\';']
,'Показать пароль':['Show password','Показати пароль','Показать пароль']
,'Обновить список':['Refresh list','Оновити список','Обновить список']
,'Требуется файл .bin, экспортированный Arduino IDE.':['A .bin file exported by Arduino IDE is required.','Потрібен файл .bin, експортований з Arduino IDE.','Требуется файл .bin, экспортированный Arduino IDE.']
,'Текущая версия:':['Current version:','Поточна версія:','Текущая версия:']
,'нет подключения':['not connected','немає підключення','нет подключения']
,'Здесь загружается бинарный файл прошивки (.bin), созданный Arduino IDE.':['Upload the firmware binary (.bin) created by Arduino IDE here.','Тут завантажується бінарний файл прошивки (.bin), створений Arduino IDE.','Здесь загружается бинарный файл прошивки (.bin), созданный Arduino IDE.']
,'Не отключайте питание во время обновления.':['Do not disconnect power during the update.','Не вимикайте живлення під час оновлення.','Не отключайте питание во время обновления.']
,'Обновить прошивку':['Update firmware','Оновити прошивку','Обновить прошивку']
,'Подготовка...':['Preparing...','Підготовка...','Подготовка...']
,'Неверный файл. Требуется файл .bin.':['Invalid file. A .bin file is required.','Неправильний файл. Потрібен файл .bin.','Неверный файл. Требуется файл .bin.']
,'Загрузка OTA прервана.':['OTA upload interrupted.','Завантаження OTA перервано.','Загрузка OTA прервана.']
,'OTA обновление успешно завершено.':['OTA update completed successfully.','Оновлення OTA успішно завершено.','OTA обновление успешно завершено.']
,'Контроллер перезапускается...':['Controller is restarting...','Контролер перезапускається...','Контроллер перезапускается...']
,'Соединение с контроллером прервано. Проверьте состояние контроллера.':['Connection to the controller was interrupted. Check the controller status.','З’єднання з контролером перервано. Перевірте стан контролера.','Соединение с контроллером прервано. Проверьте состояние контроллера.']
,'Требуется авторизация Web.':['Web authentication is required.','Потрібна веб-авторизація.','Требуется авторизация Web.']
,'Ошибка записи OTA:':['OTA write error:','Помилка запису OTA:','Ошибка записи OTA:']
,'Загрузка OTA прервана.':['OTA upload interrupted.','Завантаження OTA перервано.','Загрузка OTA прервана.']
,'OTA обновление не выполнено.':['OTA update failed.','Оновлення OTA не виконано.','OTA обновление не выполнено.']
,'Вернуться к обновлению':['Return to firmware update','Повернутися до оновлення','Вернуться к обновлению']
,'Контроллер перезапускается.':['Controller is restarting.','Контролер перезапускається.','Контроллер перезапускается.']
,'Device Name':['Device Name','Назва пристрою','Имя устройства']
,'Controller Type':['Controller Type','Тип контролера','Тип контроллера']
,'Serial Number':['Serial Number','Серійний номер','Серийный номер']
,'Device ID':['Device ID','Ідентифікатор пристрою','Идентификатор устройства']
,'DHCP':['DHCP','DHCP','DHCP']
,'Open':['Open','Відкрита','Открытая']
,'SSID':['SSID','SSID','SSID']
,'IP':['IP','IP','IP']
,'dBm':['dBm','dBm','dBm']
,'Сохранить и Подключиться':['Save and connect','Зберегти та підключитися','Сохранить и подключиться']
,'Статический IP':['Static IP','Статична IP-адреса','Статический IP']
,'Сервисный пароль':['Service password','Сервісний пароль','Сервисный пароль']
,'Пароль изменён':['Password changed','Пароль змінено','Пароль изменён']
,'Сброс настроек':['Reset settings','Скинути налаштування','Сброс настроек']
,'Factory Reset выполнен':['Factory reset completed','Скидання до заводських налаштувань виконано','Factory Reset выполнен']

,'Ошибка: выберите файл .bin':['Error: select a .bin file','Помилка: виберіть файл .bin','Ошибка: выберите файл .bin']
,'Загрузка прошивки...':['Uploading firmware...','Завантаження прошивки...','Загрузка прошивки...']
,'Загрузка прошивки: ':['Firmware upload: ','Завантаження прошивки: ','Загрузка прошивки: '],

// English source strings used directly by some COMMON pages
'COMMON':['COMMON','COMMON','COMMON'],
'APPLICATION':['APPLICATION','APPLICATION','APPLICATION'],
'Service':['Service','Сервіс','Сервис'],
'Firmware update':['Firmware update','Оновлення прошивки','Обновление прошивки'],
'Maintenance':['Maintenance','Обслуговування','Обслуживание'],
'Restart':['Restart','Перезапуск','Перезагрузка'],
'Restart now':['Restart now','Перезапустити зараз','Перезапустить сейчас'],
'Reset Settings':['Reset Settings','Скинути налаштування','Сброс настроек'],
'Factory Reset':['Factory Reset','Скидання до заводських налаштувань','Сброс к заводским настройкам'],
'Language':['Language','Мова','Язык'],
'Firmware:':['Firmware:','Прошивка:','Прошивка:'],
'Mode:':['Mode:','Режим:','Режим:'],
'Firmware update via OTA':['Firmware update via OTA','Оновлення прошивки через OTA','Обновление прошивки через OTA'],
'Upload new firmware through the current web interface. A .bin file exported by Arduino IDE is required.':['Upload new firmware through the current web interface. A .bin file exported by Arduino IDE is required.','Завантаження нової прошивки через поточний вебінтерфейс. Потрібен файл .bin, експортований з Arduino IDE.','Загрузка новой прошивки через текущий веб-интерфейс. Требуется файл .bin, экспортированный Arduino IDE.'],
'Сбрасывает COMMON и APPLICATION настройки. Device ID и Serial Number сохраняются.':['Resets COMMON and APPLICATION settings. Device ID and Serial Number are preserved.','Скидає налаштування COMMON та APPLICATION. Device ID і Serial Number зберігаються.','Сбрасывает настройки COMMON и APPLICATION. Device ID и Serial Number сохраняются.'],
'Здесь загружается бинарный файл прошивки (.bin), созданный Arduino IDE. Не отключайте питание во время обновления.':['Upload the firmware binary (.bin) created by Arduino IDE here. Do not disconnect power during the update.','Тут завантажується бінарний файл прошивки (.bin), створений Arduino IDE. Не вимикайте живлення під час оновлення.','Здесь загружается бинарный файл прошивки (.bin), созданный Arduino IDE. Не отключайте питание во время обновления.'],
'Сбрасывает настройки COMMON и APPLICATION. Пользовательские данные APPLICATION будут удаляться APPLICATION-модулем.':['Resets COMMON and APPLICATION settings. APPLICATION user data will be deleted by the APPLICATION module.','Скидає налаштування COMMON та APPLICATION. Користувацькі дані APPLICATION буде видалено модулем APPLICATION.','Сбрасывает настройки COMMON и APPLICATION. Пользовательские данные APPLICATION будут удаляться APPLICATION-модулем.']
};
function tr(s){
 const index=lang==='uk'?1:lang==='ru'?2:0;
 if(Object.prototype.hasOwnProperty.call(D,s))return D[s][index];
 // Translate known phrases inside complete text nodes, not only exact matches.
 let out=s;
 const keys=Object.keys(D).sort((a,b)=>b.length-a.length);
 for(const key of keys){
  if(!key || !out.includes(key))continue;
  const value=D[key][index];
  if(value!==key)out=out.split(key).join(value);
 }
 return out;
}
window.commonTranslate=tr;
// Service page section navigation and protected reset confirmation.
(function(){
 const sections={
  ota:document.getElementById('service-ota'),
  maintenance:document.getElementById('service-maintenance'),
  security:document.getElementById('service-security')
 };
 const hasSections=Object.values(sections).some(Boolean);
 if(hasSections){
  function showSection(){
   const key=location.hash.replace('#','');
   if(!key||!sections[key]){
    Object.keys(sections).forEach(function(name){if(sections[name])sections[name].style.display='';});
    return;
   }
   Object.keys(sections).forEach(function(name){if(sections[name])sections[name].style.display=(name===key?'':'none');});
  }
  window.addEventListener('hashchange',showSection);
  showSection();
 }
})();
// Poll for controller recovery on the restart response page.
(function(){
 if(!document.getElementById('commonRestartPage'))return;
 setTimeout(function(){
  function checkController(){
   fetch('/?_restart='+Date.now(),{cache:'no-store'})
    .then(function(response){if(response.ok)window.location.replace('/');else setTimeout(checkController,500);})
    .catch(function(){setTimeout(checkController,500);});
  }
  checkController();
 },1500);
})();

// OTA upload form behavior shared through COMMON_UI_JS.
(function(){
 const form=document.getElementById('otaForm');
 const file=document.getElementById('otaFile');
 const button=document.getElementById('otaButton');
 const status=document.getElementById('otaStatus');
 const progress=document.getElementById('otaProgress');
 if(!form||!file||!button||!status||!progress)return;
 form.addEventListener('submit',function(e){
  e.preventDefault();
  if(!file.files.length)return;
  const f=file.files[0];
  if(!f.name.toLowerCase().endsWith('.bin')){
   status.style.display='block';
   status.innerHTML=window.commonTranslate('Ошибка: выберите файл .bin');
   return;
  }
  button.disabled=true;file.disabled=true;
  status.style.display='block';status.innerHTML=window.commonTranslate('Загрузка прошивки...');
  progress.style.display='block';progress.value=0;
  const xhr=new XMLHttpRequest();
  xhr.open('POST','/ota-upload?size='+encodeURIComponent(f.size),true);
  xhr.upload.addEventListener('progress',function(ev){
   if(ev.lengthComputable){const p=Math.round(ev.loaded/ev.total*100);progress.value=p;status.innerHTML=window.commonTranslate('Загрузка прошивки: ')+p+'%';}
  });
  xhr.onreadystatechange=function(){
   if(xhr.readyState!==4)return;
   if(xhr.status===200){
    form.style.display='none';progress.style.display='none';status.style.display='block';
    status.innerHTML='<h2>OTA обновление успешно завершено.</h2><p id="otaRestartMessage">Контроллер перезапускается...</p>';
    setTimeout(function(){
     function waitForController(){
      fetch('/?_ota='+Date.now(),{cache:'no-store'}).then(function(response){
       if(response.ok)window.location.replace('/ota');else setTimeout(waitForController,1000);
      }).catch(function(){setTimeout(waitForController,1000);});
     }
     waitForController();
    },2500);
   }else{status.innerHTML='Ошибка OTA: HTTP '+xhr.status+'<br>'+xhr.responseText;button.disabled=false;file.disabled=false;}
  };
  xhr.onerror=function(){status.innerHTML='Соединение с контроллером прервано. Проверьте состояние контроллера.';};
  const data=new FormData();data.append('firmware',f,f.name);xhr.send(data);
 });
})();

window.requestServiceAction=function(action,message){
 if(!confirm(message))return;
 const modal=document.getElementById('serviceActionModal');
 const form=document.getElementById('serviceActionForm');
 const text=document.getElementById('serviceActionText');
 const password=document.getElementById('serviceActionPassword');
 if(!modal||!form||!text||!password)return;
 form.action=action;
 text.innerText=window.commonTranslate('Для выполнения этой операции требуется сервисный пароль.');
 password.value='';
 modal.style.display='flex';
 password.focus();
};

// Shared service-page actions use data attributes instead of inline handlers.
document.addEventListener('click',function(e){
 const nav=e.target.closest('[data-common-nav]');
 if(nav){window.location.href=nav.dataset.commonNav;return;}
 const action=e.target.closest('[data-service-action]');
 if(action){window.requestServiceAction(action.dataset.serviceAction,action.dataset.serviceMessage||'Подтвердить операцию?');return;}
 const close=e.target.closest('[data-close-modal]');
 if(close){const modal=document.getElementById(close.dataset.closeModal);if(modal)modal.style.display='none';}
});

document.addEventListener('change',function(e){
 const select=e.target.closest('[data-submit-on-change]');
 if(select&&select.form)select.form.submit();
});

document.addEventListener('submit',function(e){
 const form=e.target.closest('form[data-profile-delete]');
 if(!form)return;
 e.preventDefault();
 if(!confirm('Удалить профиль?'))return;
 const password=prompt('Сервисный пароль');
 if(!password)return;
 const hidden=document.createElement('input');
 hidden.type='hidden';hidden.name='servicePassword';hidden.value=password;
 form.appendChild(hidden);
 HTMLFormElement.prototype.submit.call(form);
});

// Keep original strings so switching/re-running translation never translates
// an already translated string back and forth.
const originalText=new WeakMap();
const originalAttrs=new WeakMap();
let originalTitle=document.title;
function translate(){
 const w=document.createTreeWalker(document.body,NodeFilter.SHOW_TEXT);
 let n;while(n=w.nextNode()){
  if(!n.parentElement||['SCRIPT','STYLE'].includes(n.parentElement.tagName))continue;
  if(!originalText.has(n))originalText.set(n,n.nodeValue);
  const source=originalText.get(n);const trimmed=source.trim();if(!trimmed)continue;
  const val=tr(trimmed);const rendered=source.replace(trimmed,val);
  if(n.nodeValue!==rendered)n.nodeValue=rendered;
 }
 document.querySelectorAll('[placeholder],[title],button,input[type=submit],input[type=button]').forEach(e=>{
  let attrs=originalAttrs.get(e);if(!attrs){attrs={};originalAttrs.set(e,attrs);}
  ['placeholder','title','value'].forEach(a=>{if(e.hasAttribute(a)){
   if(!(a in attrs))attrs[a]=e.getAttribute(a);
   const source=attrs[a];const v=tr(source);if(e.getAttribute(a)!==v)e.setAttribute(a,v);
  }});
 });
 const t=tr(originalTitle);if(document.title!==t)document.title=t;
}
translate();
new MutationObserver(()=>translate()).observe(document.body,{subtree:true,childList:true,characterData:true,attributes:true,attributeFilter:['placeholder','title','value']});

// COMMON heap monitor: update the shared header without page reloads.
function updateCommonHeap(){
 const a=document.getElementById('commonHeap');if(!a)return;
 fetch('/common/heap',{cache:'no-store',credentials:'same-origin'})
  .then(r=>{if(!r.ok)throw new Error('HTTP '+r.status);return r.json();})
  .then(v=>{a.textContent='Heap '+Math.round(v.free/1024)+' KB | Min '+Math.round(v.min/1024)+' KB | Block '+Math.round(v.block/1024)+' KB | App stack '+v.appStack+' | Q overflow '+v.queueOverflow;})
  .catch(()=>{a.textContent='Heap: —';});
}
if(document.getElementById('commonHeap')){
 updateCommonHeap();
}

// Shared Wi-Fi scan submit feedback used by /network-new.
function startWifiScan(){
 const b=document.getElementById('networkScanButton');
 const s=document.getElementById('wifiScanStatus');
 if(b){b.disabled=true;b.innerText=window.commonTranslate('Сканирование...');}
 if(s){s.innerText=window.commonTranslate('Идёт сканирование Wi-Fi сетей...');}
}

// Enable saving a Wi-Fi profile only when its settings have changed.
(function(){
 const f=document.getElementById('profileForm');
 const b=document.getElementById('profileSave');
 if(!f||!b)return;
 const fields=()=>Array.from(f.querySelectorAll('input:not([type=hidden]),select'));
 const initial=fields().map(x=>x.value);
 function changed(){
  const current=fields();
  b.disabled=!current.some((x,i)=>x.name!=='servicePassword'&&x.value!==initial[i]);
 }
 f.querySelectorAll('input,select').forEach(x=>x.addEventListener('input',changed));
 f.querySelectorAll('input,select').forEach(x=>x.addEventListener('change',changed));
})();


// Network setup form behavior shared through COMMON_UI_JS.
(function(){
 const form=document.getElementById('networkForm');
 if(!form)return;
 const selectedDisplay=document.getElementById('selectedSsidDisplay');
 const selectedSecurityDisplay=document.getElementById('selectedSecurityDisplay');
 const wifiSelect=document.getElementById('wifiSelect');
 const manualSsid=document.getElementById('manualSsid');
 const password=document.getElementById('wifiPassword');
 const dhcpField=document.getElementById('dhcp');
 const ipField=document.getElementById('staticIp');
 const maskField=document.getElementById('subnetMask');
 const gatewayField=document.getElementById('gateway');
 const dnsField=document.getElementById('dns');
 const portForwardField=document.getElementById('portForward');
 const externalIpField=document.getElementById('externalIp');
 const externalPortField=document.getElementById('externalPort');
 const portForwardWarning=document.getElementById('portForwardWarning');
 const saveButton=document.getElementById('networkSaveButton');
 const serviceModal=document.getElementById('serviceModal');
 const servicePasswordField=document.getElementById('networkServicePassword');
 const serviceConfirmButton=document.getElementById('serviceConfirmButton');
 const serviceCancelButton=document.getElementById('serviceCancelButton');
 const showPassword=document.getElementById('showWifiPassword');
 if(!selectedDisplay||!manualSsid||!password||!dhcpField||!ipField||!maskField||
    !gatewayField||!dnsField||!portForwardField||!externalIpField||
    !externalPortField||!saveButton||!serviceModal||!servicePasswordField||
    !serviceConfirmButton||!serviceCancelButton)return;

 const savedSsid=selectedDisplay.value;
 const savedDhcp=dhcpField.value==='1';
 const savedIp=ipField.value;
 const savedMask=maskField.value;
 const savedGateway=gatewayField.value;
 const savedDns=dnsField.value;
 const savedPortForward=portForwardField.checked;
 const savedExternalIp=externalIpField.value;
 const savedExternalPort=externalPortField.value;

 function updateStaticFields(){
  const disabled=(dhcpField.value==='1');
  ipField.disabled=disabled;maskField.disabled=disabled;
  gatewayField.disabled=disabled;dnsField.disabled=disabled;
 }
 function updatePortForwardFields(){
  const enabled=portForwardField.checked;
  externalIpField.disabled=!enabled;externalPortField.disabled=!enabled;
  if(portForwardWarning)portForwardWarning.style.display=enabled?'block':'none';
 }
 function updateSaveButton(){
  const selected=(wifiSelect&&wifiSelect.value)?wifiSelect.value:manualSsid.value;
  const newNetwork=(selected!==savedSsid);
  const passwordChanged=(password.value.length>0);
  const modeChanged=(dhcpField.value!==(savedDhcp?'1':'0'));
  const staticChanged=(ipField.value!==savedIp||maskField.value!==savedMask||gatewayField.value!==savedGateway||dnsField.value!==savedDns);
  const portForwardChanged=(portForwardField.checked!==savedPortForward||externalIpField.value!==savedExternalIp||externalPortField.value!==savedExternalPort);
  const manualChanged=(manualSsid.value.length>0);
  saveButton.disabled=!(newNetwork||passwordChanged||modeChanged||staticChanged||portForwardChanged||manualChanged);
 }
 function updateSelectedSecurity(){
  if(!selectedSecurityDisplay)return;
  if(wifiSelect&&wifiSelect.selectedIndex>0){
   const option=wifiSelect.options[wifiSelect.selectedIndex];
   selectedSecurityDisplay.value=option.dataset.security||window.commonTranslate('Не определена');
  }else{
   selectedSecurityDisplay.value=window.commonTranslate('Не определена');
  }
 }
 function selectNetwork(value){
  selectedDisplay.value=value;
  if(value!==savedSsid){
   password.value='';manualSsid.value='';dhcpField.value='1';
   ipField.value='';maskField.value='';gatewayField.value='';dnsField.value='';
   portForwardField.checked=false;externalIpField.value='';externalPortField.value='';
  }else{
   password.value='';manualSsid.value='';dhcpField.value=savedDhcp?'1':'0';
   ipField.value=savedIp;maskField.value=savedMask;gatewayField.value=savedGateway;dnsField.value=savedDns;
   portForwardField.checked=savedPortForward;externalIpField.value=savedExternalIp;externalPortField.value=savedExternalPort;
  }
  updateStaticFields();updatePortForwardFields();updateSelectedSecurity();updateSaveButton();
 }
 if(wifiSelect)wifiSelect.addEventListener('change',function(){selectNetwork(this.value);});
 manualSsid.addEventListener('input',function(){
  if(manualSsid.value!==savedSsid){
   selectedDisplay.value='';
   if(selectedSecurityDisplay)selectedSecurityDisplay.value=window.commonTranslate('Не определена');
   password.value='';dhcpField.value='1';
   ipField.value='';maskField.value='';gatewayField.value='';dnsField.value='';
   portForwardField.checked=false;externalIpField.value='';externalPortField.value='';
   updateStaticFields();updatePortForwardFields();
  }
  updateSaveButton();
 });
 password.addEventListener('input',updateSaveButton);
 dhcpField.addEventListener('change',function(){updateStaticFields();updateSaveButton();});
 ipField.addEventListener('input',updateSaveButton);
 maskField.addEventListener('input',updateSaveButton);
 gatewayField.addEventListener('input',updateSaveButton);
 dnsField.addEventListener('input',updateSaveButton);
 portForwardField.addEventListener('change',function(){updatePortForwardFields();updateSaveButton();});
 externalIpField.addEventListener('input',updateSaveButton);
 externalPortField.addEventListener('input',updateSaveButton);
 if(showPassword)showPassword.addEventListener('change',function(){password.type=this.checked?'text':'password';});
 form.addEventListener('submit',function(e){
  e.preventDefault();
  serviceModal.style.display='flex';
  servicePasswordField.value='';
  servicePasswordField.focus();
 });
 serviceCancelButton.addEventListener('click',function(){serviceModal.style.display='none';});
 serviceConfirmButton.addEventListener('click',function(){
  if(!servicePasswordField.value){servicePasswordField.focus();return;}
  if(dhcpField.value==='1'){ipField.disabled=false;maskField.disabled=false;gatewayField.disabled=false;dnsField.disabled=false;}
  const hidden=document.createElement('input');
  hidden.type='hidden';hidden.name='servicePassword';hidden.value=servicePasswordField.value;
  form.appendChild(hidden);
  form.submit();
 });
 updateStaticFields();updatePortForwardFields();updateSelectedSecurity();updateSaveButton();
})();
(function(){
 const form=document.getElementById('networkScanForm');
 if(form)form.addEventListener('submit',function(){startWifiScan();});
})();
)COMMONUI";



// ============================================================
// COMMON — CONSTANTS
// ============================================================

const char* FIRMWARE_VERSION = "0.42-CT-TRANSITION-0.1";

// APPLICATION-provided optional text shown in the COMMON header.
static String commonAppHeaderInfo = "";

const char* COMMON_NVS_NAME = "common";
const char* APP_NVS_NAME    = "application";

const char* DEFAULT_WEB_PASSWORD = "admin";
const char* DEFAULT_SERVICE_PASSWORD = "service";
const size_t MIN_PASSWORD_LENGTH = 4;

// ------------------------------------------------------------
// Setup / Recovery AP
// ------------------------------------------------------------

const char* AP_PASSWORD = "admin123";

IPAddress apIP(192, 168, 4, 1);
IPAddress apGateway(192, 168, 4, 1);
IPAddress apSubnet(255, 255, 255, 0);

// ------------------------------------------------------------
// Wi-Fi connection
// ------------------------------------------------------------

const int WIFI_MAX_ATTEMPTS = 5;
const int WIFI_ATTEMPT_DELAY = 3000;

// ------------------------------------------------------------
// Wi-Fi scan
// ------------------------------------------------------------

const int MAX_WIFI_NETWORKS = 8;

// ============================================================
// COMMON — PERSISTENT WI-FI PROFILES
// Kept in a dedicated NVS namespace, independent from COMMON and APPLICATION.
// ============================================================

const char* WIFI_PROFILES_NVS_NAME = "wifiProfiles";
const uint8_t MAX_SAVED_WIFI_PROFILES = 5;

struct SavedWiFiProfile
{
    String ssid;
    String password;
    bool dhcp;
    String ip;
    String subnet;
    String gateway;
    String dns;
};

SavedWiFiProfile savedWiFiProfiles[MAX_SAVED_WIFI_PROFILES];
uint8_t savedWiFiProfileCount = 0;
bool savedWiFiProfilesInitialized = false;
bool wifiProfilesStorageReady = false;

// Active committed A/B bank. Failed writes never replace this bank.
int8_t activeWiFiProfileBank = -1;
uint32_t activeWiFiProfileGeneration = 0;

// Temporary RAM-only configuration while the user chooses which saved
// profile to replace. It is intentionally not written to NVS until confirmed.
struct PendingWiFiSave
{
    bool valid = false;
    String ssid;
    String password;
    bool dhcp = true;
    String ip;
    String subnet;
    String gateway;
    String dns;
    bool portForward = false;
    String externalIp;
    uint16_t externalPort = 0;
};

PendingWiFiSave pendingWiFiSave;

void loadWiFiProfiles();
bool saveWiFiProfiles();
int findWiFiProfile(const String& ssid);
void moveWiFiProfileToFront(uint8_t index);
bool saveCurrentWiFiProfile(int replacementIndex = -1);
bool connectToSavedWiFiProfiles(bool keepAP = false);
void handleWiFiProfileEdit();
void handleWiFiProfileDelete();
bool requireServiceAuth();
void beginHtmlStreamResponse(int status = 200);
bool clearWiFiProfiles();



// ============================================================
// COMMON — OBJECTS
// ============================================================

WebServer server(80);

// COMMON lifecycle state. Updated only by setup()/loop() context.
enum class CommonLifecycleState : uint8_t { BOOTING, NETWORK_READY, WEB_READY, DEGRADED, FAULTED, STOPPED };
#include "ct_application_lifecycle.h"
#include "ct_application_runtime_control.h"

static CommonLifecycleState commonLifecycleState = CommonLifecycleState::BOOTING;
static ApplicationLifecycleState applicationLifecycleState = ApplicationLifecycleState::NOT_STARTED;
static uint32_t applicationStateChangedAtMs = 0;
static int applicationLastErrorCode = 0;

// APPLICATION runtime resources. Queue items are fixed-size and reports are
// sent without waiting, so APPLICATION can never block COMMON through this API.
enum class ApplicationRuntimeReportType : uint8_t
{
    LIFECYCLE_STATE,
    SETUP_COMPLETED
};

struct ApplicationLifecycleReport
{
    ApplicationRuntimeReportType type;
    ApplicationLifecycleState state;
    int errorCode;
};

static QueueHandle_t applicationLifecycleQueue = nullptr;
static TaskHandle_t applicationTaskHandle = nullptr;
static volatile uint32_t applicationLifecycleQueueOverflowCount = 0;
static volatile uint32_t applicationSetupCount = 0;
static volatile uint32_t applicationLoopCount = 0;
static volatile uint32_t applicationLastLoopAtMs = 0;
static ApplicationRuntimeControlState applicationRuntimeControlState =
    ApplicationRuntimeControlState::NOT_CREATED;

static const UBaseType_t APPLICATION_LIFECYCLE_QUEUE_LENGTH = 4;
// Keep APPLICATION setup/loop stack comparable to the Arduino setup task used by the working COMMON baseline.
static const uint32_t APPLICATION_TASK_STACK_BYTES = 4096;
static const UBaseType_t APPLICATION_TASK_PRIORITY = 1;
static const uint32_t APPLICATION_TASK_YIELD_MS = 1;
// COMMON declares APPLICATION stalled if its loop heartbeat is older than this.
// Long-running appLoop() operations must be split or report progress in a future step.
static const uint32_t APPLICATION_HEARTBEAT_TIMEOUT_MS = 10000;
static bool applicationHeartbeatFaultReported = false;
static volatile bool applicationHeartbeatTestFreeze = false;
static volatile bool applicationUnexpectedExitRequested = false;
static volatile bool applicationTaskExited = false;

// A single fixed-size mailbox bridges COMMON HTTP context and the existing
// APPLICATION worker. It adds no task, queue, timer or heap allocation.
struct CommonApplicationWeightSnapshot { float weightKg; bool hasWeight; bool stable; bool uartReady; };
static portMUX_TYPE applicationWeightSnapshotMux = portMUX_INITIALIZER_UNLOCKED;
static CommonApplicationWeightSnapshot applicationWeightSnapshot = {};

static portMUX_TYPE applicationWebActionMux = portMUX_INITIALIZER_UNLOCKED;
static CommonApplicationWebAction applicationWebAction = {};
static const size_t COMMON_APP_CATALOG_RESPONSE_CAPACITY = 1200;
alignas(8) static uint8_t applicationCatalogResponse[COMMON_APP_CATALOG_RESPONSE_CAPACITY] = {};
static size_t applicationCatalogResponseLength = 0;
static uint8_t applicationCatalogResponseType = 0;

static CommonApplicationWebActionState applicationWebActionState = CommonApplicationWebActionState::EMPTY;
static uint32_t applicationWebActionNextSequence = 0;

// Single borrowed-buffer upload mailbox. COMMON never performs filesystem I/O;
// the APPLICATION worker consumes each event and acknowledges it before the
// HTTP upload callback releases the WebServer buffer.
static portMUX_TYPE applicationFileUploadMux = portMUX_INITIALIZER_UNLOCKED;
static CommonAppFileUploadRequest applicationFileUploadRequest = {};
enum class CommonAppFileUploadState : uint8_t { IDLE, PENDING, PROCESSING, COMPLETE, FAILED };
static CommonAppFileUploadState applicationFileUploadState = CommonAppFileUploadState::IDLE;
static uint32_t applicationFileUploadSequence = 0;
static uint32_t applicationFileUploadNextSequence = 0;

// Temporary USB Serial test console for Runtime step 2 hardware validation.
// Set to 0 after physical testing; it adds no network control endpoints.
#define CT_RUNTIME_TEST_CONSOLE 0

static const int APPLICATION_ERROR_QUEUE_CREATE = 1001;
static const int APPLICATION_ERROR_TASK_CREATE = 1002;
static const int APPLICATION_ERROR_HEARTBEAT_TIMEOUT = 1003;
static const int APPLICATION_ERROR_TASK_EXITED = 1004;

// APPLICATION-to-COMMON reporting boundary.
// This function is intended for APPLICATION task context, not ISR context.
// Error code 0 means no active error; positive values are application-defined.
bool commonReportApplicationState(ApplicationLifecycleState state, int errorCode)
{
    if (errorCode < 0 || applicationLifecycleQueue == nullptr)
    {
        return false;
    }

    const ApplicationLifecycleReport report = {
        ApplicationRuntimeReportType::LIFECYCLE_STATE,
        state,
        errorCode
    };

    if (xQueueSend(applicationLifecycleQueue, &report, 0) != pdPASS)
    {
        // Single APPLICATION producer; aligned 32-bit counter.
        ++applicationLifecycleQueueOverflowCount;
        return false;
    }

    return true;
}

// APPLICATION reports successful return from appSetup() through the same
// bounded queue. COMMON alone changes the authoritative runtime control state.
static bool commonReportApplicationSetupComplete()
{
    if (applicationLifecycleQueue == nullptr)
    {
        return false;
    }

    const ApplicationLifecycleReport report = {
        ApplicationRuntimeReportType::SETUP_COMPLETED,
        ApplicationLifecycleState::STARTING,
        0
    };

    if (xQueueSend(applicationLifecycleQueue, &report, 0) != pdPASS)
    {
        ++applicationLifecycleQueueOverflowCount;
        return false;
    }

    return true;
}

// COMMON alone applies reports and changes authoritative lifecycle fields.
static bool commonApplyApplicationState(
    ApplicationLifecycleState state,
    int errorCode
)
{
    return commonApplyApplicationStateReport(
        applicationLifecycleState,
        applicationLastErrorCode,
        applicationStateChangedAtMs,
        state,
        errorCode,
        millis()
    );
}

// COMMON-context heartbeat monitor. This detects a task that stops
// completing appLoop(); it does not forcibly terminate or recreate the task.
static void commonMonitorApplicationHeartbeat()
{
    if (applicationRuntimeControlState != ApplicationRuntimeControlState::ACTIVE
        || applicationTaskHandle == nullptr
        || applicationHeartbeatFaultReported)
    {
        return;
    }

    const uint32_t lastLoopAt = applicationLastLoopAtMs;
    if (lastLoopAt == 0
        || static_cast<uint32_t>(millis() - lastLoopAt) <= APPLICATION_HEARTBEAT_TIMEOUT_MS)
    {
        return;
    }

    ApplicationRuntimeControlState nextState = applicationRuntimeControlState;
    if (!commonGetNextApplicationRuntimeControlState(
            applicationRuntimeControlState,
            ApplicationRuntimeControlEvent::TASK_FAILED,
            nextState))
    {
        return;
    }

    applicationRuntimeControlState = nextState;
    applicationHeartbeatFaultReported = true;
    commonApplyApplicationState(
        ApplicationLifecycleState::FAULTED,
        APPLICATION_ERROR_HEARTBEAT_TIMEOUT
    );

    Serial.println("APPLICATION runtime FAULTED: heartbeat timeout.");
    Serial.print("Last APPLICATION loop at ms: ");
    Serial.println(lastLoopAt);
}

// Detect a worker that exited without the cooperative STOPPED handshake.
// The worker sets this flag immediately before self-deleting; COMMON then
// invalidates the old handle and records a fault without touching a stale TCB.
static void commonMonitorApplicationTaskExit()
{
    if (!applicationTaskExited)
    {
        return;
    }

    applicationTaskExited = false;
    applicationTaskHandle = nullptr;

    ApplicationRuntimeControlState nextState = applicationRuntimeControlState;
    if (commonGetNextApplicationRuntimeControlState(
            applicationRuntimeControlState,
            ApplicationRuntimeControlEvent::TASK_FAILED,
            nextState))
    {
        applicationRuntimeControlState = nextState;
        commonApplyApplicationState(
            ApplicationLifecycleState::FAULTED,
            APPLICATION_ERROR_TASK_EXITED
        );
        Serial.println("APPLICATION runtime FAULTED: task exited unexpectedly.");
    }
}

// COMMON alone applies reports and changes authoritative lifecycle fields.
static void commonProcessApplicationLifecycleReports()
{
    if (applicationLifecycleQueue == nullptr)
    {
        return;
    }

    ApplicationLifecycleReport report;

    while (xQueueReceive(applicationLifecycleQueue, &report, 0) == pdPASS)
    {
        if (report.type == ApplicationRuntimeReportType::SETUP_COMPLETED)
        {
            ApplicationRuntimeControlState nextState =
                applicationRuntimeControlState;

            if (commonGetNextApplicationRuntimeControlState(
                    applicationRuntimeControlState,
                    ApplicationRuntimeControlEvent::SETUP_COMPLETED,
                    nextState))
            {
                applicationRuntimeControlState = nextState;
                Serial.println("APPLICATION runtime state: ACTIVE.");
            }
            else if (applicationRuntimeControlState
                     != ApplicationRuntimeControlState::STOP_REQUESTED)
            {
                Serial.println("APPLICATION setup-complete event rejected.");
            }

            continue;
        }

        if (!commonApplyApplicationState(report.state, report.errorCode))
        {
            Serial.println("APPLICATION lifecycle report rejected by COMMON.");
            continue;
        }

        // A STOPPED lifecycle report is the worker's acknowledgement that
        // appStop() has completed. Only COMMON advances the control state.
        if (report.state == ApplicationLifecycleState::STOPPED)
        {
            // During FAULTED recovery, REQUEST_RESTART has already moved the
            // control state to STARTING. The worker consumed the first
            // notification to leave appLoop(); release its wait after appStop().
            if (applicationRuntimeControlState == ApplicationRuntimeControlState::STARTING)
            {
                // During recovery the worker is waiting for an explicit
                // restart notification. A failed appStop must leave it
                // blocked and expose FAULTED instead of restarting on a
                // resource that may still be owned.
                if (report.errorCode > 0)
                {
                    ApplicationRuntimeControlState failedState =
                        applicationRuntimeControlState;
                    if (commonGetNextApplicationRuntimeControlState(
                            applicationRuntimeControlState,
                            ApplicationRuntimeControlEvent::TASK_FAILED,
                            failedState))
                    {
                        applicationRuntimeControlState = failedState;
                    }
                    commonApplyApplicationState(
                        ApplicationLifecycleState::FAULTED, report.errorCode);
                    Serial.println("APPLICATION recovery blocked: appStop failed.");
                    continue;
                }

                // STOPPED is an internal recovery handshake, not the final
                // lifecycle state of the requested restart.
                commonApplyApplicationState(ApplicationLifecycleState::STARTING, 0);
                xTaskNotifyGive(applicationTaskHandle);
                Serial.println("APPLICATION recovery: worker stopped; restart released.");
                continue;
            }

            ApplicationRuntimeControlState nextState =
                applicationRuntimeControlState;

            if (commonGetNextApplicationRuntimeControlState(
                    applicationRuntimeControlState,
                    ApplicationRuntimeControlEvent::STOP_COMPLETED,
                    nextState))
            {
                applicationRuntimeControlState = nextState;
            }
            else
            {
                Serial.println("APPLICATION STOPPED acknowledgement rejected.");
            }

            if (report.errorCode > 0)
            {
                // STOP_COMPLETED moves worker control to STOPPED. A failed
                // cleanup must also move that control state to FAULTED so a
                // later explicit restart follows the recovery path.
                ApplicationRuntimeControlState failedState =
                    applicationRuntimeControlState;
                if (commonGetNextApplicationRuntimeControlState(
                        applicationRuntimeControlState,
                        ApplicationRuntimeControlEvent::TASK_FAILED,
                        failedState))
                {
                    applicationRuntimeControlState = failedState;
                }
                commonApplyApplicationState(
                    ApplicationLifecycleState::FAULTED, report.errorCode);
                Serial.println("APPLICATION stop cleanup failed.");
            }
        }
    }
}

static const char* commonApplicationStateName()
{
    switch (applicationLifecycleState)
    {
        case ApplicationLifecycleState::NOT_STARTED: return "NOT_STARTED";
        case ApplicationLifecycleState::STARTING: return "STARTING";
        case ApplicationLifecycleState::RUNNING: return "RUNNING";
        case ApplicationLifecycleState::DEGRADED: return "DEGRADED";
        case ApplicationLifecycleState::FAULTED: return "FAULTED";
        case ApplicationLifecycleState::STOPPED: return "STOPPED";
        default: return "UNKNOWN";
    }
}

static const char* commonLifecycleStateName()
{
    switch (commonLifecycleState)
    {
        case CommonLifecycleState::BOOTING: return "BOOTING";
        case CommonLifecycleState::NETWORK_READY: return "NETWORK_READY";
        case CommonLifecycleState::WEB_READY: return "WEB_READY";
        case CommonLifecycleState::DEGRADED: return "DEGRADED";
        case CommonLifecycleState::FAULTED: return "FAULTED";
        case CommonLifecycleState::STOPPED: return "STOPPED";
        default: return "UNKNOWN";
    }
}

// WebServer lifecycle state
static bool commonWebRoutesRegistered = false;
static bool commonWebServerStarted = false;

// Wi-Fi recovery state. Event callbacks only set flags; all WebServer
// operations are performed later from loop() in the Arduino task.
static volatile bool commonWifiHadIP = false;
static volatile bool commonWifiDisconnectedAfterIP = false;
static volatile bool commonWifiRecoveryPending = false;
static volatile uint16_t commonWifiLastDisconnectReason = 0;
static uint32_t commonWebRecoveryCount = 0;

enum class CommonWiFiRecoveryState : uint8_t
{
    IDLE,
    WAITING,
    CONNECTING,
    RECOVERY_WAIT
};

static CommonWiFiRecoveryState commonWifiRecoveryState = CommonWiFiRecoveryState::IDLE;
static uint8_t commonWifiRecoveryProfileIndex = 0;
static uint32_t commonWifiRecoveryStartedAt = 0;
static uint32_t commonWifiRecoveryNextAttemptAt = 0;

static const uint32_t COMMON_WIFI_RECONNECT_DELAY_MS = 1500;
static const uint32_t COMMON_WIFI_PROFILE_TIMEOUT_MS = 15000;
static const uint32_t COMMON_WIFI_PROFILE_RETRY_DELAY_MS = 300;
static const uint32_t COMMON_WIFI_RECOVERY_RETRY_INTERVAL_MS = 30000;

void commonWiFiEventHandler(WiFiEvent_t event, WiFiEventInfo_t info);
void commonProcessWiFiRecovery();
void commonStartWiFiRecoveryAttempt();
void commonFinishWiFiRecovery();

Preferences commonNVS;
Preferences appNVS;


// ============================================================
// COMMON — CONFIGURATION VARIABLES
// ============================================================

// Device identity
String deviceId;
String serialNumber;
String deviceName;
String controllerType;

// Wi-Fi
String wifiSsid;
String wifiPassword;

// Web authentication
String webPassword;
String servicePassword;

bool dhcp = true;

String staticIp;
String subnetMask;
String gateway;
String dns;

// External access through port forwarding
bool portForwardEnabled = false;
String externalIp;
uint16_t externalPort = 0;

// Configuration state
bool commonConfigured = false;

// COMMON NVS may be written only after a successful load or an explicit clear.
bool commonConfigReadyForWrite = false;

// COMMON interface language: en (default), uk, ru
String uiLanguage = "en";

// Current operating mode
String currentMode;

// Web session token. A new token is generated on every boot.
String webSessionToken;



// ============================================================
// COMMON — WI-FI SCAN RESULTS
// ============================================================

struct WiFiNetwork
{
    String ssid;
    int32_t rssi;
    uint8_t channel;
    wifi_auth_mode_t encryption;
};

WiFiNetwork wifiNetworks[MAX_WIFI_NETWORKS];

int wifiNetworkCount = 0;

bool wifiScanAvailable = false;


// ============================================================
// COMMON — OTA STATE
// ============================================================

bool otaUploadStarted = false;
bool otaUploadSuccess = false;
bool otaUploadError = false;
bool otaRestartPending = false;
unsigned long otaRestartAt = 0;

bool configResetRestartPending = false;
unsigned long configResetRestartAt = 0;

bool networkRestartPending = false;
unsigned long networkRestartAt = 0;
String otaErrorMessage;


// ============================================================
// COMMON — FORWARD DECLARATIONS
// ============================================================

// NVS
void loadCommonConfig();
bool saveCommonConfig();
bool resetCommonConfig();

// Device identity

// ============================================================
// COMMON — WI-FI PROFILE STORAGE
// ============================================================

int findWiFiProfile(const String& ssid)
{
    for (uint8_t i = 0; i < savedWiFiProfileCount; ++i)
    {
        if (savedWiFiProfiles[i].ssid == ssid) return (int)i;
    }
    return -1;
}

// Build short Preferences keys. All keys stay within the 15-character limit.
void makeWiFiProfileKey(char* key, size_t keySize, char bank, const char* field, uint8_t index = 255)
{
    if (index == 255) snprintf(key, keySize, "%c_%s", bank, field);
    else snprintf(key, keySize, "%c_%s%u", bank, field, (unsigned)index);
}

bool readWiFiProfileBank(Preferences& p, char bank, SavedWiFiProfile* profiles,
                         uint8_t& profileCount, uint32_t& generation)
{
    char key[16];
    makeWiFiProfileKey(key, sizeof(key), bank, "valid");
    if (!p.getBool(key, false)) return false;

    makeWiFiProfileKey(key, sizeof(key), bank, "gen");
    if (!p.isKey(key)) return false;
    generation = p.getUInt(key, 0);
    makeWiFiProfileKey(key, sizeof(key), bank, "count");
    if (!p.isKey(key)) return false;
    profileCount = p.getUChar(key, 0);
    if (profileCount > MAX_SAVED_WIFI_PROFILES) return false;

    for (uint8_t i = 0; i < profileCount; ++i)
    {
        char ssidKey[16], passKey[16], dhcpKey[16];
        char ipKey[16], maskKey[16], gwKey[16], dnsKey[16];
        makeWiFiProfileKey(ssidKey, sizeof(ssidKey), bank, "ssid", i);
        makeWiFiProfileKey(passKey, sizeof(passKey), bank, "pass", i);
        makeWiFiProfileKey(dhcpKey, sizeof(dhcpKey), bank, "dhcp", i);
        makeWiFiProfileKey(ipKey, sizeof(ipKey), bank, "ip", i);
        makeWiFiProfileKey(maskKey, sizeof(maskKey), bank, "mask", i);
        makeWiFiProfileKey(gwKey, sizeof(gwKey), bank, "gw", i);
        makeWiFiProfileKey(dnsKey, sizeof(dnsKey), bank, "dns", i);

        if (!p.isKey(ssidKey) || !p.isKey(passKey) || !p.isKey(dhcpKey) ||
            !p.isKey(ipKey) || !p.isKey(maskKey) || !p.isKey(gwKey) || !p.isKey(dnsKey))
            return false;

        profiles[i].ssid = p.getString(ssidKey, "");
        profiles[i].password = p.getString(passKey, "");
        profiles[i].dhcp = p.getBool(dhcpKey, true);
        profiles[i].ip = p.getString(ipKey, "");
        profiles[i].subnet = p.getString(maskKey, "");
        profiles[i].gateway = p.getString(gwKey, "");
        profiles[i].dns = p.getString(dnsKey, "");
        if (profiles[i].ssid.length() == 0) return false;
    }
    return true;
}

bool saveWiFiProfiles()
{
    if (!wifiProfilesStorageReady)
    {
        Serial.println("ERROR: Wi-Fi profile write blocked because profile storage was not loaded successfully.");
        return false;
    }
    if (savedWiFiProfileCount > MAX_SAVED_WIFI_PROFILES)
    {
        Serial.println("ERROR: invalid Wi-Fi profile count; refusing to write profile storage.");
        return false;
    }

    Preferences p;
    if (!p.begin(WIFI_PROFILES_NVS_NAME, false))
    {
        Serial.println("ERROR: cannot open Wi-Fi profiles NVS.");
        return false;
    }

    // Write only to the inactive bank. Invalidate it before changing its data.
    const int8_t targetBank = (activeWiFiProfileBank == 0) ? 1 : 0;
    const char bank = targetBank == 0 ? 'a' : 'b';
    const uint32_t nextGeneration = activeWiFiProfileGeneration + 1;
    char key[16];
    makeWiFiProfileKey(key, sizeof(key), bank, "valid");
    bool success = (p.putBool(key, false) > 0);

    if (success)
    {
        makeWiFiProfileKey(key, sizeof(key), bank, "gen");
        if (p.putUInt(key, nextGeneration) == 0) success = false;
        makeWiFiProfileKey(key, sizeof(key), bank, "count");
        if (success && p.putUChar(key, savedWiFiProfileCount) == 0) success = false;
    }

    for (uint8_t i = 0; success && i < savedWiFiProfileCount; ++i)
    {
        char ssidKey[16], passKey[16], dhcpKey[16];
        char ipKey[16], maskKey[16], gwKey[16], dnsKey[16];
        makeWiFiProfileKey(ssidKey, sizeof(ssidKey), bank, "ssid", i);
        makeWiFiProfileKey(passKey, sizeof(passKey), bank, "pass", i);
        makeWiFiProfileKey(dhcpKey, sizeof(dhcpKey), bank, "dhcp", i);
        makeWiFiProfileKey(ipKey, sizeof(ipKey), bank, "ip", i);
        makeWiFiProfileKey(maskKey, sizeof(maskKey), bank, "mask", i);
        makeWiFiProfileKey(gwKey, sizeof(gwKey), bank, "gw", i);
        makeWiFiProfileKey(dnsKey, sizeof(dnsKey), bank, "dns", i);

        // putString() returns strlen(value), so a successful empty string write returns 0.
        // Verify key existence and the stored value instead of treating 0 as a write failure.
        p.putString(ssidKey, savedWiFiProfiles[i].ssid);
        if (!p.isKey(ssidKey) || p.getString(ssidKey, "") != savedWiFiProfiles[i].ssid) success = false;
        p.putString(passKey, savedWiFiProfiles[i].password);
        if (!p.isKey(passKey) || p.getString(passKey, "") != savedWiFiProfiles[i].password) success = false;
        if (p.putBool(dhcpKey, savedWiFiProfiles[i].dhcp) == 0) success = false;
        p.putString(ipKey, savedWiFiProfiles[i].ip);
        if (!p.isKey(ipKey) || p.getString(ipKey, "") != savedWiFiProfiles[i].ip) success = false;
        p.putString(maskKey, savedWiFiProfiles[i].subnet);
        if (!p.isKey(maskKey) || p.getString(maskKey, "") != savedWiFiProfiles[i].subnet) success = false;
        p.putString(gwKey, savedWiFiProfiles[i].gateway);
        if (!p.isKey(gwKey) || p.getString(gwKey, "") != savedWiFiProfiles[i].gateway) success = false;
        p.putString(dnsKey, savedWiFiProfiles[i].dns);
        if (!p.isKey(dnsKey) || p.getString(dnsKey, "") != savedWiFiProfiles[i].dns) success = false;
    }

    // Verify every field before setting the commit marker.
    if (success)
    {
        makeWiFiProfileKey(key, sizeof(key), bank, "gen");
        if (p.getUInt(key, 0) != nextGeneration) success = false;
        makeWiFiProfileKey(key, sizeof(key), bank, "count");
        if (p.getUChar(key, 255) != savedWiFiProfileCount) success = false;

        for (uint8_t i = 0; success && i < savedWiFiProfileCount; ++i)
        {
            char ssidKey[16], passKey[16], dhcpKey[16];
            char ipKey[16], maskKey[16], gwKey[16], dnsKey[16];
            makeWiFiProfileKey(ssidKey, sizeof(ssidKey), bank, "ssid", i);
            makeWiFiProfileKey(passKey, sizeof(passKey), bank, "pass", i);
            makeWiFiProfileKey(dhcpKey, sizeof(dhcpKey), bank, "dhcp", i);
            makeWiFiProfileKey(ipKey, sizeof(ipKey), bank, "ip", i);
            makeWiFiProfileKey(maskKey, sizeof(maskKey), bank, "mask", i);
            makeWiFiProfileKey(gwKey, sizeof(gwKey), bank, "gw", i);
            makeWiFiProfileKey(dnsKey, sizeof(dnsKey), bank, "dns", i);

            if (!p.isKey(ssidKey) || !p.isKey(passKey) || !p.isKey(dhcpKey) ||
                !p.isKey(ipKey) || !p.isKey(maskKey) || !p.isKey(gwKey) || !p.isKey(dnsKey) ||
                p.getString(ssidKey, "") != savedWiFiProfiles[i].ssid ||
                p.getString(passKey, "") != savedWiFiProfiles[i].password ||
                p.getBool(dhcpKey, !savedWiFiProfiles[i].dhcp) != savedWiFiProfiles[i].dhcp ||
                p.getString(ipKey, "") != savedWiFiProfiles[i].ip ||
                p.getString(maskKey, "") != savedWiFiProfiles[i].subnet ||
                p.getString(gwKey, "") != savedWiFiProfiles[i].gateway ||
                p.getString(dnsKey, "") != savedWiFiProfiles[i].dns)
                success = false;
        }
    }

    // This is the transaction commit point; the old bank remains untouched.
    if (success)
    {
        makeWiFiProfileKey(key, sizeof(key), bank, "valid");
        if (p.putBool(key, true) == 0 || !p.getBool(key, false))
            success = false;
    }
    p.end();

    if (!success)
    {
        Serial.println("ERROR: Wi-Fi profile bank write/verification failed; previous committed bank was preserved.");
        return false;
    }

    activeWiFiProfileBank = targetBank;
    activeWiFiProfileGeneration = nextGeneration;
    savedWiFiProfilesInitialized = true;
    return true;
}


bool removeLegacyWiFiProfileKeysAfterMigration()
{
    if (activeWiFiProfileBank < 0 || activeWiFiProfileBank > 1)
    {
        Serial.println("ERROR: legacy Wi-Fi cleanup skipped; no active A/B bank is selected.");
        return false;
    }

    Preferences p;
    if (!p.begin(WIFI_PROFILES_NVS_NAME, false))
    {
        Serial.println("ERROR: legacy Wi-Fi cleanup skipped; cannot open profile NVS.");
        return false;
    }

    SavedWiFiProfile verifiedProfiles[MAX_SAVED_WIFI_PROFILES];
    uint8_t verifiedCount = 0;
    uint32_t verifiedGeneration = 0;
    const char bank = activeWiFiProfileBank == 0 ? 'a' : 'b';
    bool verified = readWiFiProfileBank(
        p, bank, verifiedProfiles, verifiedCount, verifiedGeneration);

    if (!verified ||
        verifiedGeneration != activeWiFiProfileGeneration ||
        verifiedCount != savedWiFiProfileCount)
    {
        p.end();
        Serial.println("ERROR: legacy Wi-Fi cleanup skipped; committed A/B bank verification failed.");
        return false;
    }

    for (uint8_t i = 0; i < verifiedCount; ++i)
    {
        if (verifiedProfiles[i].ssid != savedWiFiProfiles[i].ssid ||
            verifiedProfiles[i].password != savedWiFiProfiles[i].password ||
            verifiedProfiles[i].dhcp != savedWiFiProfiles[i].dhcp ||
            verifiedProfiles[i].ip != savedWiFiProfiles[i].ip ||
            verifiedProfiles[i].subnet != savedWiFiProfiles[i].subnet ||
            verifiedProfiles[i].gateway != savedWiFiProfiles[i].gateway ||
            verifiedProfiles[i].dns != savedWiFiProfiles[i].dns)
        {
            p.end();
            Serial.println("ERROR: legacy Wi-Fi cleanup skipped; A/B bank contents differ from migrated profiles.");
            return false;
        }
    }

    const char* fixedKeys[] = {"initialized", "count"};
    bool legacyKeysPresent = false;
    for (const char* key : fixedKeys)
        if (p.isKey(key)) legacyKeysPresent = true;

    const char* prefixes[] = {"ssid", "pass", "dhcp", "ip", "mask", "gw", "dns"};
    for (uint8_t i = 0; i < MAX_SAVED_WIFI_PROFILES && !legacyKeysPresent; ++i)
    {
        for (const char* prefix : prefixes)
        {
            char key[8];
            snprintf(key, sizeof(key), "%s%u", prefix, (unsigned)i);
            if (p.isKey(key))
            {
                legacyKeysPresent = true;
                break;
            }
        }
    }

    if (!legacyKeysPresent)
    {
        p.end();
        return true;
    }

    bool cleanupSuccess = true;
    for (const char* key : fixedKeys)
    {
        if (p.isKey(key) && !p.remove(key))
        {
            Serial.printf("ERROR: could not remove legacy Wi-Fi key '%s'.\n", key);
            cleanupSuccess = false;
        }
    }

    for (uint8_t i = 0; i < MAX_SAVED_WIFI_PROFILES; ++i)
    {
        for (const char* prefix : prefixes)
        {
            char key[8];
            snprintf(key, sizeof(key), "%s%u", prefix, (unsigned)i);
            if (p.isKey(key) && !p.remove(key))
            {
                Serial.printf("ERROR: could not remove legacy Wi-Fi key '%s'.\n", key);
                cleanupSuccess = false;
            }
        }
    }

    p.end();
    if (cleanupSuccess)
        Serial.println("Legacy Wi-Fi profile keys removed after verified A/B migration.");
    else
        Serial.println("WARNING: A/B migration is valid, but some legacy Wi-Fi keys could not be removed.");
    return cleanupSuccess;
}

void loadWiFiProfiles()
{
    wifiProfilesStorageReady = false;
    activeWiFiProfileBank = -1;
    activeWiFiProfileGeneration = 0;

    Preferences p;
    if (!p.begin(WIFI_PROFILES_NVS_NAME, false))
    {
        Serial.println("ERROR: cannot open Wi-Fi profiles NVS.");
        return;
    }

    SavedWiFiProfile bankA[MAX_SAVED_WIFI_PROFILES];
    SavedWiFiProfile bankB[MAX_SAVED_WIFI_PROFILES];
    uint8_t countA = 0, countB = 0;
    uint32_t generationA = 0, generationB = 0;
    const bool bankAValid = readWiFiProfileBank(p, 'a', bankA, countA, generationA);
    const bool bankBValid = readWiFiProfileBank(p, 'b', bankB, countB, generationB);

    if (bankAValid || bankBValid)
    {
        const bool chooseA = bankAValid &&
            (!bankBValid || (int32_t)(generationA - generationB) > 0);
        if (chooseA)
        {
            for (uint8_t i = 0; i < countA; ++i) savedWiFiProfiles[i] = bankA[i];
            savedWiFiProfileCount = countA;
            activeWiFiProfileBank = 0;
            activeWiFiProfileGeneration = generationA;
        }
        else
        {
            for (uint8_t i = 0; i < countB; ++i) savedWiFiProfiles[i] = bankB[i];
            savedWiFiProfileCount = countB;
            activeWiFiProfileBank = 1;
            activeWiFiProfileGeneration = generationB;
        }
        savedWiFiProfilesInitialized = true;
        p.end();
        wifiProfilesStorageReady = true;
        removeLegacyWiFiProfileKeysAfterMigration();
        return;
    }

    // Backward compatibility: read the original unbanked profile schema.
    const bool legacyInitialized = p.getBool("initialized", false);
    uint8_t legacyCount = p.getUChar("count", 0);
    if (legacyCount > MAX_SAVED_WIFI_PROFILES)
    {
        Serial.println("ERROR: legacy Wi-Fi profile count is invalid; preserving legacy NVS data.");
        savedWiFiProfileCount = 0;
        savedWiFiProfilesInitialized = legacyInitialized;
        p.end();
        wifiProfilesStorageReady = true;
        return;
    }

    for (uint8_t i = 0; i < legacyCount; ++i)
    {
        char legacyKey[8];
        snprintf(legacyKey, sizeof(legacyKey), "ssid%u", (unsigned)i);
        savedWiFiProfiles[i].ssid = p.getString(legacyKey, "");
        snprintf(legacyKey, sizeof(legacyKey), "pass%u", (unsigned)i);
        savedWiFiProfiles[i].password = p.getString(legacyKey, "");
        snprintf(legacyKey, sizeof(legacyKey), "dhcp%u", (unsigned)i);
        savedWiFiProfiles[i].dhcp = p.getBool(legacyKey, true);
        snprintf(legacyKey, sizeof(legacyKey), "ip%u", (unsigned)i);
        savedWiFiProfiles[i].ip = p.getString(legacyKey, "192.168.1.101");
        snprintf(legacyKey, sizeof(legacyKey), "mask%u", (unsigned)i);
        savedWiFiProfiles[i].subnet = p.getString(legacyKey, "255.255.255.0");
        snprintf(legacyKey, sizeof(legacyKey), "gw%u", (unsigned)i);
        savedWiFiProfiles[i].gateway = p.getString(legacyKey, "192.168.1.1");
        snprintf(legacyKey, sizeof(legacyKey), "dns%u", (unsigned)i);
        savedWiFiProfiles[i].dns = p.getString(legacyKey, "192.168.1.1");
    }
    p.end();
    wifiProfilesStorageReady = true;
    savedWiFiProfilesInitialized = legacyInitialized;

    if (legacyInitialized)
    {
        savedWiFiProfileCount = legacyCount;
        if (!saveWiFiProfiles())
        {
            Serial.println("ERROR: legacy Wi-Fi profiles loaded, but A/B migration failed; legacy data remains available.");
        }
        else
        {
            Serial.println("Migrated legacy Wi-Fi profiles to recoverable A/B storage.");
            removeLegacyWiFiProfileKeysAfterMigration();
        }
        return;
    }

    savedWiFiProfileCount = 0;
    if (!commonConfigReadyForWrite)
    {
        Serial.println("WARNING: Wi-Fi profile migration/initialization skipped because COMMON configuration is unavailable.");
        return;
    }

    // One-time migration of the old single-network COMMON configuration.
    if (wifiSsid.length() > 0)
    {
        savedWiFiProfiles[0].ssid = wifiSsid;
        savedWiFiProfiles[0].password = wifiPassword;
        savedWiFiProfiles[0].dhcp = dhcp;
        savedWiFiProfiles[0].ip = staticIp;
        savedWiFiProfiles[0].subnet = subnetMask;
        savedWiFiProfiles[0].gateway = gateway;
        savedWiFiProfiles[0].dns = dns;
        savedWiFiProfileCount = 1;
        if (saveWiFiProfiles())
            Serial.println("Migrated legacy Wi-Fi configuration to profile 1.");
        else
            Serial.println("ERROR: legacy Wi-Fi configuration is active in RAM but migration to profile storage failed.");
    }
    else if (!saveWiFiProfiles())
    {
        Serial.println("ERROR: could not initialize empty Wi-Fi profile storage.");
    }
}

void moveWiFiProfileToFront(uint8_t index)
{
    if (index == 0 || index >= savedWiFiProfileCount) return;
    SavedWiFiProfile selected = savedWiFiProfiles[index];
    for (int i = (int)index; i > 0; --i)
        savedWiFiProfiles[i] = savedWiFiProfiles[i - 1];
    savedWiFiProfiles[0] = selected;
}

bool saveCurrentWiFiProfile(int replacementIndex)
{
    if (wifiSsid.length() == 0) return false;

    SavedWiFiProfile previousProfiles[MAX_SAVED_WIFI_PROFILES];
    for (uint8_t i = 0; i < MAX_SAVED_WIFI_PROFILES; ++i)
        previousProfiles[i] = savedWiFiProfiles[i];
    uint8_t previousCount = savedWiFiProfileCount;

    int index = findWiFiProfile(wifiSsid);
    if (index < 0)
    {
        // Never evict a saved profile implicitly. When the list is full,
        // the user must explicitly choose which profile to replace.
        if (savedWiFiProfileCount >= MAX_SAVED_WIFI_PROFILES)
        {
            if (replacementIndex < 0 || replacementIndex >= savedWiFiProfileCount)
                return false;
            index = replacementIndex;
        }
        else
        {
            index = savedWiFiProfileCount++;
        }
    }

    SavedWiFiProfile& p = savedWiFiProfiles[index];
    p.ssid = wifiSsid;
    p.password = wifiPassword;
    p.dhcp = dhcp;
    p.ip = staticIp;
    p.subnet = subnetMask;
    p.gateway = gateway;
    p.dns = dns;
    moveWiFiProfileToFront((uint8_t)index);
    if (!saveWiFiProfiles())
    {
        for (uint8_t i = 0; i < MAX_SAVED_WIFI_PROFILES; ++i)
            savedWiFiProfiles[i] = previousProfiles[i];
        savedWiFiProfileCount = previousCount;

        // saveWiFiProfiles() writes only to the inactive bank and marks it
        // valid only after all fields have been verified. On failure the
        // previously committed bank remains authoritative; do not perform
        // a second write here, because that would create another transaction
        // while the first failed transaction is still being diagnosed.
        return false;
    }

    return true;
}

bool connectToSavedWiFiProfiles(bool keepAP)
{
    if (savedWiFiProfileCount == 0) return connectToSavedWiFi(keepAP);

    // Preserve the first profile as the displayed configuration if all fail.
    for (uint8_t i = 0; i < savedWiFiProfileCount; ++i)
    {
        if (i > 0)
        {
            WiFi.disconnect(false, false);
            delay(100);
        }
        SavedWiFiProfile& p = savedWiFiProfiles[i];
        if (p.ssid.length() == 0) continue;
        wifiSsid = p.ssid; wifiPassword = p.password; dhcp = p.dhcp;
        staticIp = p.ip; subnetMask = p.subnet; gateway = p.gateway; dns = p.dns;
        Serial.printf("Trying saved Wi-Fi profile %u/%u: %s\n", i + 1, savedWiFiProfileCount, wifiSsid.c_str());
        if (connectToSavedWiFi(keepAP))
        {
            // A successful live connection remains successful even if NVS
            // persistence fails. Keep the active profile in RAM and report
            // persistence errors for diagnosis.
            moveWiFiProfileToFront(i);
            if (!saveWiFiProfiles())
                Serial.println("ERROR: connected to Wi-Fi, but could not persist the updated profile order.");

            commonConfigured = true;
            if (!saveCommonConfig())
                Serial.println("ERROR: connected to Wi-Fi, but could not persist COMMON network configuration.");

            return true;
        }
    }
    if (savedWiFiProfileCount > 0)
    {
        SavedWiFiProfile& p = savedWiFiProfiles[0];
        wifiSsid = p.ssid; wifiPassword = p.password; dhcp = p.dhcp;
        staticIp = p.ip; subnetMask = p.subnet; gateway = p.gateway; dns = p.dns;
    }
    return false;
}

bool clearWiFiProfiles()
{
    Preferences p;
    if (!p.begin(WIFI_PROFILES_NVS_NAME, false))
    {
        Serial.println("ERROR: cannot open Wi-Fi profiles NVS for clearing.");
        return false;
    }

    bool success = p.clear();
    p.end();

    if (!success)
    {
        Serial.println("ERROR: failed to clear Wi-Fi profiles NVS.");
        return false;
    }

    savedWiFiProfileCount = 0;
    savedWiFiProfilesInitialized = false;
    activeWiFiProfileBank = -1;
    activeWiFiProfileGeneration = 0;
    wifiProfilesStorageReady = true;
    return true;
}

void handleWiFiProfileEdit()
{
    if (!requireServiceAuth()) return;
    if (!wifiProfilesStorageReady)
    {
        server.send(503, "text/plain; charset=UTF-8", "Хранилище Wi-Fi-профилей временно недоступно.");
        return;
    }
    int index = server.hasArg("index") ? server.arg("index").toInt() : -1;
    if (index < 0 || index >= savedWiFiProfileCount)
    {
        server.send(400, "text/plain; charset=UTF-8", "Invalid Wi-Fi profile index.");
        return;
    }
    SavedWiFiProfile& p = savedWiFiProfiles[index];
    wifiSsid = p.ssid; wifiPassword = p.password; dhcp = p.dhcp;
    staticIp = p.ip; subnetMask = p.subnet; gateway = p.gateway; dns = p.dns;
    server.sendHeader("Location", "/network", true);
    server.send(303, "text/plain", "");
}

void handleWiFiProfileDelete()
{
    if (!requireServiceAuth()) return;
    if (!wifiProfilesStorageReady)
    {
        server.send(503, "text/plain; charset=UTF-8", "Хранилище Wi-Fi-профилей временно недоступно. Удаление отменено.");
        return;
    }
    int index = server.hasArg("index") ? server.arg("index").toInt() : -1;
    if (index < 0 || index >= savedWiFiProfileCount)
    {
        server.send(400, "text/plain; charset=UTF-8", "Invalid Wi-Fi profile index.");
        return;
    }

    SavedWiFiProfile previousProfiles[MAX_SAVED_WIFI_PROFILES];
    for (uint8_t i = 0; i < MAX_SAVED_WIFI_PROFILES; ++i)
        previousProfiles[i] = savedWiFiProfiles[i];
    uint8_t previousCount = savedWiFiProfileCount;

    String oldWifiSsid = wifiSsid;
    String oldWifiPassword = wifiPassword;
    bool oldDhcp = dhcp;
    String oldStaticIp = staticIp;
    String oldSubnetMask = subnetMask;
    String oldGateway = gateway;
    String oldDns = dns;
    bool oldCommonConfigured = commonConfigured;

    bool wasCurrentProfile = (wifiSsid == savedWiFiProfiles[index].ssid);
    for (uint8_t i = (uint8_t)index; i + 1 < savedWiFiProfileCount; ++i)
        savedWiFiProfiles[i] = savedWiFiProfiles[i + 1];
    --savedWiFiProfileCount;

    if (!saveWiFiProfiles())
    {
        for (uint8_t i = 0; i < MAX_SAVED_WIFI_PROFILES; ++i)
            savedWiFiProfiles[i] = previousProfiles[i];
        savedWiFiProfileCount = previousCount;
        if (!saveWiFiProfiles())
            Serial.println("ERROR: could not restore Wi-Fi profiles after delete failure.");
        server.send(500, "text/plain; charset=UTF-8", "Не удалось удалить Wi-Fi-профиль из NVS.");
        return;
    }

    if (wasCurrentProfile)
    {
        if (savedWiFiProfileCount == 0)
        {
            // Prevent legacy single-network fields from resurrecting a deleted profile.
            wifiSsid = "";
            wifiPassword = "";
            commonConfigured = false;
        }
        else
        {
            wifiSsid = savedWiFiProfiles[0].ssid;
            wifiPassword = savedWiFiProfiles[0].password;
            dhcp = savedWiFiProfiles[0].dhcp;
            staticIp = savedWiFiProfiles[0].ip;
            subnetMask = savedWiFiProfiles[0].subnet;
            gateway = savedWiFiProfiles[0].gateway;
            dns = savedWiFiProfiles[0].dns;
        }

        if (!saveCommonConfig())
        {
            wifiSsid = oldWifiSsid;
            wifiPassword = oldWifiPassword;
            dhcp = oldDhcp;
            staticIp = oldStaticIp;
            subnetMask = oldSubnetMask;
            gateway = oldGateway;
            dns = oldDns;
            commonConfigured = oldCommonConfigured;

            for (uint8_t i = 0; i < MAX_SAVED_WIFI_PROFILES; ++i)
                savedWiFiProfiles[i] = previousProfiles[i];
            savedWiFiProfileCount = previousCount;

            if (!saveWiFiProfiles())
                Serial.println("ERROR: could not restore Wi-Fi profiles after COMMON config save failure.");
            if (!saveCommonConfig())
                Serial.println("ERROR: could not restore COMMON config after profile delete failure.");

            server.send(500, "text/plain; charset=UTF-8", "Не удалось сохранить обновлённую сетевую конфигурацию. Удаление отменено.");
            return;
        }
    }

    server.sendHeader("Location", "/network", true);
    server.send(303, "text/plain", "");
}


void createDeviceIdIfNeeded();

// Network
bool connectToSavedWiFi(bool keepAP = false);
void startSetupAP();
void startRecoveryAP();

// Wi-Fi scan
int scanWiFiNetworks();
String wifiStatusName(wl_status_t status);
String wifiEncryptionName(wifi_auth_mode_t encryption);

// Web
void registerWebServerRoutes();
void startWebServer();

void handleRoot();
void handleLanguageSave();
void handleCommonStatus();
void handleNetwork();
void handleNetworkNew();
void handleWiFiProfilesPage();
void handleWiFiProfileEditPage();
void handleWiFiProfileUpdate();
void handleWiFiProfileSelectPage();
void handleWiFiProfileConnect();
void handleNetworkScan();
void handleNetworkSave();
void handleNetworkSaveCancel();
void handleWiFiProfileEdit();
void handleWiFiProfileDelete();
void handleSecuritySave();

void handleDevice();
void handleDeviceSave();

void handleApplication();
void handleApplicationProducts();
void handleApplicationTemplates();
void appSettingsPage();
void appTemplateBuilderPage();
void handleApplicationSettings();
void handleTemplateBuilder();
void handleApplicationWebAction();
void handleApplicationWeightStatus();
void handleApplicationFileUpload();
void handleApplicationFileUploadDataForKind(uint8_t catalogKind);
void handleApplicationProductsUploadData();
void handleApplicationTemplatesUploadData();
void handleApplicationPreview();

void handleSecurity();
void handleMaintenance();
void handleCommonConnections();
void handleCommonConnectionsSave();
void handleOTA();
void handleOTAUpload();
void handleOTAUploadData();
void handleResetSettings();
void handleFactoryReset();
void handleRestart();

// Authentication
bool requireWebAuth();
bool requireServiceAuth();
void handleLogin();
void handleCommonUiScript();
void handleCommonHeap();

String safeLoginTarget(const String& target);
String makeAuthToken();
void logAuthEvent(const char* type, bool success, const String& user);


// Bounded-memory HTTP HTML writer. Keeps only a small staging buffer in RAM.
class HtmlStreamWriter
{
public:
    static constexpr size_t BUFFER_CAPACITY = 384;

    explicit HtmlStreamWriter(size_t capacity = BUFFER_CAPACITY) : _length(0)
    {
        (void)capacity; // Capacity is fixed at compile time to avoid heap allocation.
    }

    HtmlStreamWriter& operator+=(const String& value)
    {
        append(value.c_str(), value.length());
        return *this;
    }

    HtmlStreamWriter& operator+=(const char* value)
    {
        if (value)
            append(value, strlen(value));
        return *this;
    }

    HtmlStreamWriter& operator+=(int value)
    {
        char number[12];
        const int length = snprintf(number, sizeof(number), "%d", value);
        if (length > 0)
            append(number, (size_t)length);
        return *this;
    }

    HtmlStreamWriter& operator+=(unsigned long value)
    {
        char number[11];
        const int length = snprintf(number, sizeof(number), "%lu", value);
        if (length > 0)
            append(number, (size_t)length);
        return *this;
    }

    HtmlStreamWriter& operator+=(const IPAddress& address)
    {
        for (uint8_t i = 0; i < 4; ++i)
        {
            if (i > 0)
                append(".", 1);
            *this += (int)address[i];
        }
        return *this;
    }

    void write(const char* data, size_t length)
    {
        append(data, length);
    }

    // Escape HTML metacharacters directly into the bounded output buffer.
    // String and C-string inputs share the same allocation-free implementation.
    void writeEscaped(const String& value)
    {
        writeEscaped(value.c_str(), value.length());
    }

    void writeEscaped(const char* value)
    {
        if (value)
            writeEscaped(value, strlen(value));
    }

    void writeEscaped(const char* data, size_t length)
    {
        if (data == nullptr || length == 0)
            return;

        size_t spanStart = 0;

        for (size_t i = 0; i < length; ++i)
        {
            const char* entity = nullptr;
            size_t entityLength = 0;

            switch (data[i])
            {
                case '&': entity = "&amp;"; entityLength = 5; break;
                case '<': entity = "&lt;"; entityLength = 4; break;
                case '>': entity = "&gt;"; entityLength = 4; break;
                case '"': entity = "&quot;"; entityLength = 6; break;
                case '\'': entity = "&#39;"; entityLength = 5; break;
                default: break;
            }

            if (entity != nullptr)
            {
                if (i > spanStart)
                    append(data + spanStart, i - spanStart);

                append(entity, entityLength);
                spanStart = i + 1;
            }
        }

        if (length > spanStart)
            append(data + spanStart, length - spanStart);
    }

    void flush()
    {
        if (_length == 0)
            return;

        server.sendContent(_buffer, _length);
        _length = 0;
    }

    void finish()
    {
        flush();
        server.sendContent("", 0);
    }

private:
    char _buffer[BUFFER_CAPACITY];
    size_t _length;

    void append(const char* data, size_t length)
    {
        if (data == nullptr || length == 0)
            return;

        while (length > 0)
        {
            const size_t available = BUFFER_CAPACITY - _length;
            const size_t count = (length < available) ? length : available;

            memcpy(_buffer + _length, data, count);
            _length += count;
            data += count;
            length -= count;

            if (_length == BUFFER_CAPACITY)
                flush();
        }
    }
};
void htmlHeaderStream(HtmlStreamWriter& html, const String& title);
void htmlFooterStream(HtmlStreamWriter& html);
bool saveUiLanguage();


// ============================================================
// APPLICATION API
// ============================================================

void appSetup();
void appLoop();
int appStop();
void commonPublishApplicationWeightSnapshot(float weightKg, bool hasWeight, bool stable, bool uartReady);
bool commonReadApplicationWeightSnapshot(CommonApplicationWeightSnapshot& snapshot);

// APPLICATION reports lifecycle changes through this COMMON-owned boundary.
bool commonReportApplicationState(ApplicationLifecycleState state, int errorCode = 0);
bool commonRequestApplicationStop();
bool commonRequestApplicationRestart();

void appLoadConfig();
void appSaveConfig();
bool appResetConfig();

bool appFactoryReset();

void appWebPage();
bool appHandleWebAction(const char* action, const char* payload, size_t payloadLength);
bool appHandleCatalogItem(const char* action, const char* payload, size_t payloadLength,
                          uint8_t* output, size_t outputCapacity,
                          size_t& outputLength, uint8_t& outputType);
bool appHandleFileUpload(const CommonAppFileUploadRequest& request);

// COMMON-owned bounded web-action mailbox API.
bool commonSubmitApplicationWebAction(const char* action, const char* payload,
                                      size_t payloadLength, uint32_t& sequence);
bool commonTakeApplicationWebAction(CommonApplicationWebAction& action);
void commonCompleteApplicationWebAction(uint32_t sequence, bool succeeded);
CommonApplicationWebActionState commonGetApplicationWebActionState(uint32_t sequence);

// Stage one bounded command from the COMMON HTTP handler. A pending or
// executing command occupies the single slot; callers receive HTTP 409 when busy.
bool commonSubmitApplicationWebAction(const char* action, const char* payload,
                                      size_t payloadLength, uint32_t& sequence)
{
    CommonApplicationWebAction prepared = {};
    if (!commonAppWebActionPrepare(prepared, 1, action, payload, payloadLength))
        return false;

    portENTER_CRITICAL(&applicationWebActionMux);
    if (applicationWebActionState == CommonApplicationWebActionState::PENDING
        || applicationWebActionState == CommonApplicationWebActionState::PROCESSING)
    {
        portEXIT_CRITICAL(&applicationWebActionMux);
        return false;
    }

    ++applicationWebActionNextSequence;
    if (applicationWebActionNextSequence == 0) ++applicationWebActionNextSequence;
    prepared.sequence = applicationWebActionNextSequence;
    applicationWebAction = prepared;
    applicationWebActionState = CommonApplicationWebActionState::PENDING;
    sequence = prepared.sequence;
    portEXIT_CRITICAL(&applicationWebActionMux);
    return true;
}

// Called only by the APPLICATION worker. The command is copied while locked;
// application code runs after leaving the critical section.
bool commonTakeApplicationWebAction(CommonApplicationWebAction& action)
{
    portENTER_CRITICAL(&applicationWebActionMux);
    if (applicationWebActionState != CommonApplicationWebActionState::PENDING)
    {
        portEXIT_CRITICAL(&applicationWebActionMux);
        return false;
    }
    action = applicationWebAction;
    applicationWebActionState = CommonApplicationWebActionState::PROCESSING;
    portEXIT_CRITICAL(&applicationWebActionMux);
    return true;
}

void commonCompleteApplicationWebAction(uint32_t sequence, bool succeeded)
{
    portENTER_CRITICAL(&applicationWebActionMux);
    if (applicationWebActionState == CommonApplicationWebActionState::PROCESSING
        && applicationWebAction.sequence == sequence)
    {
        applicationWebActionState = succeeded
            ? CommonApplicationWebActionState::COMPLETED
            : CommonApplicationWebActionState::FAILED;
    }
    portEXIT_CRITICAL(&applicationWebActionMux);
}

CommonApplicationWebActionState commonGetApplicationWebActionState(uint32_t sequence)
{
    if (sequence == 0) return CommonApplicationWebActionState::EMPTY;
    portENTER_CRITICAL(&applicationWebActionMux);
    const CommonApplicationWebActionState result =
        applicationWebAction.sequence == sequence
            ? applicationWebActionState
            : CommonApplicationWebActionState::EMPTY;
    portEXIT_CRITICAL(&applicationWebActionMux);
    return result;
}

static bool applicationFileUploadHttpError = false;
static uint8_t applicationFileUploadErrorStage = 0;
static uint8_t applicationFileUploadSubmitError = 0;
static uint8_t applicationFileUploadAppError = 0;

// COMMON submits a borrowed HTTP chunk and waits until APPLICATION has
// finished consuming it. A pending request can be cancelled on timeout; once
// PROCESSING starts, the caller waits for the bounded LittleFS operation so
// the WebServer-owned buffer is never referenced after callback return.
static bool commonSubmitApplicationFileUpload(
    const CommonAppFileUploadRequest& request)
{
    applicationFileUploadSubmitError = 0;
    if (!commonAppFileUploadRequestValid(request)) {
        applicationFileUploadSubmitError = 1;
        return false;
    }
    uint32_t sequence = 0;
    portENTER_CRITICAL(&applicationFileUploadMux);
    if (applicationFileUploadState == CommonAppFileUploadState::PENDING ||
        applicationFileUploadState == CommonAppFileUploadState::PROCESSING)
    {
        portEXIT_CRITICAL(&applicationFileUploadMux);
        applicationFileUploadSubmitError = 2;
        return false;
    }
    ++applicationFileUploadNextSequence;
    if (applicationFileUploadNextSequence == 0) ++applicationFileUploadNextSequence;
    sequence = applicationFileUploadNextSequence;
    applicationFileUploadRequest = request;
    applicationFileUploadSequence = sequence;
    applicationFileUploadState = CommonAppFileUploadState::PENDING;
    portEXIT_CRITICAL(&applicationFileUploadMux);

    const TickType_t waitStarted = xTaskGetTickCount();
    const TickType_t pendingTimeout = pdMS_TO_TICKS(10000);
    for (;;)
    {
        portENTER_CRITICAL(&applicationFileUploadMux);
        const CommonAppFileUploadState state = applicationFileUploadSequence == sequence
            ? applicationFileUploadState : CommonAppFileUploadState::FAILED;
        if (state == CommonAppFileUploadState::COMPLETE ||
            state == CommonAppFileUploadState::FAILED)
        {
            portEXIT_CRITICAL(&applicationFileUploadMux);
            if (state != CommonAppFileUploadState::COMPLETE &&
                applicationFileUploadSubmitError < 10)
                applicationFileUploadSubmitError = 4;
            return state == CommonAppFileUploadState::COMPLETE;
        }
        if (state == CommonAppFileUploadState::PENDING &&
            (TickType_t)(xTaskGetTickCount() - waitStarted) >= pendingTimeout)
        {
            applicationFileUploadState = CommonAppFileUploadState::FAILED;
            memset(&applicationFileUploadRequest, 0, sizeof(applicationFileUploadRequest));
            portEXIT_CRITICAL(&applicationFileUploadMux);
            applicationFileUploadSubmitError = 3;
            return false;
        }
        portEXIT_CRITICAL(&applicationFileUploadMux);
        // Do not time out after PROCESSING: the borrowed upload buffer must
        // remain valid until the APPLICATION owner has completed the write.
        vTaskDelay(1);
    }
}

// APPLICATION-only dequeue and completion functions.
static bool commonTakeApplicationFileUpload(
    CommonAppFileUploadRequest& request, uint32_t& sequence)
{
    portENTER_CRITICAL(&applicationFileUploadMux);
    if (applicationFileUploadState != CommonAppFileUploadState::PENDING)
    {
        portEXIT_CRITICAL(&applicationFileUploadMux);
        return false;
    }
    request = applicationFileUploadRequest;
    sequence = applicationFileUploadSequence;
    applicationFileUploadState = CommonAppFileUploadState::PROCESSING;
    portEXIT_CRITICAL(&applicationFileUploadMux);
    return true;
}

static void commonCompleteApplicationFileUpload(uint32_t sequence, bool succeeded)
{
    portENTER_CRITICAL(&applicationFileUploadMux);
    if (applicationFileUploadSequence == sequence &&
        applicationFileUploadState == CommonAppFileUploadState::PROCESSING)
    {
        applicationFileUploadState = succeeded
            ? CommonAppFileUploadState::COMPLETE
            : CommonAppFileUploadState::FAILED;
        memset(&applicationFileUploadRequest, 0, sizeof(applicationFileUploadRequest));
    }
    portEXIT_CRITICAL(&applicationFileUploadMux);
}

// Persistent APPLICATION worker. Stop/restart is cooperative: the task is
// never deleted during an ordinary stop and keeps the same handle.
static void applicationRuntimeTask(void* parameter)
{
    (void)parameter;

    for (;;)
    {
        appSetup();
        ++applicationSetupCount;
        applicationLastLoopAtMs = millis();
        applicationHeartbeatFaultReported = false;
        applicationHeartbeatTestFreeze = false;
        applicationUnexpectedExitRequested = false;

        // Report successful setup to COMMON. The control state is changed
        // only when COMMON consumes this event from the bounded queue.
        while (!commonReportApplicationSetupComplete())
        {
            vTaskDelay(pdMS_TO_TICKS(APPLICATION_TASK_YIELD_MS));
        }

        // A stop request may arrive while appSetup() is executing.
        while (ulTaskNotifyTake(pdTRUE, 0) == 0)
        {
            if (applicationUnexpectedExitRequested)
            {
                // Test-only abnormal-exit simulation: deliberately skip appStop()
                // and the normal STOPPED lifecycle acknowledgement.
                applicationTaskExited = true;
                vTaskDelete(nullptr);
                return;
            }

            CommonAppFileUploadRequest fileUpload = {};
            uint32_t fileUploadSequence = 0;
            if (commonTakeApplicationFileUpload(fileUpload, fileUploadSequence))
            {
                applicationFileUploadAppError = 0;
                const bool uploadSucceeded = appHandleFileUpload(fileUpload);
                if (!uploadSucceeded)
                    applicationFileUploadSubmitError = static_cast<uint8_t>(10 + applicationFileUploadAppError);
                commonCompleteApplicationFileUpload(fileUploadSequence, uploadSucceeded);
            }

            CommonApplicationWebAction webAction = {};
            if (commonTakeApplicationWebAction(webAction))
            {
                applicationCatalogResponseLength = 0;
                applicationCatalogResponseType = 0;
                const bool catalogSucceeded = appHandleCatalogItem(
                    webAction.name, webAction.payload, webAction.payloadLength,
                    applicationCatalogResponse, sizeof(applicationCatalogResponse),
                    applicationCatalogResponseLength, applicationCatalogResponseType);
                const bool actionSucceeded = catalogSucceeded || appHandleWebAction(
                    webAction.name, webAction.payload, webAction.payloadLength);
                commonCompleteApplicationWebAction(webAction.sequence, actionSucceeded);
            }

            appLoop();
            ++applicationLoopCount;
            if (!applicationHeartbeatTestFreeze)
            {
                applicationLastLoopAtMs = millis();
            }

            if (applicationUnexpectedExitRequested)
            {
                // Deliberately emulate an unexpected worker exit after callback return.
                applicationTaskExited = true;
                vTaskDelete(nullptr);
                return;
            }

            // Check for stop before beginning another callback. The delay
            // also gives COMMON time to service its own loop.
            if (ulTaskNotifyTake(pdTRUE, 0) == 0)
            {
                vTaskDelay(pdMS_TO_TICKS(APPLICATION_TASK_YIELD_MS));
            }
            else
            {
                break;
            }
        }

        // appStop returns zero on success or an APPLICATION-defined error
        // code. The STOPPED report is both the worker acknowledgement and
        // the final cleanup result, so COMMON cannot overwrite the error.
        const int stopErrorCode = appStop();

        // Do not lose the acknowledgement if the bounded report queue is
        // temporarily full.
        while (!commonReportApplicationState(
            ApplicationLifecycleState::STOPPED, stopErrorCode))
        {
            vTaskDelay(pdMS_TO_TICKS(APPLICATION_TASK_YIELD_MS));
        }

        // Wait until COMMON has processed STOPPED and explicitly requests
        // restart. The task handle remains valid while blocked here.
        ulTaskNotifyTake(pdTRUE, portMAX_DELAY);
    }
}

static bool applicationRuntimeStart()
{
    // The empty placeholder must remain STARTING until real APPLICATION code
    // explicitly reports RUNNING (or another meaningful state).
    if (!commonApplyApplicationState(ApplicationLifecycleState::STARTING, 0))
    {
        return false;
    }

    applicationLifecycleQueue = xQueueCreate(
        APPLICATION_LIFECYCLE_QUEUE_LENGTH,
        sizeof(ApplicationLifecycleReport)
    );

    if (applicationLifecycleQueue == nullptr)
    {
        commonApplyApplicationState(
            ApplicationLifecycleState::FAULTED,
            APPLICATION_ERROR_QUEUE_CREATE
        );
        Serial.println("APPLICATION runtime: lifecycle queue creation failed.");
        return false;
    }

    ApplicationRuntimeControlState nextState =
        applicationRuntimeControlState;

    if (!commonGetNextApplicationRuntimeControlState(
            applicationRuntimeControlState,
            ApplicationRuntimeControlEvent::TASK_CREATED,
            nextState))
    {
        vQueueDelete(applicationLifecycleQueue);
        applicationLifecycleQueue = nullptr;
        commonApplyApplicationState(
            ApplicationLifecycleState::FAULTED,
            APPLICATION_ERROR_TASK_CREATE
        );
        return false;
    }

    applicationRuntimeControlState = nextState;
    applicationTaskExited = false;
    applicationUnexpectedExitRequested = false;

    const BaseType_t taskResult = xTaskCreate(
        applicationRuntimeTask,
        "APPLICATION",
        APPLICATION_TASK_STACK_BYTES,
        nullptr,
        APPLICATION_TASK_PRIORITY,
        &applicationTaskHandle
    );

    if (taskResult != pdPASS || applicationTaskHandle == nullptr)
    {
        ApplicationRuntimeControlState failedState =
            applicationRuntimeControlState;
        if (commonGetNextApplicationRuntimeControlState(
                applicationRuntimeControlState,
                ApplicationRuntimeControlEvent::TASK_FAILED,
                failedState))
        {
            applicationRuntimeControlState = failedState;
        }

        vQueueDelete(applicationLifecycleQueue);
        applicationLifecycleQueue = nullptr;

        commonApplyApplicationState(
            ApplicationLifecycleState::FAULTED,
            APPLICATION_ERROR_TASK_CREATE
        );
        Serial.println("APPLICATION runtime: task creation failed.");
        return false;
    }

    Serial.println("APPLICATION runtime task started.");
    return true;
}

// COMMON-context API. Requests are accepted only in STARTING or ACTIVE.
bool commonRequestApplicationStop()
{
    if (applicationTaskHandle == nullptr)
    {
        return false;
    }

    ApplicationRuntimeControlState nextState =
        applicationRuntimeControlState;

    if (!commonGetNextApplicationRuntimeControlState(
            applicationRuntimeControlState,
            ApplicationRuntimeControlEvent::REQUEST_STOP,
            nextState))
    {
        return false;
    }

    applicationRuntimeControlState = nextState;
    xTaskNotifyGive(applicationTaskHandle);
    return true;
}

// COMMON-context API. A cooperative STOPPED/FAULTED worker is reused.
// If the worker exited unexpectedly, its handle is null and a replacement
// FreeRTOS task must be created. COMMON itself is never restarted.
bool commonRequestApplicationRestart()
{
    const bool createReplacementTask =
        commonApplicationRestartRequiresNewTask(
            applicationRuntimeControlState,
            applicationTaskHandle != nullptr
        );

    // A missing handle is valid only for the unexpected-exit recovery path.
    if (applicationTaskHandle == nullptr && !createReplacementTask)
    {
        return false;
    }

    // The lifecycle queue survives an unexpected worker exit and is reused.
    if (createReplacementTask && applicationLifecycleQueue == nullptr)
    {
        Serial.println("APPLICATION restart rejected: lifecycle queue is unavailable.");
        return false;
    }

    ApplicationRuntimeControlState nextState =
        applicationRuntimeControlState;

    if (!commonGetNextApplicationRuntimeControlState(
            applicationRuntimeControlState,
            ApplicationRuntimeControlEvent::REQUEST_RESTART,
            nextState))
    {
        return false;
    }

    if (!commonApplyApplicationState(ApplicationLifecycleState::STARTING, 0))
    {
        return false;
    }

    applicationRuntimeControlState = nextState;
    applicationHeartbeatFaultReported = false;

    if (createReplacementTask)
    {
        // The previous worker no longer exists. Discard any reports left by it
        // before the new worker starts, so stale lifecycle events cannot affect
        // the replacement task's state.
        xQueueReset(applicationLifecycleQueue);

        applicationTaskExited = false;
        applicationUnexpectedExitRequested = false;
        applicationHeartbeatTestFreeze = false;
        applicationLastLoopAtMs = 0;

        TaskHandle_t replacementTaskHandle = nullptr;
        const BaseType_t taskResult = xTaskCreate(
            applicationRuntimeTask,
            "APPLICATION",
            APPLICATION_TASK_STACK_BYTES,
            nullptr,
            APPLICATION_TASK_PRIORITY,
            &replacementTaskHandle
        );

        if (taskResult != pdPASS || replacementTaskHandle == nullptr)
        {
            applicationTaskHandle = nullptr;

            ApplicationRuntimeControlState failedState =
                applicationRuntimeControlState;
            if (commonGetNextApplicationRuntimeControlState(
                    applicationRuntimeControlState,
                    ApplicationRuntimeControlEvent::TASK_FAILED,
                    failedState))
            {
                applicationRuntimeControlState = failedState;
            }

            commonApplyApplicationState(
                ApplicationLifecycleState::FAULTED,
                APPLICATION_ERROR_TASK_CREATE
            );
            Serial.println("APPLICATION recovery failed: replacement task creation failed.");
            return false;
        }

        applicationTaskHandle = replacementTaskHandle;
        Serial.println("APPLICATION recovery: replacement task created.");
        return true;
    }

    // Normal cooperative restart: retain the same task and signal it.
    xTaskNotifyGive(applicationTaskHandle);
    Serial.println("APPLICATION restart request accepted.");
    return true;
}

#if CT_RUNTIME_TEST_CONSOLE
static const char* commonApplicationTaskStateName()
{
    if (applicationTaskHandle == nullptr)
    {
        return "NO_HANDLE";
    }

    switch (eTaskGetState(applicationTaskHandle))
    {
        case eRunning: return "RUNNING";
        case eReady: return "READY";
        case eBlocked: return "BLOCKED";
        case eSuspended: return "SUSPENDED";
        case eDeleted: return "DELETED";
        default: return "UNKNOWN";
    }
}

static const char* commonApplicationRuntimeControlStateName()
{
    switch (applicationRuntimeControlState)
    {
        case ApplicationRuntimeControlState::NOT_CREATED: return "NOT_CREATED";
        case ApplicationRuntimeControlState::STARTING: return "STARTING";
        case ApplicationRuntimeControlState::ACTIVE: return "ACTIVE";
        case ApplicationRuntimeControlState::STOP_REQUESTED: return "STOP_REQUESTED";
        case ApplicationRuntimeControlState::STOPPED: return "STOPPED";
        case ApplicationRuntimeControlState::FAULTED: return "FAULTED";
        default: return "UNKNOWN";
    }
}

static void commonPrintApplicationRuntimeTestStatus()
{
    Serial.println();
    Serial.println("=== CT APPLICATION RUNTIME TEST ===");
    Serial.print("COMMON lifecycle: ");
    Serial.println(commonLifecycleStateName());
    Serial.print("APPLICATION lifecycle: ");
    Serial.println(commonApplicationStateName());
    Serial.print("Runtime control: ");
    Serial.println(commonApplicationRuntimeControlStateName());
    Serial.print("APPLICATION last error code: ");
    Serial.println(applicationLastErrorCode);
    Serial.print("Web server started: ");
    Serial.println(commonWebServerStarted ? "YES" : "NO");
    Serial.print("Wi-Fi connected: ");
    Serial.println(WiFi.status() == WL_CONNECTED ? "YES" : "NO");
    Serial.print("Free heap: ");
    Serial.println(ESP.getFreeHeap());
    Serial.print("APPLICATION task state: ");
    Serial.println(commonApplicationTaskStateName());
    Serial.print("APPLICATION stack high-water (FreeRTOS units): ");
    Serial.println(
        applicationTaskHandle != nullptr
        ? uxTaskGetStackHighWaterMark(applicationTaskHandle)
        : 0
    );
    Serial.print("APPLICATION setup count: ");
    Serial.println(applicationSetupCount);
    Serial.print("APPLICATION loop count: ");
    Serial.println(applicationLoopCount);
    Serial.print("APPLICATION last loop at ms: ");
    Serial.println(applicationLastLoopAtMs);
    Serial.print("Lifecycle queue overflows: ");
    Serial.println(applicationLifecycleQueueOverflowCount);
    Serial.println("Commands: s=stop, r=restart, i=status, t=timeout test, x=exit test, ?=help");
    Serial.println("===================================");
}

static void commonProcessApplicationRuntimeTestConsole()
{
    while (Serial.available() > 0)
    {
        const char command = static_cast<char>(Serial.read());

        if (command == '\r' || command == '\n' || command == ' ')
        {
            continue;
        }

        switch (command)
        {
            case 's':
            case 'S':
                Serial.println(
                    commonRequestApplicationStop()
                    ? "APPLICATION stop request accepted."
                    : "APPLICATION stop request rejected."
                );
                break;

            case 'r':
            case 'R':
                Serial.println(
                    commonRequestApplicationRestart()
                    ? "APPLICATION restart request accepted."
                    : "APPLICATION restart request rejected."
                );
                break;

            case 'i':
            case 'I':
                commonPrintApplicationRuntimeTestStatus();
                break;

            case 'x':
            case 'X':
                if (applicationTaskHandle != nullptr
                    && applicationRuntimeControlState == ApplicationRuntimeControlState::ACTIVE)
                {
                    applicationUnexpectedExitRequested = true;
                    Serial.println("APPLICATION unexpected-exit test requested.");
                }
                else
                {
                    Serial.println("APPLICATION unexpected-exit test rejected.");
                }
                break;

            case 't':
            case 'T':
                // Test-only fault injection: keep the task running but freeze
                // its heartbeat so COMMON can detect a timeout after 10 seconds.
                applicationLastLoopAtMs = millis();
                applicationHeartbeatTestFreeze = true;
                Serial.println("APPLICATION heartbeat frozen; wait 10 seconds, then send 'i'.");
                break;

            case '?':
                Serial.println("Commands: s=stop, r=restart, i=status, t=inject timeout, x=unexpected exit");
                break;

            default:
                Serial.println("Unknown command. Send '?' for help.");
                break;
        }
    }
}
#endif

// APPLICATION may set its optional header label; empty means no app suffix.
void commonSetAppHeaderInfo(const char* info);

// COMMON public API used by Discovery
const String& commonGetDeviceId();
const String& commonGetSerialNumber();
const String& commonGetDeviceName();
bool commonWiFiConnected();
IPAddress commonGetIPAddress();
const String& commonGetLanguage();


// ============================================================
// COMMON — DEVICE ID
// ============================================================

void createDeviceIdIfNeeded()
{
    if (!commonConfigReadyForWrite)
    {
        Serial.println("WARNING: Device ID creation skipped because COMMON NVS was not loaded safely.");
        return;
    }

    if (deviceId.length() > 0) {
        return;
    }

    uint64_t chipId = ESP.getEfuseMac();

    char idBuffer[20];

    snprintf(
        idBuffer,
        sizeof(idBuffer),
        "CTRL-%06llX",
        chipId & 0xFFFFFFULL
    );

    deviceId = idBuffer;

    if (!saveCommonConfig())
    {
        Serial.println("ERROR: Device ID was created in RAM but could not be saved to COMMON NVS.");
    }

    Serial.println("Device ID created:");
    Serial.println(deviceId);
}


// ============================================================
// COMMON — LOAD CONFIGURATION
// ============================================================

void loadCommonConfig()
{
    commonConfigReadyForWrite = false;

    if (!commonNVS.begin(COMMON_NVS_NAME, false))
    {
        Serial.println("ERROR: cannot open COMMON NVS for reading. Using safe default configuration.");

        deviceId = "";
        serialNumber = "";
        deviceName = "ESP32 Controller";
        controllerType = "ESP32";
        wifiSsid = "";
        wifiPassword = "";
        webPassword = DEFAULT_WEB_PASSWORD;
        servicePassword = DEFAULT_SERVICE_PASSWORD;
        dhcp = true;
        staticIp = "192.168.1.101";
        subnetMask = "255.255.255.0";
        gateway = "192.168.1.1";
        dns = "192.168.1.1";
        portForwardEnabled = false;
        externalIp = "";
        externalPort = 0;
        commonConfigured = false;
        uiLanguage = "en";
        return;
    }

    deviceId = commonNVS.getString(
        "deviceId",
        ""
    );

    serialNumber = commonNVS.getString(
        "serial",
        ""
    );

    deviceName = commonNVS.getString(
        "deviceName",
        "ESP32 Controller"
    );

    controllerType = commonNVS.getString(
        "ctrlType",
        "ESP32"
    );

    wifiSsid = commonNVS.getString(
        "wifiSsid",
        ""
    );

    wifiPassword = commonNVS.getString(
        "wifiPass",
        ""
    );

    webPassword = commonNVS.getString(
        "webPass",
        DEFAULT_WEB_PASSWORD
    );

    servicePassword = commonNVS.getString(
        "servicePass",
        DEFAULT_SERVICE_PASSWORD
    );

    if (webPassword.length() < MIN_PASSWORD_LENGTH)
    {
        webPassword = DEFAULT_WEB_PASSWORD;
    }

    if (servicePassword.length() < MIN_PASSWORD_LENGTH)
    {
        servicePassword = DEFAULT_SERVICE_PASSWORD;
    }

    dhcp = commonNVS.getBool(
        "dhcp",
        true
    );

    staticIp = commonNVS.getString(
        "staticIp",
        "192.168.1.101"
    );

    subnetMask = commonNVS.getString(
        "subnet",
        "255.255.255.0"
    );

    gateway = commonNVS.getString(
        "gateway",
        "192.168.1.1"
    );

    dns = commonNVS.getString(
        "dns",
        "192.168.1.1"
    );

    portForwardEnabled = commonNVS.getBool(
        "portForward",
        false
    );

    externalIp = commonNVS.getString(
        "externalIp",
        ""
    );

    externalPort = commonNVS.getUShort(
        "externalPort",
        0
    );

    commonConfigured = commonNVS.getBool(
        "configured",
        false
    );

    uiLanguage = commonNVS.getString("language", "en");
    if (uiLanguage != "en" && uiLanguage != "uk" && uiLanguage != "ru")
    {
        uiLanguage = "en";
    }

    commonNVS.end();
    commonConfigReadyForWrite = true;
}


// ============================================================
// COMMON — SAVE CONFIGURATION
// ============================================================

bool saveCommonConfig()
{
    if (!commonConfigReadyForWrite)
    {
        Serial.println("ERROR: COMMON NVS write blocked because configuration was not loaded successfully or explicitly reset.");
        return false;
    }

    if (!commonNVS.begin(COMMON_NVS_NAME, false))
    {
        Serial.println("ERROR: cannot open COMMON NVS for writing.");
        return false;
    }

    // putString() returns the string length. A successful empty-string write
    // therefore returns 0, so verify key existence and the stored value.
    auto putStringVerified = [](const char* key, const String& value) -> bool
    {
        commonNVS.putString(key, value);
        return commonNVS.isKey(key) && commonNVS.getString(key, "") == value;
    };

    bool ok = true;

    ok = putStringVerified("deviceId", deviceId) && ok;
    ok = putStringVerified("serial", serialNumber) && ok;
    ok = putStringVerified("deviceName", deviceName) && ok;
    ok = putStringVerified("ctrlType", controllerType) && ok;
    ok = putStringVerified("wifiSsid", wifiSsid) && ok;
    ok = putStringVerified("wifiPass", wifiPassword) && ok;
    ok = putStringVerified("webPass", webPassword) && ok;
    ok = putStringVerified("servicePass", servicePassword) && ok;

    ok = (commonNVS.putBool("dhcp", dhcp) > 0) && ok;
    ok = putStringVerified("staticIp", staticIp) && ok;
    ok = putStringVerified("subnet", subnetMask) && ok;
    ok = putStringVerified("gateway", gateway) && ok;
    ok = putStringVerified("dns", dns) && ok;

    ok = (commonNVS.putBool("portForward", portForwardEnabled) > 0) && ok;
    ok = putStringVerified("externalIp", externalIp) && ok;
    ok = (commonNVS.putUShort("externalPort", externalPort) > 0) && ok;
    ok = (commonNVS.putBool("configured", commonConfigured) > 0) && ok;
    ok = putStringVerified("language", uiLanguage) && ok;

    commonNVS.end();

    if (!ok)
    {
        Serial.println("ERROR: one or more COMMON NVS values were not saved or verified.");
    }

    return ok;
}


bool saveUiLanguage()
{
    if (!commonConfigReadyForWrite)
    {
        Serial.println("ERROR: interface language write blocked because COMMON configuration is not ready.");
        return false;
    }

    if (!commonNVS.begin(COMMON_NVS_NAME, false))
    {
        Serial.println("ERROR: cannot open COMMON NVS to save interface language.");
        return false;
    }

    bool saved = commonNVS.putString("language", uiLanguage) > 0;
    commonNVS.end();

    if (!saved)
    {
        Serial.println("ERROR: interface language was not saved to COMMON NVS.");
    }

    return saved;
}


// ============================================================
// COMMON — RESET CONFIGURATION
// ============================================================

bool resetCommonConfig()
{
    if (!commonNVS.begin(COMMON_NVS_NAME, false))
    {
        Serial.println("ERROR: cannot open COMMON NVS for reset.");
        return false;
    }

    bool cleared = commonNVS.clear();
    commonNVS.end();

    if (!cleared)
    {
        Serial.println("ERROR: failed to clear COMMON NVS.");
        return false;
    }

    // The previous configuration is intentionally erased; defaults may now be written.
    commonConfigReadyForWrite = true;

    deviceName = "ESP32 Controller";
    controllerType = "ESP32";

    wifiSsid = "";
    wifiPassword = "";

    webPassword = DEFAULT_WEB_PASSWORD;
    servicePassword = DEFAULT_SERVICE_PASSWORD;

    dhcp = true;

    staticIp = "192.168.1.101";
    subnetMask = "255.255.255.0";
    gateway = "192.168.1.1";
    dns = "192.168.1.1";

    portForwardEnabled = false;
    externalIp = "";
    externalPort = 0;

    commonConfigured = false;
    uiLanguage = "en";

    if (!saveCommonConfig())
    {
        Serial.println("ERROR: COMMON defaults are active in RAM but could not be saved to NVS.");
        return false;
    }

    return true;
}


// ============================================================
// COMMON — CONNECT TO SAVED WI-FI
// ============================================================

bool connectToSavedWiFi(bool keepAP)
{
    if (wifiSsid.length() == 0)
    {
        Serial.println("Wi-Fi SSID is empty.");
        return false;
    }

    Serial.println();
    Serial.println("========================================");
    Serial.println("CONNECTING TO SAVED WI-FI");
    Serial.println("========================================");

    Serial.print("SSID: ");
    Serial.println(wifiSsid);

    Serial.print("Password: ");
    Serial.println(
        wifiPassword.length() > 0 ? "(set)" : "(empty)"
    );

    Serial.print("IP mode: ");
    Serial.println(dhcp ? "DHCP" : "STATIC");

    if (dhcp)
    {
        Serial.println("DHCP configuration will be used.");
    }
    else
    {
        Serial.print("Static IP: ");
        Serial.println(staticIp);
        Serial.print("Subnet: ");
        Serial.println(subnetMask);
        Serial.print("Gateway: ");
        Serial.println(gateway);
        Serial.print("DNS: ");
        Serial.println(dns);
    }

    WiFi.mode(keepAP ? WIFI_AP_STA : WIFI_STA);

    if (dhcp)
    {
        WiFi.config(
            INADDR_NONE,
            INADDR_NONE,
            INADDR_NONE
        );
    }
    else
    {
        IPAddress ip;
        IPAddress mask;
        IPAddress gw;
        IPAddress dnsAddress;

        if (
            ip.fromString(staticIp) &&
            mask.fromString(subnetMask) &&
            gw.fromString(gateway) &&
            dnsAddress.fromString(dns)
        )
        {
            WiFi.config(
                ip,
                gw,
                mask,
                dnsAddress
            );
        }
        else
        {
            Serial.println(
                "ERROR: Invalid static network configuration."
            );
            return false;
        }
    }

    Serial.println("Calling WiFi.begin()...");

    WiFi.begin(
        wifiSsid.c_str(),
        wifiPassword.c_str()
    );

    for (
        int attempt = 1;
        attempt <= WIFI_MAX_ATTEMPTS;
        attempt++
    )
    {
        Serial.print("Wi-Fi attempt ");
        Serial.print(attempt);
        Serial.print("/");
        Serial.println(WIFI_MAX_ATTEMPTS);

        delay(WIFI_ATTEMPT_DELAY);

        wl_status_t status = WiFi.status();

        Serial.print("  status=");
        Serial.print((int)status);
        Serial.print(" (");
        Serial.print(wifiStatusName(status));
        Serial.println(")");

        if (status == WL_CONNECTED)
        {
            Serial.println();
            Serial.println("Wi-Fi connected.");

            Serial.print("IP address: ");
            Serial.println(WiFi.localIP());

            Serial.print("Gateway: ");
            Serial.println(WiFi.gatewayIP());

            Serial.print("Subnet: ");
            Serial.println(WiFi.subnetMask());

            Serial.print("DNS: ");
            Serial.println(WiFi.dnsIP());

            Serial.print("RSSI: ");
            Serial.print(WiFi.RSSI());
            Serial.println(" dBm");

            Serial.print("Channel: ");
            Serial.println(WiFi.channel());

            Serial.print("BSSID: ");
            Serial.println(WiFi.BSSIDstr());

            currentMode = "NORMAL";
            return true;
        }
    }

    wl_status_t finalStatus = WiFi.status();

    Serial.println();
    Serial.println("Wi-Fi connection failed.");

    Serial.print("Final status: ");
    Serial.print((int)finalStatus);
    Serial.print(" (");
    Serial.print(wifiStatusName(finalStatus));
    Serial.println(")");

    Serial.println(
        "Possible reason category is indicated by "
        "the final WiFi.status() value."
    );

    Serial.println("========================================");

    return false;
}


// ============================================================
// COMMON — START SETUP AP
// ============================================================

void startSetupAP()
{
    currentMode = "SETUP";

    Serial.println();
    Serial.println(
        "========================================"
    );

    Serial.println(
        "COMMON AP MODE"
    );

    Serial.println(
        "========================================"
    );

    Serial.print(
        "AP SSID: "
    );

    Serial.println(deviceId);

    Serial.print(
        "AP PASSWORD: "
    );

    Serial.println(AP_PASSWORD);

    Serial.print(
        "AP IP: "
    );

    Serial.println(apIP);

    // AP + STA:
    // allows Wi-Fi scanning while AP remains active.

    // Recovery should remain reachable even when the saved router is absent.
    // Stop the failed STA attempt and start AP-only; the network scan handler
    // may temporarily enable AP+STA when the user explicitly requests a scan.
    Serial.println("Recovery: disconnecting failed STA before starting AP.");
    WiFi.disconnect(false, false);
    WiFi.mode(WIFI_AP);
    delay(100);

    bool configResult =
        WiFi.softAPConfig(
            apIP,
            apGateway,
            apSubnet
        );

    Serial.print(
        "AP config: "
    );

    Serial.println(
        configResult
        ? "OK"
        : "FAILED"
    );

    bool apStarted =
        WiFi.softAP(
            deviceId.c_str(),
            AP_PASSWORD
        );

    Serial.print(
        "AP start: "
    );

    Serial.println(
        apStarted
        ? "OK"
        : "FAILED"
    );

    if (apStarted)
    {
        Serial.print(
            "AP SSID actual: "
        );

        Serial.println(
            WiFi.softAPSSID()
        );

        Serial.print(
            "AP IP actual: "
        );

        Serial.println(
            WiFi.softAPIP()
        );
    }

    Serial.println(
        "----------------------------------------"
    );

    Serial.print(
        "MODE: "
    );

    Serial.println(
        currentMode
    );

    Serial.println(
        "========================================"
    );
}


// ============================================================
// COMMON — START RECOVERY AP
// ============================================================

void startRecoveryAP()
{
    currentMode = "RECOVERY";
    commonWifiHadIP = false;
    commonWifiDisconnectedAfterIP = false;
    commonWifiRecoveryPending = false;
    commonWifiRecoveryState = CommonWiFiRecoveryState::RECOVERY_WAIT;
    commonWifiRecoveryProfileIndex = 0;
    commonWifiRecoveryNextAttemptAt = millis() + COMMON_WIFI_RECOVERY_RETRY_INTERVAL_MS;

    Serial.println();
    Serial.println(
        "========================================"
    );

    Serial.println(
        "COMMON RECOVERY AP MODE"
    );

    Serial.println(
        "========================================"
    );

    Serial.println(
        "Saved configuration is preserved."
    );

    Serial.print(
        "AP SSID: "
    );

    Serial.println(deviceId);

    Serial.print(
        "AP PASSWORD: "
    );

    Serial.println(AP_PASSWORD);

    Serial.print(
        "AP IP: "
    );

    Serial.println(apIP);

    // Recovery must be independent of the failed saved-network connection.
    // Stop STA and keep only the recovery access point active.
    Serial.println("WIFI DIAG: disconnecting STA before recovery AP");
    WiFi.disconnect(true, true);
    WiFi.mode(WIFI_AP);
    delay(100);
    Serial.print("WIFI DIAG: mode switched to AP-only; heap=");
    Serial.println(ESP.getFreeHeap());

    bool configResult =
        WiFi.softAPConfig(
            apIP,
            apGateway,
            apSubnet
        );

    Serial.print(
        "AP config: "
    );

    Serial.println(
        configResult
        ? "OK"
        : "FAILED"
    );

    bool apStarted =
        WiFi.softAP(
            deviceId.c_str(),
            AP_PASSWORD
        );

    Serial.print(
        "AP start: "
    );

    Serial.println(
        apStarted
        ? "OK"
        : "FAILED"
    );

    if (apStarted)
    {
        Serial.print(
            "AP SSID actual: "
        );

        Serial.println(
            WiFi.softAPSSID()
        );

        Serial.print(
            "AP IP actual: "
        );

        Serial.println(
            WiFi.softAPIP()
        );
    }

    Serial.println(
        "----------------------------------------"
    );

    Serial.println(
        "Saved working configuration remains intact."
    );

    Serial.println(
        "========================================"
    );
}


// ============================================================
// COMMON — WI-FI STATUS TEXT
// ============================================================

String wifiStatusName(wl_status_t status)
{
    switch (status)
    {
        case WL_IDLE_STATUS:
            return "WL_IDLE_STATUS";

        case WL_NO_SSID_AVAIL:
            return "WL_NO_SSID_AVAIL";

        case WL_SCAN_COMPLETED:
            return "WL_SCAN_COMPLETED";

        case WL_CONNECTED:
            return "WL_CONNECTED";

        case WL_CONNECT_FAILED:
            return "WL_CONNECT_FAILED";

        case WL_CONNECTION_LOST:
            return "WL_CONNECTION_LOST";

        case WL_DISCONNECTED:
            return "WL_DISCONNECTED";

        default:
            return "UNKNOWN";
    }
}


// ============================================================
// COMMON — WI-FI SECURITY TEXT
// ============================================================

String wifiEncryptionName(wifi_auth_mode_t encryption)
{
    switch (encryption)
    {
        case WIFI_AUTH_OPEN:
            return "OPEN";

        case WIFI_AUTH_WEP:
            return "WEP";

        case WIFI_AUTH_WPA_PSK:
            return "WPA";

        case WIFI_AUTH_WPA2_PSK:
            return "WPA2";

        case WIFI_AUTH_WPA_WPA2_PSK:
            return "WPA/WPA2";

        case WIFI_AUTH_WPA2_ENTERPRISE:
            return "WPA2-Enterprise";

        case WIFI_AUTH_WPA3_PSK:
            return "WPA3";

        case WIFI_AUTH_WPA2_WPA3_PSK:
            return "WPA2/WPA3";

        case WIFI_AUTH_WAPI_PSK:
            return "WAPI";

        default:
            return "UNKNOWN";
    }
}


// ============================================================
// COMMON — WI-FI SCAN
// ============================================================

// Restore the Wi-Fi mode that belongs to the current COMMON state.
// SETUP/RECOVERY must remain reachable through their SoftAP after scanning,
// including when scanning fails. Normal operation returns to WIFI_STA.
void restoreWiFiModeAfterScan()
{
    if (currentMode == "SETUP" || currentMode == "RECOVERY")
    {
        WiFi.mode(WIFI_AP);
        Serial.print("WIFI DIAG3: restored WIFI_AP; AP IP=");
        Serial.println(WiFi.softAPIP());
    }
    else
    {
        WiFi.mode(WIFI_STA);
        Serial.println("WIFI DIAG3: restored WIFI_STA");
    }
}


int scanWiFiNetworks()
{
    Serial.println();
    Serial.println(
        "========================================"
    );

    Serial.println(
        "WI-FI SCAN"
    );

    Serial.println(
        "========================================"
    );

    Serial.print("WIFI DIAG3: scan start; COMMON mode=");
    Serial.println(currentMode);

    WiFi.mode(
        WIFI_AP_STA
    );

    // If STA is already connected, keep the active Wi-Fi connection.
    // If STA is not connected, reset its state before scanning.
    if (WiFi.status() != WL_CONNECTED)
    {
        Serial.println(
            "STA is not connected. Resetting STA before scan."
        );

        WiFi.disconnect();
        delay(500);
    }
    else
    {
        Serial.println(
            "STA is connected. Keeping current Wi-Fi connection."
        );
    }

    int count =
        WiFi.scanNetworks(
            false,
            true
        );

    if (count < 0)
    {
        Serial.println(
            "Wi-Fi scan failed."
        );

        wifiNetworkCount = 0;
        wifiScanAvailable = false;

        WiFi.scanDelete();

        restoreWiFiModeAfterScan();

        return 0;
    }

    // Keep only the eight strongest networks, considering every scan result.
    // The array is maintained in descending RSSI order.
    wifiNetworkCount = 0;

    for (int i = 0; i < count; ++i)
    {
        WiFiNetwork candidate;
        candidate.ssid = WiFi.SSID(i);

        // Do not show the controller's own Setup/Recovery access point.
        if (candidate.ssid == deviceId)
            continue;

        candidate.rssi = WiFi.RSSI(i);
        candidate.channel = WiFi.channel(i);
        candidate.encryption = WiFi.encryptionType(i);

        int insertAt = 0;
        while (insertAt < wifiNetworkCount
            && wifiNetworks[insertAt].rssi >= candidate.rssi)
        {
            ++insertAt;
        }

        if (insertAt >= MAX_WIFI_NETWORKS)
            continue;

        int newCount = wifiNetworkCount;
        if (newCount < MAX_WIFI_NETWORKS)
            ++newCount;

        for (int move = newCount - 1; move > insertAt; --move)
            wifiNetworks[move] = wifiNetworks[move - 1];

        wifiNetworks[insertAt] = candidate;
        wifiNetworkCount = newCount;
    }

    wifiScanAvailable =
        wifiNetworkCount > 0;

    Serial.print(
        "Networks found: "
    );

    Serial.println(
        wifiNetworkCount
    );

    for (
        int i = 0;
        i < wifiNetworkCount;
        i++
    )
    {
        Serial.print(
            i + 1
        );

        Serial.print(
            ": "
        );

        Serial.print(
            wifiNetworks[i].ssid
        );

        Serial.print(
            "  RSSI="
        );

        Serial.print(
            wifiNetworks[i].rssi
        );

        Serial.print(
            "  CH="
        );

        Serial.print(
            wifiNetworks[i].channel
        );

        Serial.print(
            "  ENC="
        );

        Serial.print(
            wifiNetworks[i].encryption
        );

        Serial.print(
            " ("
        );

        Serial.print(
            wifiEncryptionName(
                wifiNetworks[i].encryption
            )
        );

        Serial.println(
            ")"
        );
    }

    Serial.println(
        "========================================"
    );

    // Delete temporary Wi-Fi scan buffer.
    // Our copied results remain available.

    WiFi.scanDelete();

    restoreWiFiModeAfterScan();

    return wifiNetworkCount;
}


// ============================================================
// COMMON — HTML HEADER
// ============================================================

String makeAuthToken()
{
    uint32_t a = esp_random();
    uint32_t b = esp_random();

    char token[17];
    snprintf(
        token,
        sizeof(token),
        "%08lX%08lX",
        (unsigned long)a,
        (unsigned long)b
    );

    return String(token);
}


static bool isWebSessionAuthenticated()
{
    if (webSessionToken.length() == 0 || !server.hasHeader("Cookie"))
    {
        return false;
    }

    // WebServer returns the Cookie header as one String. Parse its token
    // in place: avoid separate prefix and substring String allocations.
    String cookie = server.header("Cookie");
    const char* prefix = "ESP32_WEB=";
    const int prefixPosition = cookie.indexOf(prefix);

    if (prefixPosition < 0)
    {
        return false;
    }

    const size_t tokenStart = (size_t)prefixPosition + strlen(prefix);
    int tokenEnd = cookie.indexOf(';', (int)tokenStart);

    if (tokenEnd < 0)
    {
        tokenEnd = (int)cookie.length();
    }

    const size_t tokenLength = (size_t)tokenEnd - tokenStart;

    return tokenLength == webSessionToken.length() &&
           memcmp(cookie.c_str() + tokenStart,
                  webSessionToken.c_str(),
                  tokenLength) == 0;
}


String safeLoginTarget(const String& target)
{
    if (
        target.length() == 0 ||
        target[0] != '/' ||
        (target.length() > 1 && target[1] == '/')
    )
    {
        return "/";
    }

    return target;
}


void logAuthEvent(
    const char* type,
    bool success,
    const String& user
)
{
    Serial.println();
    Serial.print(type);
    Serial.print(" AUTH ");
    Serial.println(success ? "SUCCESS" : "FAILED");
    Serial.print("User: ");
    Serial.println(user);
    Serial.print("IP: ");
    Serial.println(server.client().remoteIP());
}




bool requireWebAuth()
{
    if (isWebSessionAuthenticated())
    {
        return true;
    }

    String target = safeLoginTarget(server.uri());

    if (server.method() == HTTP_GET && server.hasArg("next"))
    {
        target = safeLoginTarget(server.arg("next"));
    }

    String loginLocation;
    loginLocation.reserve(12 + target.length());
    loginLocation = "/login?next=";
    loginLocation += target;

    server.sendHeader(
        "Location",
        loginLocation,
        true
    );

    server.send(
        302,
        "text/plain",
        ""
    );

    return false;
}


bool requireServiceAuth()
{
    if (
        server.hasArg("servicePassword") &&
        server.arg("servicePassword") == servicePassword
    )
    {
        logAuthEvent(
            "SERVICE",
            true,
            "service"
        );
        return true;
    }

    logAuthEvent(
        "SERVICE",
        false,
        server.hasArg("servicePassword")
            ? "service"
            : "(not supplied)"
    );

    beginHtmlStreamResponse(401);

    HtmlStreamWriter html;
    htmlHeaderStream(html, "Сервисная авторизация");
    html += "<h1>Требуется сервисный пароль</h1>";
    html += "<div class='warning'>";
    html += "Для выполнения этой операции требуется сервисный пароль.";
    html += "</div>";
    html += "<p><a href='/'>Вернуться</a></p>";
    htmlFooterStream(html);
    html.finish();

    return false;
}


static void logLoginHeap(const char* stage)
{
    Serial.print("LOGIN HEAP [");
    Serial.print(stage);
    Serial.print("]: Free=");
    Serial.print(ESP.getFreeHeap());
    Serial.print(" Min=");
    Serial.print(ESP.getMinFreeHeap());
    Serial.print(" Block=");
    Serial.println(ESP.getMaxAllocHeap());
}


void handleLogin()
{
    String target = "/";

    if (server.hasArg("next"))
    {
        target = safeLoginTarget(server.arg("next"));
    }

    if (server.method() == HTTP_POST)
    {
        Serial.print("HTTP POST /login from ");
        Serial.print(server.client().remoteIP());
        Serial.print("; free heap=");
        Serial.println(ESP.getFreeHeap());

        Serial.print("WIFI DIAG: POST /login parsed; has password field=");
        Serial.print(server.hasArg("password") ? "yes" : "no");
        Serial.print("; heap=");
        Serial.println(ESP.getFreeHeap());

        String password =
            server.hasArg("password")
                ? server.arg("password")
                : "";

        if (password == webPassword)
        {
            logAuthEvent(
                "WEB",
                true,
                "admin"
            );

            String sessionCookie;
            sessionCookie.reserve(11 + webSessionToken.length() + 24);
            sessionCookie = "ESP32_WEB=";
            sessionCookie += webSessionToken;
            sessionCookie += "; Path=/; SameSite=Strict";

            server.sendHeader(
                "Set-Cookie",
                sessionCookie,
                true
            );

            server.sendHeader(
                "Location",
                target,
                true
            );

            server.send(
                302,
                "text/plain",
                ""
            );

            Serial.print("HTTP POST /login: 302 redirect to ");
            Serial.print(target);
            Serial.print("; free heap after response=");
            Serial.println(ESP.getFreeHeap());
            return;
        }

        logAuthEvent(
            "WEB",
            false,
            "admin"
        );

        logLoginHeap("POST wrong password: before stream");
        beginHtmlStreamResponse(401);
        HtmlStreamWriter html(384);
        htmlHeaderStream(html, "Вход в контроллер");
        html += "<h1>Вход в контроллер</h1>";
        html += "<div class='warning'>Неверный пароль администратора.</div>";
        html += "<form method='POST' action='/login'>";
        html += "<input type='hidden' name='next' value='";
        html.writeEscaped(target);
        html += "'>";
        html += "<label>Пароль администратора</label>";
        html += "<input type='password' name='password' autofocus required>";
        html += "<button type='submit'>Войти</button>";
        html += "</form>";
        htmlFooterStream(html);
        html.finish();
        logLoginHeap("POST wrong password: after stream");
        return;
    }

    // Login page is streamed directly; no multi-kilobyte header/footer/page String.
    logLoginHeap("GET: before stream");
    server.setContentLength(CONTENT_LENGTH_UNKNOWN);
    server.send(200, "text/html; charset=UTF-8", "");
    HtmlStreamWriter html(384);
    htmlHeaderStream(html, "Вход в контроллер");
    html += "<h1>Вход в контроллер</h1>";
    html += "<div class='info'>Для доступа к веб-интерфейсу требуется пароль администратора.</div>";
    html += "<form method='POST' action='/login'>";
    html += "<input type='hidden' name='next' value='";
    html.writeEscaped(target);
    html += "'>";
    html += "<label>Пароль администратора</label>";
    html += "<input type='password' name='password' autofocus required>";
    html += "<button type='submit'>Войти</button>";
    html += "</form>";
    htmlFooterStream(html);
    html.finish();
    logLoginHeap("GET: after stream");
}


void commonSetAppHeaderInfo(const char* info)
{
    if (info == nullptr)
    {
        commonAppHeaderInfo = "";
        return;
    }

    // Keep the displayed application label bounded.
    commonAppHeaderInfo = String(info);
    if (commonAppHeaderInfo.length() > 80)
    {
        commonAppHeaderInfo.remove(80);
    }
}


void htmlHeaderStream(HtmlStreamWriter& html, const String& title)
{

    html +=
        "<!DOCTYPE html>";

    html += "<html lang='";
    html += uiLanguage;
    html += "'>";

    html +=
        "<head>";

    html +=
        "<meta charset='UTF-8'>";

    html +=
        "<meta name='viewport' "
        "content='width=device-width,initial-scale=1'>";

    html +=
        "<title>";

    html.writeEscaped(title);

    html +=
        "</title>";

    html +=
        "<link rel='stylesheet' href='/common.css'>";

    html +=
        "</head>";

    html +=
        "<body>";

    html +=
        "<div class='container'>";

    html += "<div class='topbar'>";
    html += "<div class='header-title'>Common v";
    html += FIRMWARE_VERSION;
    html += " WIFI";
    if (commonAppHeaderInfo.length() > 0)
    {
        html += "<span class='app-info'>";
        html += uiLanguage == "uk" ? "Застосунок: " : (uiLanguage == "ru" ? "Приложение: " : "Application: ");
        html.writeEscaped(commonAppHeaderInfo);
        html += "</span>";
    }
    html += "</div>";

    html += "<div class='header-controls'><nav>";

    html += "<a href='/' class='";
    html += server.uri() == "/application" ? "" : "active";
    html += "'>";
    if (uiLanguage == "uk") html += "Налаштування пристрою";
    else if (uiLanguage == "ru") html += "Настройки устройства";
    else html += "Device settings";
    html += "</a>";

    if (commonAppHeaderInfo.length() > 0)
    {
        html += "<a href='/application' class='";
        html += server.uri() == "/application" ? "active" : "";
        html += "'>";
        html.writeEscaped(commonAppHeaderInfo);
        html += "</a>";
    }

    html += "</nav>";
    html += "<form id='languageForm' class='language-form' action='/language-save' method='POST'>";
    html += "<label for='uiLanguage'>";
    html += uiLanguage == "uk" ? "Мова" : (uiLanguage == "ru" ? "Язык" : "Language");
    html += "</label>";
    html += "<select id='uiLanguage' name='language' data-submit-on-change>";
    html += "<option value='en'";
    if (uiLanguage == "en") html += " selected";
    html += ">English</option><option value='uk'";
    if (uiLanguage == "uk") html += " selected";
    html += ">Українська</option><option value='ru'";
    if (uiLanguage == "ru") html += " selected";
    html += ">Русский</option></select><input type='hidden' name='returnTo' value='";
    html.writeEscaped(server.uri());
    html += "'></form>";
    html += "</div>";
    html += "<div id='commonHeap' class='common-heap'>Heap: …</div>";
    html += "</div>";

}


// ============================================================
// COMMON — HTML FOOTER
// ============================================================

void htmlFooterStream(HtmlStreamWriter& html)
{
    html += "<script src='/common-ui.js?lang=";
    html += uiLanguage;
    html += "'></script></div></body></html>";
}



// Stream the shared stylesheet from flash in bounded chunks.
void handleCommonCss()
{
    server.sendHeader("Cache-Control", "no-cache");
    server.setContentLength(CONTENT_LENGTH_UNKNOWN);
    server.send(200, "text/css; charset=UTF-8", "");

    constexpr size_t CHUNK_SIZE = 384;
    char chunk[CHUNK_SIZE];
    const size_t cssLength = sizeof(COMMON_UI_CSS) - 1;
    for (size_t offset = 0; offset < cssLength; offset += CHUNK_SIZE)
    {
        size_t count = cssLength - offset;
        if (count > CHUNK_SIZE) count = CHUNK_SIZE;
        memcpy_P(chunk, COMMON_UI_CSS + offset, count);
        server.sendContent(chunk, count);
        delay(0);
    }
    server.sendContent("", 0);
}


// Stream the translation engine from flash in small chunks.
void handleCommonUiScript()
{
    String lang = server.hasArg("lang") ? server.arg("lang") : "en";
    if (lang != "en" && lang != "uk" && lang != "ru") lang = "en";

    server.sendHeader("Cache-Control", "no-cache");
    server.setContentLength(CONTENT_LENGTH_UNKNOWN);
    server.send(200, "application/javascript; charset=UTF-8", "");

    HtmlStreamWriter script(384);
    script += "(function(){const lang='";
    script += lang;
    script += "';\n";

    constexpr size_t CHUNK_SIZE = 384;
    char chunk[CHUNK_SIZE];
    const size_t scriptLength = sizeof(COMMON_UI_JS) - 1;
    for (size_t offset = 0; offset < scriptLength; offset += CHUNK_SIZE)
    {
        size_t count = scriptLength - offset;
        if (count > CHUNK_SIZE) count = CHUNK_SIZE;
        memcpy_P(chunk, COMMON_UI_JS + offset, count);
        script.write(chunk, count);
        delay(0);
    }

    script += "\n})();";
    script.finish();
}



// ============================================================
// COMMON — LANGUAGE SETTING
// ============================================================

void handleLanguageSave()
{
    if (!requireWebAuth()) return;

    String requested = server.hasArg("language") ? server.arg("language") : "en";
    if (requested != "en" && requested != "uk" && requested != "ru")
    {
        requested = "en";
    }

    String previousLanguage = uiLanguage;
    uiLanguage = requested;

    if (!saveUiLanguage())
    {
        uiLanguage = previousLanguage;
        server.send(500, "text/plain; charset=UTF-8",
                    "Не удалось сохранить язык интерфейса. Предыдущий язык восстановлен.");
        return;
    }

    String target = server.hasArg("returnTo") ? server.arg("returnTo") : "/";
    if (!target.startsWith("/") || target.startsWith("//") || target.indexOf('\\') >= 0)
    {
        target = "/";
    }

    server.sendHeader("Location", target, true);
    server.send(303, "text/plain; charset=UTF-8", "Language saved.");
}


// ============================================================
// COMMON — MAIN PAGE
// ============================================================

void handleRoot()
{
    Serial.print("HTTP GET / from ");
    Serial.print(server.client().remoteIP());
    Serial.print("; free heap=");
    Serial.println(ESP.getFreeHeap());
    if (!requireWebAuth())
    {
        Serial.println("HTTP GET /: authentication rejected or redirected.");
        return;
    }

    Serial.print("WIFI DIAG: root auth passed; heap=");
    Serial.println(ESP.getFreeHeap());

    server.setContentLength(CONTENT_LENGTH_UNKNOWN);
    server.send(200, "text/html; charset=UTF-8", "");
    HtmlStreamWriter html(384);
    htmlHeaderStream(html, "COMMON");
    html += "<p>Системные настройки и обслуживание контроллера.</p>";

    html += "<div class='info home-info'><div class='home-info-grid'>";
    html += "<div class='home-info-col'>";
    html += uiLanguage == "en" ? "Board: " : (uiLanguage == "uk" ? "Плата: " : "Плата: " );
    html.writeEscaped(ESP.getChipModel());
    html += uiLanguage == "en" ? "<br>Mode: " : (uiLanguage == "uk" ? "<br>Режим: " : "<br>Режим: " );
    html.writeEscaped(currentMode);
    html += uiLanguage == "en" ? "<br>Controller ID: " : (uiLanguage == "uk" ? "<br>ID контролера: " : "<br>ID контроллера: " );
    html.writeEscaped(deviceId);
    html += "</div><div class='home-info-col'>";

    if (WiFi.status() == WL_CONNECTED)
    {
        html += "<span class='status-good'>";
        html += uiLanguage == "en" ? "Wi-Fi connected" : (uiLanguage == "uk" ? "Wi-Fi підключено" : "Wi-Fi подключён" );
        html += "</span><br>SSID: ";
        html.writeEscaped(WiFi.SSID());
        html += "<br>IP: ";
        html += WiFi.localIP();
    }
    else
    {
        html += uiLanguage == "en" ? "<b>Wi-Fi:</b> not connected<br>Access point: " :
                (uiLanguage == "uk" ? "<b>Wi-Fi:</b> не підключено<br>Точка доступу: " : "<b>Wi-Fi:</b> не подключён<br>Точка доступа: " );
        html.writeEscaped(deviceId);
        html += uiLanguage == "en" ? "<br>Access point IP: " : (uiLanguage == "uk" ? "<br>IP точки доступу: " : "<br>IP точки доступа: " );
        html += WiFi.softAPIP();
    }
    html += "</div></div></div>";

    html += "<div class='dashboard'>";
    html += "<a class='dashcard' href='/network'><strong>Сеть</strong><span>Wi-Fi, DHCP, IP-адрес, шлюз и DNS</span></a>";
    html += "<a class='dashcard' href='/device'><strong>Идентификация</strong><span>Имя, серийный номер и тип контроллера</span></a>";
    html += "<a class='dashcard' href='/security'><strong>Безопасность</strong><span>Пароль администратора и сервисный пароль</span></a>";
    html += "<a class='dashcard' href='/status'><strong>Состояние</strong><span>Сетевая информация и диагностика контроллера</span></a>";
    html += "<a class='dashcard' href='/ota'><strong>Обновление</strong><span>Обновление прошивки через OTA</span></a>";
    html += "<a class='dashcard' href='/maintenance'><strong>Обслуживание</strong><span>Перезагрузка и сброс настроек</span></a>";
    html += "</div>";
    htmlFooterStream(html);
    html.finish();

    Serial.print("WIFI DIAG: root streamed; heap after send=");
    Serial.println(ESP.getFreeHeap());
}



// ============================================================
// COMMON — STATUS AND DIAGNOSTICS
// ============================================================

void handleCommonHeap()
{
    if (!requireWebAuth()) return;

    const uint32_t freeHeap = ESP.getFreeHeap();
    const uint32_t minHeap = ESP.getMinFreeHeap();
    const uint32_t largestBlock = ESP.getMaxAllocHeap();
    const uint32_t applicationStackHighWater =
        applicationTaskHandle != nullptr
            ? (uint32_t)uxTaskGetStackHighWaterMark(applicationTaskHandle)
            : 0;
    const uint32_t lifecycleQueueOverflows =
        applicationLifecycleQueueOverflowCount;

    char json[160];
    snprintf(
        json,
        sizeof(json),
        "{\"free\":%lu,\"min\":%lu,\"block\":%lu,\"appStack\":%lu,\"queueOverflow\":%lu}",
        (unsigned long)freeHeap,
        (unsigned long)minHeap,
        (unsigned long)largestBlock,
        (unsigned long)applicationStackHighWater,
        (unsigned long)lifecycleQueueOverflows
    );

    server.sendHeader("Cache-Control", "no-store, no-cache, must-revalidate");
    server.send(200, "application/json; charset=UTF-8", json);
}


// Start a chunked HTML response for bounded-memory page streaming.
void beginHtmlStreamResponse(int status)
{
    server.setContentLength(CONTENT_LENGTH_UNKNOWN);
    server.send(status, "text/html; charset=UTF-8", "");
}

void handleCommonStatus()
{
    Serial.print("HTTP GET /status from ");
    Serial.print(server.client().remoteIP());
    Serial.print("; free heap before auth=");
    Serial.println(ESP.getFreeHeap());

    if (!requireWebAuth())
    {
        Serial.println("HTTP GET /status: authentication rejected or redirected.");
        return;
    }

    Serial.print("HTTP GET /status: auth OK; free heap=");
    Serial.println(ESP.getFreeHeap());

    // Capture one diagnostic snapshot when the Status page is requested.
    // No timer, history buffer, task, or background sampler is created.
    const uint32_t heapTotal = ESP.getHeapSize();
    const uint32_t heapFree = ESP.getFreeHeap();
    const uint32_t heapMinFree = ESP.getMinFreeHeap();
    const uint32_t heapLargestBlock = ESP.getMaxAllocHeap();
    const uint32_t heapUsed = heapTotal >= heapFree ? heapTotal - heapFree : 0;
    const uint32_t heapFragmented = heapFree >= heapLargestBlock ? heapFree - heapLargestBlock : 0;
    const uint32_t loopStackHighWater = (uint32_t)uxTaskGetStackHighWaterMark(nullptr);
    const uint32_t applicationStackHighWater =
        applicationTaskHandle != nullptr
            ? (uint32_t)uxTaskGetStackHighWaterMark(applicationTaskHandle)
            : 0;
    const uint32_t sketchSize = ESP.getSketchSize();
    const uint32_t otaFreeSpace = ESP.getFreeSketchSpace();

    beginHtmlStreamResponse();
    HtmlStreamWriter html(384);
    htmlHeaderStream(html, "Состояние контроллера");
    html += "<h1 class='network-page-title'>Состояние контроллера</h1>";

    html += "<div class='info'><b>Состояние платформы</b><div class='status-info-grid'>";
    html += "<div><b>COMMON lifecycle:</b> "; html += commonLifecycleStateName(); html += "</div>";
    html += "<div><b>APPLICATION lifecycle:</b> "; html += commonApplicationStateName(); html += "</div>";
    html += "<div><b>APPLICATION state age:</b> ";
    html += (unsigned long)((millis() - applicationStateChangedAtMs) / 1000UL);
    html += " s</div>";
    html += "<div><b>APPLICATION last error:</b> "; html += applicationLastErrorCode; html += "</div></div></div>";

    html += "<div class='info'><div class='status-info-grid'>";
    html += "<div><b>Версия COMMON:</b> "; html += FIRMWARE_VERSION; html += "</div>";
    html += "<div><b>Режим:</b> "; html.writeEscaped(currentMode); html += "</div>";
    html += "<div><b>Настройка COMMON:</b> "; html += commonConfigured ? "завершена" : "не завершена"; html += "</div>";
    html += "<div><b>Device ID:</b> "; html.writeEscaped(deviceId); html += "</div>";
    html += "<div><b>Serial Number:</b> ";
    if (serialNumber.length()) html.writeEscaped(serialNumber);
    else html += "не задан";
    html += "</div>";
    html += "<div><b>Имя:</b> "; html.writeEscaped(deviceName); html += "</div>";
    html += "<div><b>Тип контроллера:</b> "; html.writeEscaped(controllerType); html += "</div>";
    html += "<div><b>Модель микроконтроллера:</b> "; html.writeEscaped(ESP.getChipModel()); html += "</div>";
    html += "<div><b>Ревизия чипа:</b> "; html += (int)ESP.getChipRevision(); html += "</div>";
    html += "<div><b>Размер Flash:</b> "; html += (unsigned long)(ESP.getFlashChipSize() / (1024UL * 1024UL)); html += " МБ</div>";
    unsigned long uptimeSeconds = millis() / 1000UL;
    html += "<div><b>Время работы:</b> ";
    html += uptimeSeconds / 86400UL; html += " д ";
    html += (uptimeSeconds % 86400UL) / 3600UL; html += " ч ";
    html += (uptimeSeconds % 3600UL) / 60UL; html += " мин</div>";
    html += "<div><b>Свободная RAM:</b> "; html += (unsigned long)(ESP.getFreeHeap() / 1024UL); html += " КБ</div>";
    html += "</div></div>";

    html += "<div class='info'><b>Идентификация сборки</b><div class='status-info-grid'>";
    html += "<div><b>Этап разработки:</b> "; html += CT_BUILD_STAGE; html += "</div>";
    html += "<div><b>Ветка исходников:</b> "; html += CT_BUILD_BRANCH; html += "</div>";
    html += "<div><b>Коммит:</b> "; html += CT_BUILD_COMMIT; html += "</div>";
    html += "<div><b>CI Build:</b> "; html += CT_BUILD_RUN; html += "</div>";
    html += "<div><b>Приложение:</b> "; html += "ScalePrinter v0.1.0-dev"; html += "</div>";
    html += "</div></div>";

    html += "<div class='info'><b>Использование памяти — снимок на момент открытия страницы</b>";
    html += "<div class='status-info-grid'>";
    html += "<div><b>Общий Heap:</b> "; html += (unsigned long)(heapTotal / 1024UL); html += " КБ</div>";
    html += "<div><b>Занято Heap:</b> "; html += (unsigned long)(heapUsed / 1024UL); html += " КБ</div>";
    html += "<div><b>Свободно сейчас:</b> "; html += (unsigned long)(heapFree / 1024UL); html += " КБ</div>";
    html += "<div><b>Минимум свободного с запуска:</b> "; html += (unsigned long)(heapMinFree / 1024UL); html += " КБ</div>";
    html += "<div><b>Крупнейший непрерывный блок:</b> "; html += (unsigned long)(heapLargestBlock / 1024UL); html += " КБ</div>";
    html += "<div><b>Разница свободного Heap и крупнейшего блока:</b> "; html += (unsigned long)(heapFragmented / 1024UL); html += " КБ</div>";
    html += "<div><b>Стек loop task, свободный минимум:</b> "; html += (unsigned long)loopStackHighWater; html += " слов</div>";
    html += "<div><b>Стек APPLICATION, свободный минимум:</b> ";
    if (applicationTaskHandle != nullptr) { html += (unsigned long)applicationStackHighWater; html += " слов"; }
    else html += "задача не создана";
    html += "</div>";
    html += "<div><b>Переполнения очереди APPLICATION:</b> "; html += (unsigned long)applicationLifecycleQueueOverflowCount; html += "</div>";
    html += "</div>";
    html += "<p class='page-intro'>Разница между свободным Heap и крупнейшим блоком — ориентировочная оценка фрагментации, не отдельный объём потерянной памяти. Stack указан в единицах FreeRTOS (словах), не в байтах.</p>";
    html += "</div>";

    html += "<div class='info'><b>Flash и OTA</b><div class='status-info-grid'>";
    html += "<div><b>Размер текущей прошивки:</b> "; html += (unsigned long)(sketchSize / 1024UL); html += " КБ</div>";
    html += "<div><b>Доступно для OTA:</b> "; html += (unsigned long)(otaFreeSpace / 1024UL); html += " КБ</div>";
    html += "<div><b>Физическая Flash:</b> "; html += (unsigned long)(ESP.getFlashChipSize() / (1024UL * 1024UL)); html += " МБ</div>";
    html += "</div><p class='page-intro'>Размер прошивки и OTA-запас относятся к текущей схеме разделов. Статическая RAM и полный размер разделов проверяются при сборке.</p></div>";

    html += "<div class='info'><b>Сеть</b><div class='status-info-grid'>";
    if (WiFi.status() == WL_CONNECTED)
    {
        html += "<div><b>Состояние:</b> подключён</div>";
        html += "<div><b>SSID:</b> "; html.writeEscaped(WiFi.SSID()); html += "</div>";
        html += "<div><b>IP:</b> "; html += WiFi.localIP(); html += "</div>";
        html += "<div><b>Маска:</b> "; html += WiFi.subnetMask(); html += "</div>";
        html += "<div><b>Шлюз:</b> "; html += WiFi.gatewayIP(); html += "</div>";
        html += "<div><b>DNS:</b> "; html += WiFi.dnsIP(); html += "</div>";
        html += "<div><b>RSSI:</b> "; html += (int)WiFi.RSSI(); html += " dBm</div>";
    }
    else
    {
        html += "<div><b>Состояние:</b> нет подключения к Wi-Fi</div>";
        html += "<div><b>AP IP:</b> "; html += WiFi.softAPIP(); html += "</div>";
    }
    html += "</div></div>";

    html += "<p><a class='button' href='/network'>Открыть настройки сети</a></p>";
    htmlFooterStream(html);
    html.finish();
    Serial.print("HTTP GET /status: response streamed; free heap=");
    Serial.println(ESP.getFreeHeap());
}

// ============================================================
// COMMON — NETWORK PAGE
// ============================================================

void handleNetwork()
{
    if (!requireWebAuth()) return;
    beginHtmlStreamResponse();
    HtmlStreamWriter html(384);
    htmlHeaderStream(html, "Сеть");
    html += "<h1>Network</h1>";
    html += "<div class='network-profile-link'><a class='button' href='/profiles'>Профили</a></div>";
    html += "<div class='info network-info'><h2>Текущие настройки сети</h2>";
    if (currentMode == "SETUP" || currentMode == "RECOVERY")
    {
        html += "<div class='network-info-grid'>";
        html += "<div><small>Режим</small><br><b>Точка доступа (AP)</b></div>";
        html += "<div><small>SSID точки доступа</small><br>";
        html.writeEscaped(deviceId);
        html += "</div><div><small>IP-адрес</small><br>";
        html += WiFi.softAPIP();
        html += "</div></div>";
        if (WiFi.status() == WL_CONNECTED)
        {
            html += "<p>Дополнительно подключено к Wi-Fi: ";
            html.writeEscaped(WiFi.SSID());
            html += "</p>";
        }
        else html += "<p>Подключение к сохранённой Wi-Fi сети отсутствует.</p>";
    }
    else if (WiFi.status() == WL_CONNECTED)
    {
        html += "<div class='network-info-grid'>";
        html += "<div><small>Подключение / профиль</small><br><b>";
        html.writeEscaped(WiFi.SSID());
        html += "</b></div><div><small>Режим IP</small><br>";
        html += dhcp ? "DHCP" : "Статический IP";
        html += "</div><div><small>IP-адрес</small><br>";
        html += WiFi.localIP();
        html += "</div><div><small>Маска</small><br>";
        html += WiFi.subnetMask();
        html += "</div><div><small>Шлюз</small><br>";
        html += WiFi.gatewayIP();
        html += "</div><div><small>DNS</small><br>";
        html += WiFi.dnsIP();
        html += "</div><div><small>Уровень сигнала</small><br>";
        char rssiText[5];
        snprintf(rssiText, sizeof(rssiText), "%d", (int)WiFi.RSSI());
        html += rssiText;
        html += " dBm</div></div>";
    }
    else html += "<div>Нет активного подключения к Wi-Fi.</div>";
    html += "</div>";
    html += "<div class='network-actions-grid'>";
    html += "<a class='button' href='/network-select-profile'>Выбрать профиль и подключиться</a>";
    html += "<a class='button' href='/network-new'>Подключиться к новой сети</a></div>";
    htmlFooterStream(html);
    html.finish();
}

void handleWiFiProfilesPage()
{
    if (!requireWebAuth()) return;
    if (!wifiProfilesStorageReady)
    {
        server.send(503, "text/plain; charset=UTF-8", "Хранилище Wi-Fi-профилей временно недоступно. Повторите попытку позже.");
        return;
    }
    beginHtmlStreamResponse();
    HtmlStreamWriter html(384);
    htmlHeaderStream(html, "Профили Wi-Fi");
    html += "<h1 class='network-page-title'>Профили подключения к сети</h1><p class='page-intro'>Сохранённые сетевые профили (до 5).</p>";
    if (savedWiFiProfileCount == 0) html += "<div class='info'>Сохранённых профилей пока нет.</div>";
    for (uint8_t i=0; i<savedWiFiProfileCount; ++i)
    {
        SavedWiFiProfile& p = savedWiFiProfiles[i];
        bool active = WiFi.status() == WL_CONNECTED && WiFi.SSID() == p.ssid;
        html += "<div class='profile-card'>";
        char profileNumber[4];
        snprintf(profileNumber, sizeof(profileNumber), "%u", (unsigned)(i + 1));
        char profileIndex[4];
        snprintf(profileIndex, sizeof(profileIndex), "%u", (unsigned)i);
        html += "<div class='profile-title'>";
        html += profileNumber;
        html += ". ";
        html.writeEscaped(p.ssid);
        html += "</div>";
        if (active) html += "<div class='profile-active'>Активный профиль</div>";
        html += "<div class='profile-meta'>SSID: ";
        html.writeEscaped(p.ssid);
        html += "<br>Режим IP: ";
        html += p.dhcp ? "DHCP" : "Статический IP";
        if (!p.dhcp)
        {
            html += "<br>IP: "; html.writeEscaped(p.ip);
            html += "<br>Маска: "; html.writeEscaped(p.subnet);
            html += "<br>Шлюз: "; html.writeEscaped(p.gateway);
            html += "<br>DNS: "; html.writeEscaped(p.dns);
        }
        html += "</div><div class='profile-actions'>";
        html += "<a class='button' href='/profile-edit-page?index=";
        html += profileIndex;
        html += "'>Редактировать</a>";
        html += "<form class='profile-delete-form' data-profile-delete method='POST' action='/profile-delete'><input type='hidden' name='index' value='";
        html += profileIndex;
        html += "'><button type='submit'>Удалить</button></form>";
        html += "</div></div>";
    }
    html += "<div class='form-actions'><a class='button' href='/network'>Назад к Network</a></div>";
    htmlFooterStream(html);
    html.finish();
}

void handleWiFiProfileEditPage()
{
    if (!requireWebAuth()) return;
    if (!wifiProfilesStorageReady)
    {
        server.send(503, "text/plain; charset=UTF-8", "Хранилище Wi-Fi-профилей временно недоступно. Повторите попытку позже.");
        return;
    }
    int index = server.hasArg("index") ? server.arg("index").toInt() : -1;
    if (index < 0 || index >= savedWiFiProfileCount) { server.send(400, "text/plain; charset=UTF-8", "Invalid profile index"); return; }
    SavedWiFiProfile& p = savedWiFiProfiles[index];
    beginHtmlStreamResponse();
    HtmlStreamWriter html(384);
    htmlHeaderStream(html, "Редактирование профиля");
    html += "<h1 class='network-page-title'>Редактирование профиля</h1><form method='POST' action='/profile-update' id='profileForm'>";
    char profileIndex[12];
    snprintf(profileIndex, sizeof(profileIndex), "%d", index);
    html += "<input type='hidden' name='index' value='";
    html += profileIndex;
    html += "'>";
    html += "<label>SSID сети</label><input name='ssid' required maxlength='32' value='";
    html.writeEscaped(p.ssid);
    html += "'>";
    html += "<label>Новый пароль Wi-Fi (оставьте пустым, чтобы не менять)</label><input type='password' name='password' autocomplete='new-password'>";
    html += "<label>Получение IP</label><select name='dhcp' id='profileDhcp'><option value='1'";
    if (p.dhcp) html += " selected";
    html += ">DHCP</option><option value='0'";
    if (!p.dhcp) html += " selected";
    html += ">Статический IP</option></select>";
    html += "<label>Статический IP</label><input name='ip' value='";
    html.writeEscaped(p.ip);
    html += "'>";
    html += "<label>Маска</label><input name='mask' value='";
    html.writeEscaped(p.subnet);
    html += "'>";
    html += "<label>Шлюз</label><input name='gateway' value='";
    html.writeEscaped(p.gateway);
    html += "'>";
    html += "<label>DNS</label><input name='dns' value='";
    html.writeEscaped(p.dns);
    html += "'>";
    html += "<label>Сервисный пароль</label><input type='password' name='servicePassword' required autocomplete='current-password'>";
    html += "<div class='form-actions'><button class='button' id='profileSave' type='submit' disabled>Сохранить</button><a class='button' href='/profiles'>Отмена</a></div></form>";
    htmlFooterStream(html);
    html.finish();
}

void handleWiFiProfileUpdate()
{
    if (!requireServiceAuth()) return;
    if (!wifiProfilesStorageReady)
    {
        server.send(503, "text/plain; charset=UTF-8", "Хранилище Wi-Fi-профилей временно недоступно. Изменения не сохранены.");
        return;
    }
    int index = server.hasArg("index") ? server.arg("index").toInt() : -1;
    if (index < 0 || index >= savedWiFiProfileCount) { server.send(400, "text/plain; charset=UTF-8", "Invalid profile index"); return; }
    String newSsid = server.arg("ssid");
    if (!newSsid.length()) { server.send(400, "text/plain; charset=UTF-8", "SSID is required"); return; }
    int duplicate = findWiFiProfile(newSsid);
    if (duplicate >= 0 && duplicate != index) { server.send(409, "text/plain; charset=UTF-8", "A profile with this SSID already exists"); return; }

    SavedWiFiProfile previousProfiles[MAX_SAVED_WIFI_PROFILES];
    for (uint8_t i = 0; i < MAX_SAVED_WIFI_PROFILES; ++i)
        previousProfiles[i] = savedWiFiProfiles[i];
    uint8_t previousCount = savedWiFiProfileCount;

    String oldWifiSsid = wifiSsid;
    String oldWifiPassword = wifiPassword;
    bool oldDhcp = dhcp;
    String oldStaticIp = staticIp;
    String oldSubnetMask = subnetMask;
    String oldGateway = gateway;
    String oldDns = dns;
    bool oldCommonConfigured = commonConfigured;

    bool wasCurrentProfile = (wifiSsid == savedWiFiProfiles[index].ssid);
    SavedWiFiProfile& p = savedWiFiProfiles[index];
    p.ssid = newSsid;
    String newPassword = server.arg("password");
    if (newPassword.length()) p.password = newPassword;
    p.dhcp = server.arg("dhcp") == "1";
    p.ip = server.arg("ip");
    p.subnet = server.arg("mask");
    p.gateway = server.arg("gateway");
    p.dns = server.arg("dns");

    if (wasCurrentProfile)
        moveWiFiProfileToFront((uint8_t)index);

    if (!saveWiFiProfiles())
    {
        for (uint8_t i = 0; i < MAX_SAVED_WIFI_PROFILES; ++i)
            savedWiFiProfiles[i] = previousProfiles[i];
        savedWiFiProfileCount = previousCount;
        if (!saveWiFiProfiles())
            Serial.println("ERROR: could not restore Wi-Fi profiles after profile update failure.");
        server.send(500, "text/plain; charset=UTF-8", "Не удалось сохранить Wi-Fi-профиль в NVS.");
        return;
    }

    if (wasCurrentProfile)
    {
        wifiSsid = savedWiFiProfiles[0].ssid;
        wifiPassword = savedWiFiProfiles[0].password;
        dhcp = savedWiFiProfiles[0].dhcp;
        staticIp = savedWiFiProfiles[0].ip;
        subnetMask = savedWiFiProfiles[0].subnet;
        gateway = savedWiFiProfiles[0].gateway;
        dns = savedWiFiProfiles[0].dns;

        if (!saveCommonConfig())
        {
            wifiSsid = oldWifiSsid;
            wifiPassword = oldWifiPassword;
            dhcp = oldDhcp;
            staticIp = oldStaticIp;
            subnetMask = oldSubnetMask;
            gateway = oldGateway;
            dns = oldDns;
            commonConfigured = oldCommonConfigured;

            for (uint8_t i = 0; i < MAX_SAVED_WIFI_PROFILES; ++i)
                savedWiFiProfiles[i] = previousProfiles[i];
            savedWiFiProfileCount = previousCount;

            if (!saveWiFiProfiles())
                Serial.println("ERROR: could not restore Wi-Fi profiles after COMMON config save failure.");
            if (!saveCommonConfig())
                Serial.println("ERROR: could not restore COMMON config after profile update failure.");

            server.send(500, "text/plain; charset=UTF-8", "Не удалось сохранить текущую конфигурацию в NVS. Предыдущие значения восстановлены в памяти; восстановление NVS проверено по журналу.");
            return;
        }
    }

    server.sendHeader("Location", "/profiles", true);
    server.send(303, "text/plain", "");
}

void handleWiFiProfileSelectPage()
{
    if (!requireWebAuth()) return;
    if (!wifiProfilesStorageReady)
    {
        server.send(503, "text/plain; charset=UTF-8", "Хранилище Wi-Fi-профилей временно недоступно. Повторите попытку позже.");
        return;
    }
    beginHtmlStreamResponse();
    HtmlStreamWriter html(384);
    htmlHeaderStream(html, "Выбор профиля");
    html += "<h1 class='network-page-title'>Выбрать профиль и подключиться</h1>";
    if (!savedWiFiProfileCount) html += "<p>Нет сохранённых профилей. Сначала подключитесь к новой сети.</p>";
    else
    {
        html += "<form method='POST' action='/network-connect-profile'><label>Сохранённый профиль</label><select name='index' required>";
        for (uint8_t i=0; i<savedWiFiProfileCount; ++i)
        {
            char profileIndex[4];
            snprintf(profileIndex, sizeof(profileIndex), "%u", (unsigned)i);
            html += "<option value='";
            html += profileIndex;
            html += "'";
            if (WiFi.status() == WL_CONNECTED && WiFi.SSID() == savedWiFiProfiles[i].ssid)
                html += " selected";
            html += ">";
            html.writeEscaped(savedWiFiProfiles[i].ssid);
            html += savedWiFiProfiles[i].dhcp ? " — DHCP" : " — статический IP";
            html += "</option>";
        }
        html += "</select><label>Сервисный пароль</label><input type='password' name='servicePassword' required autocomplete='current-password'><div class='form-actions'><button class='button' type='submit'>Подключиться</button><a class='button' href='/network'>Отмена</a></div></form>";
    }
    htmlFooterStream(html);
    html.finish();
}

void handleWiFiProfileConnect()
{
    if (!requireServiceAuth()) return;
    if (!wifiProfilesStorageReady)
    {
        server.send(503, "text/plain; charset=UTF-8", "Хранилище Wi-Fi-профилей временно недоступно. Подключение по сохранённому профилю невозможно.");
        return;
    }
    int index = server.hasArg("index") ? server.arg("index").toInt() : -1;
    if (index < 0 || index >= savedWiFiProfileCount) { server.send(400, "text/plain; charset=UTF-8", "Invalid profile index"); return; }

    SavedWiFiProfile previousProfiles[MAX_SAVED_WIFI_PROFILES];
    for (uint8_t i = 0; i < MAX_SAVED_WIFI_PROFILES; ++i)
        previousProfiles[i] = savedWiFiProfiles[i];
    uint8_t previousCount = savedWiFiProfileCount;

    String oldWifiSsid = wifiSsid;
    String oldWifiPassword = wifiPassword;
    bool oldDhcp = dhcp;
    String oldStaticIp = staticIp;
    String oldSubnetMask = subnetMask;
    String oldGateway = gateway;
    String oldDns = dns;
    bool oldCommonConfigured = commonConfigured;

    SavedWiFiProfile selected = savedWiFiProfiles[index];
    moveWiFiProfileToFront((uint8_t)index);
    if (!saveWiFiProfiles())
    {
        for (uint8_t i = 0; i < MAX_SAVED_WIFI_PROFILES; ++i)
            savedWiFiProfiles[i] = previousProfiles[i];
        savedWiFiProfileCount = previousCount;
        if (!saveWiFiProfiles())
            Serial.println("ERROR: could not restore Wi-Fi profiles after profile selection failure.");
        server.send(500, "text/plain; charset=UTF-8", "Не удалось сохранить порядок Wi-Fi-профилей в NVS. Подключение не запущено.");
        return;
    }

    wifiSsid = selected.ssid;
    wifiPassword = selected.password;
    dhcp = selected.dhcp;
    staticIp = selected.ip;
    subnetMask = selected.subnet;
    gateway = selected.gateway;
    dns = selected.dns;
    commonConfigured = true;

    if (!saveCommonConfig())
    {
        wifiSsid = oldWifiSsid;
        wifiPassword = oldWifiPassword;
        dhcp = oldDhcp;
        staticIp = oldStaticIp;
        subnetMask = oldSubnetMask;
        gateway = oldGateway;
        dns = oldDns;
        commonConfigured = oldCommonConfigured;

        for (uint8_t i = 0; i < MAX_SAVED_WIFI_PROFILES; ++i)
            savedWiFiProfiles[i] = previousProfiles[i];
        savedWiFiProfileCount = previousCount;

        if (!saveWiFiProfiles())
            Serial.println("ERROR: could not restore Wi-Fi profiles after COMMON config save failure.");
        if (!saveCommonConfig())
            Serial.println("ERROR: could not restore COMMON config after profile selection failure.");

        server.send(500, "text/plain; charset=UTF-8", "Не удалось сохранить выбранную конфигурацию в NVS. Подключение не запущено.");
        return;
    }

    beginHtmlStreamResponse();
    HtmlStreamWriter html(384);
    htmlHeaderStream(html, "Подключение к профилю");
    html += "<h1>Подключение к профилю</h1><p>Выбран профиль: <b>";
    html.writeEscaped(wifiSsid);
    html += "</b>.</p><p>Контроллер применит профиль и перезапустится для подключения.</p><p>После перезапуска откройте контроллер по новому IP-адресу.</p>";
    htmlFooterStream(html);
    html.finish();
    networkRestartPending = true;
    networkRestartAt = millis() + 1200;
}

void handleNetworkNew()
{
    if (!requireWebAuth()) return;

    beginHtmlStreamResponse();

    HtmlStreamWriter html;

    htmlHeaderStream(
            html,
            "Сеть"
        );

    // --------------------------------------------------------
    // Setup / Recovery information
    // --------------------------------------------------------

    if (
        currentMode == "SETUP" ||
        currentMode == "RECOVERY"
    )
    {
        html +=
            "<div class='warning'>";

        html +=
            "Контроллер работает через точку "
            "доступа настройки.";

        html +=
            "<br><br>";

        html +=
            "<b>SSID:</b> ";

        html.writeEscaped(
                deviceId
            );

        html +=
            "<br>";

        html +=
            "<b>Пароль:</b> ";

        html +=
            AP_PASSWORD;

        html +=
            "<br>";

        html +=
            "<b>IP:</b> ";

        html +=
            WiFi.softAPIP();

        html +=
            "</div>";
    }

    // --------------------------------------------------------
    // Available networks
    // --------------------------------------------------------

    html +=
        "<div class='scan'>";

    html +=
        "<b>Доступные Wi-Fi сети</b>";

    html +=
        "<form "
        "id='networkScanForm' "
        "action='/network-scan' "
        "method='GET'>";

    html +=
        "<button "
        "id='networkScanButton' "
        "type='submit'>";

    html +=
        "Обновить список";

    html +=
        "</button>";

    html +=
        "</form>";

    html +=
        "<div id='wifiScanStatus' class='wifi-scan-status'></div>";


    if (
        wifiScanAvailable &&
        wifiNetworkCount > 0
    )
    {
        html +=
            "<label>Выберите сеть</label>";

        html +=
            "<select "
            "id='wifiSelect' "
            "name='selectedSsid' "
            "form='networkForm'>";

        html +=
            "<option value=''>"
            "-- выбрать сеть --"
            "</option>";

        for (
            int i = 0;
            i < wifiNetworkCount;
            i++
        )
        {
            const bool hiddenSsid = wifiNetworks[i].ssid.length() == 0;

            html +=
                "<option value='";

            html.writeEscaped(
                    wifiNetworks[i].ssid
                );

            html +=
                "' data-security='";

            html.writeEscaped(
                    wifiEncryptionName(
                        wifiNetworks[i].encryption
                    )
                );

            html +=
                "'";

            if (
                wifiNetworks[i].ssid ==
                wifiSsid
            )
            {
                html +=
                    " selected";
            }

            html +=
                ">";

            if (hiddenSsid)
                html += "(скрытая сеть)";
            else
                html.writeEscaped(wifiNetworks[i].ssid);

            html +=
                " [";

            html +=
                (int)wifiNetworks[i].rssi;

            html +=
                " dBm";

            html +=
                "  " ;

            if (wifiNetworks[i].encryption == WIFI_AUTH_OPEN)
            {
                html +=
                    "Open";
            }
            else
            {
                html +=
                    "&#128274; ";
                html.writeEscaped(
                        wifiEncryptionName(
                            wifiNetworks[i].encryption
                        )
                    );
            }

            html +=
                "]";

            html +=
                "</option>";
        }

        html +=
            "</select>";
    }
    else
    {
        html +=
            "<p>";

        html +=
            "Список ещё не обновлялся.";

        html +=
            "</p>";
    }

    html +=
        "</div>";

    // --------------------------------------------------------
    // Network configuration form
    // --------------------------------------------------------

    html +=
        "<form "
        "id='networkForm' "
        "action='/network-save' "
        "method='POST'>";

    html += "<input type='hidden' id='selectedSsidDisplay' value='";
    html.writeEscaped(wifiSsid);
    html += "'>";
    html += "<div class='network-form-grid'>";
    html += "<div class='field'><label>Безопасность выбранной сети</label>";
    html += "<input type='text' id='selectedSecurityDisplay' readonly value='' placeholder='Не определена'></div>";
    html += "<div class='field'><label for='wifiPassword'>Пароль Wi-Fi</label>";
    html += "<input type='password' id='wifiPassword' name='password' value=''>";
    html += "<label class='show-password'><input type='checkbox' id='showWifiPassword' class='checkbox-inline-control'>Показать пароль</label></div>";
    html += "<div class='field'><label>SSID вручную</label>";
    html += "<input type='text' id='manualSsid' name='manualSsid' placeholder='Для скрытой сети'></div></div>";

    html += "<div class='network-form-grid'>";
    html += "<div class='field'><label>Получение IP</label><select id='dhcp' name='dhcp'>";
    html += "<option value='1'";
    if (dhcp) html += " selected";
    html += ">DHCP</option><option value='0'";
    if (!dhcp) html += " selected";
    html += ">Статический IP</option></select></div>";
    html += "<div class='field'><label>Статический IP</label><input type='text' id='staticIp' name='ip' value='";
    html.writeEscaped(staticIp);
    html += "'></div>";
    html += "<div class='field'><label>Маска</label><input type='text' id='subnetMask' name='mask' value='";
    html.writeEscaped(subnetMask);
    html += "'></div>";
    html += "<div class='field'><label>Шлюз</label><input type='text' id='gateway' name='gateway' value='";
    html.writeEscaped(gateway);
    html += "'></div>";
    html += "<div class='field'><label>DNS</label><input type='text' id='dns' name='dns' value='";
    html.writeEscaped(dns);
    html += "'></div></div>";

    html += "<label class='inline-checkbox'>";
    html += "<input type='checkbox' id='portForward' name='portForward' value='1' class='checkbox-inline-control'";
    if (portForwardEnabled) html += " checked";
    html += ">Доступ через проброс порта</label>";
    html += "<div class='network-form-grid'>";
    html += "<div class='field'><label>Внешний IP</label><input type='text' id='externalIp' name='externalIp' value='";
    html.writeEscaped(externalIp);
    html += "' placeholder='например, 172.17.12.110'></div>";
    html += "<div class='field'><label>Внешний порт</label><input type='number' id='externalPort' name='externalPort' min='1' max='65535' value='";
    if (externalPort > 0) html += (int)externalPort;
    html += "' placeholder='например, 9080'></div></div>";
    html += "<div id='portForwardWarning' class='warning port-forward-warning'>";
    html += "Внимание: контроллер будет доступен через проброс порта.";
    html += "</div>";

    html +=
        "<button id='networkSaveButton' type='submit' disabled>"
        "Сохранить и Подключиться"
        "</button>";

    html += "</form>";

    html +=
        "<div id='serviceModal' class='service-modal-overlay'>"
        "<div class='service-modal-panel'>"
        "<h2>Требуется сервисный пароль</h2>"
        "<p>Для изменения сетевых настроек требуется сервисный пароль.</p>"
        "<label>Сервисный пароль</label>"
        "<input type='password' id='networkServicePassword' autocomplete='current-password'>"
        "<div class='service-modal-actions'>"
        "<button type='button' id='serviceConfirmButton'>Подтвердить</button>"
        "<button type='button' id='serviceCancelButton'>Отмена</button>"
        "</div></div></div>";



    // --------------------------------------------------------
    // Current state
    // --------------------------------------------------------

    html +=
        "<div class='info'>";

    html +=
        "<b>Текущее состояние:</b><br>";

    if (
        WiFi.status() ==
        WL_CONNECTED
    )
    {
        html +=
            "Wi-Fi подключен<br>";

        html +=
            "SSID: ";
        html.writeEscaped(WiFi.SSID());
        html += "<br>";

        html +=
            "IP: ";
        html += WiFi.localIP();
        html += "<br>";

        html +=
            "Маска: ";
        html += WiFi.subnetMask();
        html += "<br>";

        html +=
            "Gateway: ";
        html += WiFi.gatewayIP();
        html += "<br>";

        html +=
            "DNS: ";
        html += WiFi.dnsIP();
        html += "<br>";

        html +=
            "RSSI: ";
        html += (int)WiFi.RSSI();
        html += " dBm";
    }
    else
    {
        html +=
            "Wi-Fi не подключен";
    }

    html +=
        "</div>";

    htmlFooterStream(html);

    html.finish();
}


// ============================================================
// COMMON — NETWORK SCAN PAGE
// ============================================================

void handleNetworkScan()
{
    if (!requireWebAuth()) return;

    scanWiFiNetworks();

    server.sendHeader(
        "Location",
        "/network-new",
        true
    );

    server.send(
        302,
        "text/plain",
        ""
    );
}


// ============================================================
// COMMON — SAVE NETWORK SETTINGS
// ============================================================

void handleNetworkSaveCancel()
{
    pendingWiFiSave.valid = false;
    server.sendHeader("Location", "/network-new", true);
    server.send(303, "text/plain; charset=UTF-8", "Cancelled");
}


void handleNetworkSave()
{
    if (!requireServiceAuth()) return;

    const bool confirmingReplacement = server.hasArg("replaceIndex") && pendingWiFiSave.valid;
    const int replacementIndex = confirmingReplacement ? server.arg("replaceIndex").toInt() : -1;
    if (confirmingReplacement && (replacementIndex < 0 || replacementIndex >= savedWiFiProfileCount))
    {
        pendingWiFiSave.valid = false;
        beginHtmlStreamResponse(400);

        HtmlStreamWriter html;
        htmlHeaderStream(html, "Ошибка");
        html += "<h1>Не удалось выбрать профиль</h1>";
        html += "<p>Список профилей изменился. Повторите операцию.</p>";
        html += "<p><a class='button' href='/network-new'>Вернуться к подключению</a></p>";
        htmlFooterStream(html);
            html.finish();
        html.finish();
        return;
    }

    const bool testConnection = (currentMode == "SETUP" || currentMode == "RECOVERY");

    // Keep the current saved configuration intact only when a connection
    // test may need to roll back to it. NORMAL mode does not need these copies.
    String oldWifiSsid;
    String oldWifiPassword;
    bool oldDhcp = dhcp;
    String oldStaticIp;
    String oldSubnetMask;
    String oldGateway;
    String oldDns;
    bool oldPortForwardEnabled = portForwardEnabled;
    String oldExternalIp;
    uint16_t oldExternalPort = externalPort;
    bool oldCommonConfigured = commonConfigured;
    SavedWiFiProfile oldSavedProfiles[MAX_SAVED_WIFI_PROFILES];
    for (uint8_t i = 0; i < MAX_SAVED_WIFI_PROFILES; ++i) oldSavedProfiles[i] = savedWiFiProfiles[i];
    const uint8_t oldSavedProfileCount = savedWiFiProfileCount;

    auto restoreOldCommonConfig = [&]() {
        wifiSsid = oldWifiSsid; wifiPassword = oldWifiPassword; dhcp = oldDhcp;
        staticIp = oldStaticIp; subnetMask = oldSubnetMask; gateway = oldGateway; dns = oldDns;
        portForwardEnabled = oldPortForwardEnabled; externalIp = oldExternalIp; externalPort = oldExternalPort;
        commonConfigured = oldCommonConfigured;
        if (!saveCommonConfig()) Serial.println("ERROR: could not restore previous COMMON configuration after failed network save.");
    };
    auto restoreOldWiFiProfiles = [&]() {
        for (uint8_t i = 0; i < MAX_SAVED_WIFI_PROFILES; ++i) savedWiFiProfiles[i] = oldSavedProfiles[i];
        savedWiFiProfileCount = oldSavedProfileCount;
        if (!saveWiFiProfiles()) Serial.println("ERROR: could not restore previous Wi-Fi profiles after failed network save.");
    };

    oldWifiSsid = wifiSsid;
    oldWifiPassword = wifiPassword;
    oldStaticIp = staticIp;
    oldSubnetMask = subnetMask;
    oldGateway = gateway;
    oldDns = dns;
    oldExternalIp = externalIp;

    // Previous configuration snapshot is used if NVS persistence fails.

    String newWifiSsid;
    if (confirmingReplacement)
    {
        newWifiSsid = pendingWiFiSave.ssid;
    }
    else
    {
        newWifiSsid = server.arg("manualSsid");
        if (newWifiSsid.length() == 0)
        {
            newWifiSsid = server.arg("selectedSsid");
            if (newWifiSsid.length() == 0)
            {
                newWifiSsid = wifiSsid;
            }
        }
    }

    if (newWifiSsid.length() == 0)
    {
        server.send(400,"text/plain; charset=UTF-8","Wi-Fi SSID is required.");
        return;
    }

    String newWifiPassword = confirmingReplacement ? pendingWiFiSave.password : server.arg("password");
    int existingProfileIndex = findWiFiProfile(newWifiSsid);
    if (newWifiPassword.length() == 0 && existingProfileIndex >= 0)
    {
        // Blank password keeps the stored password when reusing/editing a profile.
        newWifiPassword = savedWiFiProfiles[existingProfileIndex].password;
    }
    else if (newWifiPassword.length() == 0 && newWifiSsid == wifiSsid)
    {
        newWifiPassword = wifiPassword;
    }

    bool newDhcp = confirmingReplacement ? pendingWiFiSave.dhcp : (server.arg("dhcp") == "1");
    String newStaticIp = confirmingReplacement ? pendingWiFiSave.ip : server.arg("ip");
    String newSubnetMask = confirmingReplacement ? pendingWiFiSave.subnet : server.arg("mask");
    String newGateway = confirmingReplacement ? pendingWiFiSave.gateway : server.arg("gateway");
    String newDns = confirmingReplacement ? pendingWiFiSave.dns : server.arg("dns");
    bool newPortForwardEnabled = confirmingReplacement ? pendingWiFiSave.portForward : (server.arg("portForward") == "1");
    String newExternalIp = confirmingReplacement ? pendingWiFiSave.externalIp : server.arg("externalIp");
    long newExternalPortValue = confirmingReplacement ? (long)pendingWiFiSave.externalPort : server.arg("externalPort").toInt();
    uint16_t newExternalPort = 0;

    if (newExternalPortValue >= 1 && newExternalPortValue <= 65535)
    {
        newExternalPort = (uint16_t)newExternalPortValue;
    }

    if (newPortForwardEnabled)
    {
        IPAddress externalAddress;
        if (!externalAddress.fromString(newExternalIp) || newExternalPortValue < 1 || newExternalPortValue > 65535)
        {
            beginHtmlStreamResponse(400);

            HtmlStreamWriter html;
            html += "<h1>Ошибка</h1>";
            html += "<p>Для внешнего доступа укажите корректный IP и порт.</p>";
            html += "<p><a href='/network'>Вернуться к настройкам сети</a></p>";
            html.finish();
            return;
        }
    }

    // If this is a new network and all five slots are occupied, ask the user
    // which profile to replace before attempting connection. Cancel leaves the
    // current configuration and all saved profiles untouched.
    if (!confirmingReplacement && existingProfileIndex < 0 && savedWiFiProfileCount >= MAX_SAVED_WIFI_PROFILES)
    {
        pendingWiFiSave.valid = true;
        pendingWiFiSave.ssid = newWifiSsid;
        pendingWiFiSave.password = newWifiPassword;
        pendingWiFiSave.dhcp = newDhcp;
        pendingWiFiSave.ip = newStaticIp;
        pendingWiFiSave.subnet = newSubnetMask;
        pendingWiFiSave.gateway = newGateway;
        pendingWiFiSave.dns = newDns;
        pendingWiFiSave.portForward = newPortForwardEnabled;
        pendingWiFiSave.externalIp = newExternalIp;
        pendingWiFiSave.externalPort = newExternalPort;

        beginHtmlStreamResponse();

        HtmlStreamWriter html;
        htmlHeaderStream(html, "Выбор профиля для замены");
        html += "<h1>Список профилей заполнен</h1>";
        html += "<p>Сохранено пять профилей. Выберите профиль, который можно заменить новой сетью:</p>";
        html += "<form action='/network-save' method='POST'>";
        for (uint8_t i = 0; i < savedWiFiProfileCount; ++i)
        {
            html += "<label class='profile-card wifi-replace-card'>";
            char profileIndex[4];
            char profileNumber[4];
            snprintf(profileIndex, sizeof(profileIndex), "%u", (unsigned)i);
            snprintf(profileNumber, sizeof(profileNumber), "%u", (unsigned)(i + 1));
            html += "<input type='radio' name='replaceIndex' value='";
            html += profileIndex;
            html += "' required class='wifi-replace-radio'>";
            html += "<span><b>";
            html += profileNumber;
            html += ". ";
            html.writeEscaped(savedWiFiProfiles[i].ssid);
            html += "</b><br>";
            html += savedWiFiProfiles[i].dhcp ? "DHCP" : "Статический IP";
            if (WiFi.status() == WL_CONNECTED && WiFi.SSID() == savedWiFiProfiles[i].ssid)
                html += "<br><strong>Текущая сеть</strong>";
            html += "</span></label>";
        }
        html += "<p class='warning'>Выбранный профиль будет заменён только после успешного подключения к новой сети.</p>";
        html += "<label>Сервисный пароль<input type='password' name='servicePassword' required autocomplete='current-password'></label>";
        html += "<div class='network-replace-actions'>";
        html += "<button type='submit'>Заменить выбранный профиль и подключиться</button>";
        html += "<a class='button' href='/network-save-cancel'>Отмена</a></div></form>";
        htmlFooterStream(html);
            html.finish();
        return;
    }

    wifiSsid = newWifiSsid;
    wifiPassword = newWifiPassword;
    dhcp = newDhcp;
    staticIp = newStaticIp;
    subnetMask = newSubnetMask;
    gateway = newGateway;
    dns = newDns;
    portForwardEnabled = newPortForwardEnabled;
    externalIp = newExternalIp;
    externalPort = newExternalPort;
    commonConfigured = true;
    if (confirmingReplacement) pendingWiFiSave.valid = false;

    bool connected = false;

    if (testConnection)
    {
        Serial.println();
        Serial.println("========================================");
        Serial.println("TESTING NEW WI-FI SETTINGS");
        Serial.println("========================================");
        WiFi.mode(WIFI_AP_STA);
        connected = connectToSavedWiFi(true);
    }

    if (testConnection)
    {
        if (connected)
        {
            // Commit the recoverable A/B profile bank before COMMON.
            if (!saveCurrentWiFiProfile(replacementIndex))
            {
                Serial.println("ERROR: Wi-Fi connection succeeded, but saving the profile failed.");

                // Keep the live connection, but restore the previous persistent
                // COMMON configuration so startup cannot select an older profile
                // while believing that the new profile was saved.
                wifiSsid = oldWifiSsid;
                wifiPassword = oldWifiPassword;
                dhcp = oldDhcp;
                staticIp = oldStaticIp;
                subnetMask = oldSubnetMask;
                gateway = oldGateway;
                dns = oldDns;
                portForwardEnabled = oldPortForwardEnabled;
                externalIp = oldExternalIp;
                externalPort = oldExternalPort;
                commonConfigured = oldCommonConfigured;

                if (!saveCommonConfig())
                    Serial.println("ERROR: could not restore previous COMMON configuration after profile save failure.");

                beginHtmlStreamResponse(500);
                HtmlStreamWriter errorHtml;
                htmlHeaderStream(errorHtml, "Ошибка сохранения профиля");
                errorHtml += "<h1>Не удалось сохранить Wi-Fi профиль</h1>";
                errorHtml += "<p>Подключение к новой сети установлено, но профиль не записан в постоянную память. Перезапуск отменён, чтобы не потерять доступ к контроллеру.</p>";
                errorHtml += "<p>Текущая Wi-Fi связь остаётся активной. Повторите сохранение профиля.</p>";
                htmlFooterStream(errorHtml);
                errorHtml.finish();
                return;
            }

            if (!saveCommonConfig())
            {
                Serial.println("ERROR: Wi-Fi profile was committed, but COMMON configuration save failed.");
                restoreOldWiFiProfiles();
                restoreOldCommonConfig();
                beginHtmlStreamResponse(500);
                HtmlStreamWriter errorHtml;
                htmlHeaderStream(errorHtml, "Ошибка сохранения");
                errorHtml += "<h1>Не удалось сохранить настройки Wi-Fi</h1>";
                errorHtml += "<p>Профиль восстановлен насколько позволило хранилище. Подключение остаётся активным; перезапуск отменён.</p>";
                htmlFooterStream(errorHtml);
                errorHtml.finish();
                return;
            }

            beginHtmlStreamResponse();
            HtmlStreamWriter html;
            htmlHeaderStream(html, "Wi-Fi подключен");
            html += "<h1>Wi-Fi подключен</h1>";
            html += "<div class='info'>";
            html += "<b>SSID:</b> ";
            html.writeEscaped(wifiSsid);
            html += "<br><b>IP:</b> ";
            html += WiFi.localIP();
            html += "<br><b>Gateway:</b> ";
            html += WiFi.gatewayIP();
            html += "<br><b>Маска:</b> ";
            html += WiFi.subnetMask();
            html += "<br><b>DNS:</b> ";
            html += WiFi.dnsIP();
            html += "<br><b>RSSI:</b> ";
            html += (int)WiFi.RSSI();
            html += " dBm<br><b>Канал:</b> ";
            html += (int)WiFi.channel();
            html += "<br><b>BSSID:</b> ";
            html.writeEscaped(WiFi.BSSIDstr());
            if (portForwardEnabled && externalIp.length() > 0)
            {
                html += "<br><br><b>Внешний доступ:</b> через проброс порта<br>";
                html += "IP: ";
                html.writeEscaped(externalIp);
                html += "<br>Порт: ";
                html += (int)externalPort;
            }
            html += "</div>";
            html += "<p>Новая конфигурация сохранена. Контроллер будет перезапущен через 3 секунды.</p>";
            html += "<p><b>После перезапуска:</b> подключитесь к сети <b>";
            html.writeEscaped(wifiSsid);
            html += "</b> и откройте <a href='http://";
            html += WiFi.localIP();
            html += "/'>http://";
            html += WiFi.localIP();
            html += "/</a>.</p>";
            html += "<p>Старый адрес 192.168.4.1 после смены сети использоваться не будет.</p>";
            htmlFooterStream(html);
            html.finish();

            // Do not block the HTTP handler. The Wi-Fi connection has already
            // changed, so restarting here with delay() can leave the browser
            // waiting on the old AP connection. Schedule the restart in loop().
            networkRestartPending = true;
            networkRestartAt = millis() + 3000;
            Serial.println("NEW WI-FI CONFIGURATION SAVED");
            Serial.print("SSID: ");
            Serial.println(wifiSsid);
            Serial.print("IP: ");
            Serial.println(WiFi.localIP());
            Serial.println("Restart scheduled in 3 seconds.");
            return;
        }

        // Failure: restore the old RAM configuration. NVS was not changed.
        wifiSsid = oldWifiSsid;
        wifiPassword = oldWifiPassword;
        dhcp = oldDhcp;
        staticIp = oldStaticIp;
        subnetMask = oldSubnetMask;
        gateway = oldGateway;
        dns = oldDns;
        portForwardEnabled = oldPortForwardEnabled;
        externalIp = oldExternalIp;
        externalPort = oldExternalPort;
        commonConfigured = oldCommonConfigured;

        wl_status_t status = WiFi.status();
        beginHtmlStreamResponse();

        HtmlStreamWriter html;
        htmlHeaderStream(html, "Ошибка подключения");
        html += "<h1>Wi-Fi не подключен</h1>";
        html += "<div class='warning'>";
        html += "<b>SSID:</b> ";
        html.writeEscaped(newWifiSsid);
        html += "<br><b>Режим IP:</b> ";
        html += newDhcp ? "DHCP" : "Статический IP";
        html += "<br><b>WiFi.status():</b> ";
        html += (int)status;
        html += " — ";
        html += wifiStatusName(status);
        html += "<br><br>";
        html += "Новую конфигурацию не сохраняли. Предыдущая рабочая конфигурация сохранена.";
        html += "</div>";
        html += "<p><a href='/network'>Вернуться к настройкам сети</a></p>";
        htmlFooterStream(html);
            html.finish();
        return;
    }

    // NORMAL mode: commit the recoverable A/B profile bank before COMMON.
    if (!saveCurrentWiFiProfile(replacementIndex))
    {
        Serial.println("ERROR: could not save Wi-Fi profile in NORMAL mode.");
        restoreOldCommonConfig();
        beginHtmlStreamResponse(500);
        HtmlStreamWriter errorHtml;
        htmlHeaderStream(errorHtml, "Ошибка сохранения профиля");
        errorHtml += "<h1>Не удалось сохранить Wi-Fi профиль</h1>";
        errorHtml += "<p>Новая сеть не применена, перезапуск отменён. Проверьте доступность NVS и повторите операцию.</p>";
        htmlFooterStream(errorHtml);
        errorHtml.finish();
        return;
    }

    if (!saveCommonConfig())
    {
        Serial.println("ERROR: Wi-Fi profile was committed, but COMMON network settings could not be saved.");
        restoreOldWiFiProfiles();
        restoreOldCommonConfig();
        beginHtmlStreamResponse(500);
        HtmlStreamWriter errorHtml;
        htmlHeaderStream(errorHtml, "Ошибка сохранения");
        errorHtml += "<h1>Не удалось сохранить настройки сети</h1>";
        errorHtml += "<p>Предыдущие настройки восстановлены насколько позволило хранилище. Изменения не применены, перезапуск отменён.</p>";
        htmlFooterStream(errorHtml);
        errorHtml.finish();
        return;
    }

    beginHtmlStreamResponse();

    HtmlStreamWriter html;
    htmlHeaderStream(html, "Сеть сохранена");
    html += "<h1>Настройки сохранены</h1>";
    html += "<div class='info'>";
    html += "<b>SSID:</b> "; html.writeEscaped(wifiSsid); html += "<br>";
    if (portForwardEnabled && externalIp.length() > 0)
    {
        html += "<b>Внешний доступ:</b> через проброс порта<br>";
        html += "<b>Внешний IP:</b> "; html.writeEscaped(externalIp); html += "<br>";
        html += "<b>Внешний порт:</b> "; html += (int)externalPort; html += "<br>";
    }
    html += "<br>Контроллер будет перезапущен для подключения к новой сети.";
    html += "</div>";
    html += "<p>После подключения IP-адрес и параметры соединения будут выведены в Serial Monitor.</p>";
    htmlFooterStream(html);
            html.finish();

    // Apply the saved configuration after the HTTP response has been sent.
    networkRestartPending = true;
    networkRestartAt = millis() + 1000;

    Serial.println("NETWORK CONFIGURATION SAVED");
    Serial.print("SSID: ");
    Serial.println(wifiSsid);
    Serial.println("Restart scheduled in 1 second.");
}


// ============================================================
// COMMON — DEVICE PAGE
// ============================================================

void handleDevice()
{
    if (!requireWebAuth()) return;

    beginHtmlStreamResponse();

    HtmlStreamWriter html;
    htmlHeaderStream(html, "Устройство");

    html += "<h1>Устройство</h1>";
    html += "<form action='/device-save' method='POST'>";

    html += "<label>Device ID</label>";
    html += "<input type='text' value='";
    html.writeEscaped(deviceId);
    html += "' disabled>";

    html += "<label>Serial Number</label>";
    html += "<input type='text' name='serial' value='";
    html.writeEscaped(serialNumber);
    html += "'>";

    html += "<label>Device Name</label>";
    html += "<input type='text' name='deviceName' value='";
    html.writeEscaped(deviceName);
    html += "'>";

    html += "<label>Controller Type</label>";
    html += "<input type='text' name='controllerType' value='";
    html.writeEscaped(controllerType);
    html += "'>";

    html += "<button type='submit'>Сохранить</button>";
    html += "</form>";

    htmlFooterStream(html);
        html.finish();
}


// ============================================================
// COMMON — DEVICE SAVE
// ============================================================

void handleDeviceSave()
{
    if (!requireWebAuth()) return;

    String oldSerialNumber = serialNumber;
    String oldDeviceName = deviceName;
    String oldControllerType = controllerType;

    if (
        server.hasArg("serial")
    )
    {
        serialNumber =
            server.arg(
                "serial"
            );
    }

    if (
        server.hasArg("deviceName")
    )
    {
        deviceName =
            server.arg(
                "deviceName"
            );
    }

    if (
        server.hasArg(
            "controllerType"
        )
    )
    {
        controllerType =
            server.arg(
                "controllerType"
            );
    }

    if (!saveCommonConfig())
    {
        serialNumber = oldSerialNumber;
        deviceName = oldDeviceName;
        controllerType = oldControllerType;

        beginHtmlStreamResponse(500);
        HtmlStreamWriter errorHtml;
        htmlHeaderStream(errorHtml, "Ошибка сохранения");
        errorHtml += "<h1>Не удалось сохранить настройки</h1>";
        errorHtml += "<p>Хранилище настроек недоступно или запись завершилась ошибкой. Изменения не применены.</p>";
        errorHtml += "<p><a href='/device'>Вернуться</a></p>";
        htmlFooterStream(errorHtml);
        errorHtml.finish();
        return;
    }

    beginHtmlStreamResponse();

    HtmlStreamWriter html;
    htmlHeaderStream(html, "Сохранено");
    html += "<h1>Сохранено</h1>";
    html += "<p><a href='/device'>Вернуться</a></p>";
    htmlFooterStream(html);
        html.finish();
}


// ============================================================
inline void appCatalogPage(bool products);
inline void appScaleProfilesPage();

// COMMON — APPLICATION PAGE
// ============================================================

void handleApplicationProducts()
{
    if (!requireWebAuth()) return;
    appCatalogPage(true);
}

void handleScaleProfiles()
{
    if (!requireWebAuth()) return;
    appScaleProfilesPage();
}

void handleApplicationTemplates()
{
    if (!requireWebAuth()) return;
    appCatalogPage(false);
}

void handleApplicationSettings()
{
    if (!requireWebAuth()) return;
    appSettingsPage();
}

void handleTemplateBuilder()
{
    if (!requireWebAuth()) return;
    appTemplateBuilderPage();
}

void handleApplication()
{
    if (!isWebSessionAuthenticated())
    {
        if (server.hasArg("api"))
        {
            server.send(401, "application/json; charset=UTF-8", "{\"ok\":false,\"error\":\"unauthorized\"}");
            return;
        }
        if (!requireWebAuth()) return;
    }
    appWebPage();
}


// APPLICATION file uploads use the same authenticated WebServer multipart
// lifecycle as OTA, but every filesystem operation is delegated to the worker.
static bool submitApplicationFileUploadEvent(CommonAppFileUploadEvent event,
                                               const uint8_t* data = nullptr,
                                               size_t length = 0,
                                               size_t totalSize = 0,
                                               const char* filename = nullptr,
                                               uint8_t catalogKind = 0)
{
    CommonAppFileUploadRequest request = {};
    request.event = event;
    request.data = data;
    request.length = length;
    request.totalSize = totalSize;
    request.catalogKind = catalogKind;
    if (filename != nullptr) {
        const size_t filenameLength = strlen(filename);
        if (filenameLength > COMMON_APP_FILE_UPLOAD_FILENAME_MAX) return false;
        memcpy(request.filename, filename, filenameLength + 1);
    }
    return commonSubmitApplicationFileUpload(request);
}

static void handleApplicationFileUploadDataForKind(uint8_t routeCatalogKind)
{
    HTTPUpload& upload = server.upload();
    if (upload.status == UPLOAD_FILE_START)
    {
        applicationFileUploadHttpError = !isWebSessionAuthenticated();
        applicationFileUploadErrorStage = applicationFileUploadHttpError ? 1 : 0;
        if (applicationFileUploadHttpError && !requireWebAuth()) return;
        size_t declaredSize = 0;
        if (server.hasArg("size")) {
            const String sizeText = server.arg("size");
            if (sizeText.length() == 0 || sizeText.length() > 9) {
                applicationFileUploadHttpError = true;
                applicationFileUploadErrorStage = 2;
                return;
            }
            for (size_t i = 0; i < sizeText.length(); ++i) {
                if (sizeText[i] < '0' || sizeText[i] > '9') {
                    applicationFileUploadHttpError = true;
                    applicationFileUploadErrorStage = 2;
                    return;
                }
            }
            declaredSize = static_cast<size_t>(strtoul(sizeText.c_str(), nullptr, 10));
            if (declaredSize == 0 || declaredSize > COMMON_APP_FILE_UPLOAD_TOTAL_MAX) {
                applicationFileUploadHttpError = true;
                applicationFileUploadErrorStage = 2;
                return;
            }
        }
        if (!applicationFileUploadHttpError &&
            !submitApplicationFileUploadEvent(CommonAppFileUploadEvent::START,
                                               nullptr, 0, declaredSize,
                                               upload.filename.c_str(), routeCatalogKind)) {
            applicationFileUploadHttpError = true;
            applicationFileUploadErrorStage =
                static_cast<uint8_t>(30 + applicationFileUploadSubmitError);
        }
    }
    else if (upload.status == UPLOAD_FILE_WRITE)
    {
        if (applicationFileUploadHttpError) return;
        if (!submitApplicationFileUploadEvent(CommonAppFileUploadEvent::WRITE,
                                               upload.buf, upload.currentSize))
        {
            applicationFileUploadHttpError = true;
            applicationFileUploadErrorStage = 4;
            const uint8_t writeErrorDetail = applicationFileUploadSubmitError;
            submitApplicationFileUploadEvent(CommonAppFileUploadEvent::ABORT);
            applicationFileUploadSubmitError = writeErrorDetail;
        }
    }
    else if (upload.status == UPLOAD_FILE_END)
    {
        if (!applicationFileUploadHttpError &&
            !submitApplicationFileUploadEvent(CommonAppFileUploadEvent::FINISH)) {
            applicationFileUploadHttpError = true;
            applicationFileUploadErrorStage = 5;
        }
    }
    else if (upload.status == UPLOAD_FILE_ABORTED)
    {
        applicationFileUploadHttpError = true;
        applicationFileUploadErrorStage = 6;
        submitApplicationFileUploadEvent(CommonAppFileUploadEvent::ABORT);
    }
}


void handleApplicationProductsUploadData()
{
    handleApplicationFileUploadDataForKind(1);
}

void handleApplicationTemplatesUploadData()
{
    handleApplicationFileUploadDataForKind(2);
}

void handleApplicationFileUpload()
{
    if (!requireWebAuth()) return;
    server.sendHeader("Cache-Control", "no-store");
    char response[96];
    if (applicationFileUploadHttpError) {
        snprintf(response, sizeof(response),
                 "{\"ok\":false,\"error\":\"upload_failed\",\"stage\":%u,\"detail\":%u}",
                 static_cast<unsigned>(applicationFileUploadErrorStage),
                 static_cast<unsigned>(applicationFileUploadSubmitError));
    } else {
        strcpy(response, "{\"ok\":true}");
    }
    server.send(applicationFileUploadHttpError ? 500 : 200,
                "application/json; charset=UTF-8", response);
    applicationFileUploadHttpError = false;
    applicationFileUploadErrorStage = 0;
}

void handleApplicationCatalogItem()
{
    if (!requireWebAuth()) return;
    if (!server.hasArg("kind")) {
        server.send(400, "text/plain; charset=UTF-8", "missing kind");
        return;
    }

    const String kind = server.arg("kind");
    const bool selected = server.hasArg("selected") && server.arg("selected") == "1";
    const String indexText = server.hasArg("index") ? server.arg("index") : String();
    const String offsetText = server.hasArg("offset") ? server.arg("offset") : String();
    const char* action = nullptr;
    char payload[6] = {};
    size_t payloadLength = 0;

    if (kind == "product-json") {
        if (offsetText.length() == 0 || offsetText.length() > 5) {
            server.send(400, "text/plain; charset=UTF-8", "invalid offset");
            return;
        }
        for (size_t i = 0; i < offsetText.length(); ++i) {
            if (offsetText[i] < '0' || offsetText[i] > '9') {
                server.send(400, "text/plain; charset=UTF-8", "invalid offset");
                return;
            }
        }
        memcpy(payload, offsetText.c_str(), offsetText.length());
        payloadLength = offsetText.length();
        action = "product-catalog-chunk";
    } else if (kind == "print-diagnostic") {
        action = "print-diagnostic";
    } else if (selected) {
        if (kind == "product") action = "product-current";
        else if (kind == "template") action = "template-current";
    } else {
        if (indexText.length() == 0 || indexText.length() > 2) {
            server.send(400, "text/plain; charset=UTF-8", "invalid index");
            return;
        }
        uint8_t index = 0;
        for (size_t i = 0; i < indexText.length(); ++i) {
            if (indexText[i] < '0' || indexText[i] > '9') {
                server.send(400, "text/plain; charset=UTF-8", "invalid index");
                return;
            }
            index = static_cast<uint8_t>(index * 10 + indexText[i] - '0');
        }
        if (kind == "product" && index < 50) action = "catalog-product";
        else if (kind == "template" && index < 10) action = "catalog-template";
        if (action != nullptr) {
            const int length = snprintf(payload, sizeof(payload), "%u", index);
            if (length <= 0) action = nullptr;
            else payloadLength = static_cast<size_t>(length);
        }
    }

    if (action == nullptr) {
        server.send(400, "text/plain; charset=UTF-8", "invalid catalog request");
        return;
    }

    uint32_t sequence = 0;
    if (!commonSubmitApplicationWebAction(
            action, payload, payloadLength, sequence)) {
        server.send(409, "text/plain; charset=UTF-8", "application busy");
        return;
    }

    const uint32_t startedAt = millis();
    CommonApplicationWebActionState state;
    do {
        state = commonGetApplicationWebActionState(sequence);
        if (state == CommonApplicationWebActionState::COMPLETED ||
            state == CommonApplicationWebActionState::FAILED)
            break;
        delay(1);
    } while (static_cast<uint32_t>(millis() - startedAt) < 5000);

    if (state != CommonApplicationWebActionState::COMPLETED ||
        applicationCatalogResponseLength == 0) {
        server.send(state == CommonApplicationWebActionState::FAILED ? 404 : 503,
                    "text/plain; charset=UTF-8", "catalog item unavailable");
        return;
    }

    const char* contentType = applicationCatalogResponseType == 1
        ? "application/x-ct-product"
        : ((applicationCatalogResponseType == 3 ||
            applicationCatalogResponseType == 4)
            ? "application/octet-stream" : "application/x-ct-template");
    server.setContentLength(applicationCatalogResponseLength);
    server.send(200, contentType, "");
    server.sendContent(
        reinterpret_cast<const char*>(applicationCatalogResponse),
        applicationCatalogResponseLength);
    server.sendContent("", 0);
}

static bool requestTemplatePreviewChunk(const char* filename, size_t offset,
                                           size_t& totalSize, size_t& bytesRead)
{
    char payload[80];
    const int payloadLength = snprintf(payload, sizeof(payload), "%s|%lu",
        filename, static_cast<unsigned long>(offset));
    if (payloadLength <= 0 || static_cast<size_t>(payloadLength) >= sizeof(payload))
        return false;
    uint32_t sequence = 0;
    if (!commonSubmitApplicationWebAction("template-preview", payload,
            static_cast<size_t>(payloadLength), sequence)) return false;
    const uint32_t startedAt = millis();
    CommonApplicationWebActionState state;
    do {
        state = commonGetApplicationWebActionState(sequence);
        if (state == CommonApplicationWebActionState::COMPLETED ||
            state == CommonApplicationWebActionState::FAILED) break;
        delay(1);
    } while (static_cast<uint32_t>(millis() - startedAt) < 5000);
    if (state != CommonApplicationWebActionState::COMPLETED ||
        applicationCatalogResponseType != 3 ||
        applicationCatalogResponseLength < 4) return false;
    totalSize = static_cast<size_t>(applicationCatalogResponse[0]) |
        (static_cast<size_t>(applicationCatalogResponse[1]) << 8) |
        (static_cast<size_t>(applicationCatalogResponse[2]) << 16) |
        (static_cast<size_t>(applicationCatalogResponse[3]) << 24);
    bytesRead = applicationCatalogResponseLength - 4;
    return totalSize > 0 && totalSize <= COMMON_APP_FILE_UPLOAD_TOTAL_MAX &&
           bytesRead <= 512 && offset <= totalSize;
}

void handleApplicationPreview()
{
    if (!requireWebAuth()) return;
    if (!server.hasArg("name")) {
        server.send(400, "text/plain; charset=UTF-8", "missing preview name");
        return;
    }
    const String name = server.arg("name");
    if (name.length() == 0 || name.length() > 63) {
        server.send(400, "text/plain; charset=UTF-8", "invalid preview name");
        return;
    }
    char filename[64] = {};
    memcpy(filename, name.c_str(), name.length());
    const char* extension = strrchr(filename, '.');
    const bool imageExtension = extension != nullptr &&
        (strcasecmp(extension, ".png") == 0 ||
         strcasecmp(extension, ".jpg") == 0 ||
         strcasecmp(extension, ".jpeg") == 0 ||
         strcasecmp(extension, ".svg") == 0);
    if (!commonAppFileUploadFilenameValid(filename) || !imageExtension) {
        server.send(400, "text/plain; charset=UTF-8", "invalid preview name");
        return;
    }

    size_t totalSize = 0;
    size_t bytesRead = 0;
    if (!requestTemplatePreviewChunk(filename, 0, totalSize, bytesRead) ||
        bytesRead == 0) {
        server.send(404, "text/plain; charset=UTF-8", "preview unavailable");
        return;
    }

    const char* contentType = "application/octet-stream";
    if (extension != nullptr) {
        if (strcasecmp(extension, ".png") == 0) contentType = "image/png";
        else if (strcasecmp(extension, ".jpg") == 0 ||
                 strcasecmp(extension, ".jpeg") == 0) contentType = "image/jpeg";
        else if (strcasecmp(extension, ".svg") == 0) contentType = "image/svg+xml";
    }
    server.sendHeader("Cache-Control", "no-store");
    server.setContentLength(totalSize);
    server.send(200, contentType, "");
    server.sendContent(reinterpret_cast<const char*>(applicationCatalogResponse + 4),
                       bytesRead);

    size_t offset = bytesRead;
    while (offset < totalSize) {
        size_t nextTotal = 0;
        size_t nextBytes = 0;
        if (!requestTemplatePreviewChunk(filename, offset, nextTotal, nextBytes) ||
            nextTotal != totalSize || nextBytes == 0) return;
        server.sendContent(reinterpret_cast<const char*>(applicationCatalogResponse + 4),
                           nextBytes);
        offset += nextBytes;
    }
    server.sendContent("", 0);
}

void handleApplicationWebActionStatus()
{
    if (!requireWebAuth()) return;
    if (!server.hasArg("sequence"))
    {
        server.send(400, "application/json; charset=UTF-8",
                    "{\"ok\":false,\"error\":\"missing_sequence\"}");
        return;
    }

    const String sequenceText = server.arg("sequence");
    if (sequenceText.length() == 0 || sequenceText.length() > 10)
    {
        server.send(400, "application/json; charset=UTF-8",
                    "{\"ok\":false,\"error\":\"invalid_sequence\"}");
        return;
    }
    for (size_t i = 0; i < sequenceText.length(); ++i)
    {
        if (sequenceText[i] < '0' || sequenceText[i] > '9')
        {
            server.send(400, "application/json; charset=UTF-8",
                        "{\"ok\":false,\"error\":\"invalid_sequence\"}");
            return;
        }
    }

    const uint32_t sequence = static_cast<uint32_t>(strtoul(sequenceText.c_str(), nullptr, 10));
    const CommonApplicationWebActionState state =
        commonGetApplicationWebActionState(sequence);
    if (state == CommonApplicationWebActionState::EMPTY)
    {
        server.send(404, "application/json; charset=UTF-8",
                    "{\"ok\":false,\"error\":\"unknown_sequence\"}");
        return;
    }
    if (state == CommonApplicationWebActionState::PENDING
        || state == CommonApplicationWebActionState::PROCESSING)
    {
        server.send(202, "application/json; charset=UTF-8",
                    "{\"ok\":true,\"completed\":false}");
        return;
    }

    const bool succeeded = state == CommonApplicationWebActionState::COMPLETED;
    server.send(200, "application/json; charset=UTF-8",
                succeeded
                    ? "{\"ok\":true,\"completed\":true}"
                    : "{\"ok\":false,\"completed\":true}");
}

void handleApplicationWebAction()
{
    if (!requireWebAuth()) return;

    if (!server.hasArg("action"))
    {
        server.send(400, "application/json; charset=UTF-8",
                    "{\"ok\":false,\"error\":\"missing_action\"}");
        return;
    }

    const String action = server.arg("action");
    const String payload = server.hasArg("payload") ? server.arg("payload") : String();
    if (payload.length() > COMMON_APP_WEB_ACTION_PAYLOAD_MAX)
    {
        server.send(413, "application/json; charset=UTF-8",
                    "{\"ok\":false,\"error\":\"payload_too_large\"}");
        return;
    }

    uint32_t sequence = 0;
    if (!commonSubmitApplicationWebAction(
            action.c_str(), payload.c_str(), payload.length(), sequence))
    {
        // Invalid arguments are distinguished from a busy mailbox.
        if (!commonAppWebActionNameValid(action.c_str()))
        {
            server.send(400, "application/json; charset=UTF-8",
                        "{\"ok\":false,\"error\":\"invalid_action\"}");
            return;
        }
        server.send(409, "application/json; charset=UTF-8",
                    "{\"ok\":false,\"error\":\"application_busy\"}");
        return;
    }

    char response[64];
    snprintf(response, sizeof(response),
             "{\"ok\":true,\"sequence\":%lu}",
             static_cast<unsigned long>(sequence));
    server.sendHeader("Cache-Control", "no-store");
    server.send(202, "application/json; charset=UTF-8", response);
}

// ============================================================
// COMMON — SECURITY SAVE
// ============================================================

void handleSecuritySave()
{
    if (!requireWebAuth())
    {
        return;
    }

    String type = server.hasArg("type") ? server.arg("type") : "";

    if (type == "web")
    {
        String newPassword = server.arg("newPassword");
        String confirmPassword = server.arg("confirmPassword");

        if (newPassword.length() < MIN_PASSWORD_LENGTH)
        {
            beginHtmlStreamResponse(400);
            HtmlStreamWriter html;
            htmlHeaderStream(html, "Ошибка");
            html += "<h1>Ошибка</h1><p>Пароль должен содержать не менее 4 символов.</p>";
            html += "<p><a href='/security'>Вернуться</a></p>";
            htmlFooterStream(html);
        html.finish();
            return;
        }

        if (newPassword != confirmPassword)
        {
            beginHtmlStreamResponse(400);
            HtmlStreamWriter html;
            htmlHeaderStream(html, "Ошибка");
            html += "<h1>Ошибка</h1><p>Пароли не совпадают.</p>";
            html += "<p><a href='/security'>Вернуться</a></p>";
            htmlFooterStream(html);
        html.finish();
            return;
        }

        String oldPassword = webPassword;
        webPassword = newPassword;
        if (!saveCommonConfig())
        {
            webPassword = oldPassword;
            beginHtmlStreamResponse(500);
            HtmlStreamWriter errorHtml;
            htmlHeaderStream(errorHtml, "Ошибка сохранения");
            errorHtml += "<h1>Не удалось сохранить пароль администратора</h1>";
            errorHtml += "<p>Старый пароль оставлен без изменений.</p>";
            errorHtml += "<p><a href='/security'>Вернуться</a></p>";
            htmlFooterStream(errorHtml);
            errorHtml.finish();
            return;
        }

        beginHtmlStreamResponse();
        HtmlStreamWriter html;
        htmlHeaderStream(html, "Пароль изменён");
        html += "<h1>Пароль администратора изменён</h1>";
        html += "<p>Новый пароль будет использоваться при следующем запросе авторизации.</p>";
        html += "<p><a href='/security'>Вернуться в раздел Безопасность</a></p>";
        htmlFooterStream(html);
        html.finish();
        return;
    }

    if (type == "service")
    {
        String currentPassword = server.arg("currentPassword");

        if (currentPassword != servicePassword)
        {
            logAuthEvent("SERVICE", false, "service");
            beginHtmlStreamResponse(401);
            HtmlStreamWriter html;
            htmlHeaderStream(html, "Ошибка");
            html += "<h1>Ошибка</h1><p>Неверный сервисный пароль.</p>";
            html += "<p><a href='/security'>Вернуться в раздел Безопасность</a></p>";
            htmlFooterStream(html);
        html.finish();
            return;
        }

        logAuthEvent("SERVICE", true, "service");

        String newPassword = server.arg("newPassword");
        String confirmPassword = server.arg("confirmPassword");

        if (newPassword.length() < MIN_PASSWORD_LENGTH)
        {
            beginHtmlStreamResponse(400);
            HtmlStreamWriter html;
            htmlHeaderStream(html, "Ошибка");
            html += "<h1>Ошибка</h1><p>Пароль должен содержать не менее 4 символов.</p>";
            html += "<p><a href='/security'>Вернуться</a></p>";
            htmlFooterStream(html);
        html.finish();
            return;
        }

        if (newPassword != confirmPassword)
        {
            beginHtmlStreamResponse(400);
            HtmlStreamWriter html;
            htmlHeaderStream(html, "Ошибка");
            html += "<h1>Ошибка</h1><p>Пароли не совпадают.</p>";
            html += "<p><a href='/security'>Вернуться</a></p>";
            htmlFooterStream(html);
        html.finish();
            return;
        }

        String oldPassword = servicePassword;
        servicePassword = newPassword;
        if (!saveCommonConfig())
        {
            servicePassword = oldPassword;
            beginHtmlStreamResponse(500);
            HtmlStreamWriter errorHtml;
            htmlHeaderStream(errorHtml, "Ошибка сохранения");
            errorHtml += "<h1>Не удалось сохранить сервисный пароль</h1>";
            errorHtml += "<p>Старый пароль оставлен без изменений.</p>";
            errorHtml += "<p><a href='/security'>Вернуться</a></p>";
            htmlFooterStream(errorHtml);
            errorHtml.finish();
            return;
        }

        beginHtmlStreamResponse();
        HtmlStreamWriter html;
        htmlHeaderStream(html, "Пароль изменён");
        html += "<h1>Сервисный пароль изменён</h1>";
        html += "<p>Новый пароль будет использоваться при следующем запросе авторизации.</p>";
        html += "<p><a href='/security'>Вернуться в раздел Безопасность</a></p>";
        htmlFooterStream(html);
        html.finish();
        return;
    }

    server.send(400, "text/plain; charset=UTF-8", "Invalid security request.");
}


// ============================================================
// COMMON — SECURITY AND MAINTENANCE PAGES
// ============================================================

void handleSecurity()
{
    if (!requireWebAuth()) return;

    beginHtmlStreamResponse();
    HtmlStreamWriter html(384);
    htmlHeaderStream(html, "Безопасность");
    html += "<p><a href='/'>Настройки устройства</a></p>";
    html += "<h1>Безопасность</h1>";

    html +=
        "<p>Web-пароль используется для входа в Web-интерфейс. "
        "Сервисный пароль требуется для смены Wi-Fi и операций сброса.</p>";

    html +=
        "<form action='/security-save' method='POST'>"
        "<input type='hidden' name='type' value='web'>"
        "<label>Новый пароль администратора</label>"
        "<input type='password' name='newPassword' minlength='4' required>"
        "<label>Повторите пароль администратора</label>"
        "<input type='password' name='confirmPassword' minlength='4' required>"
        "<button type='submit'>Изменить пароль администратора</button>"
        "</form>";

    html +=
        "<form action='/security-save' method='POST' class='security-service-form'>"
        "<input type='hidden' name='type' value='service'>"
        "<label>Текущий сервисный пароль</label>"
        "<input type='password' name='currentPassword' required>"
        "<label>Новый сервисный пароль</label>"
        "<input type='password' name='newPassword' minlength='4' required>"
        "<label>Повторите сервисный пароль</label>"
        "<input type='password' name='confirmPassword' minlength='4' required>"
        "<button type='submit'>Изменить сервисный пароль</button>"
        "</form>";
    htmlFooterStream(html);
    html.finish();
}


void handleCommonConnections()
{
    if (!requireWebAuth()) return;
    const CommonConnectionSettings* settings = commonGetConnectionSettings();
    if (settings == nullptr) {
        server.send(500, "text/plain; charset=UTF-8", "Не удалось прочитать настройки подключений COMMON.");
        return;
    }
    beginHtmlStreamResponse();
    HtmlStreamWriter html(384);
    htmlHeaderStream(html, "Подключения периферии");
    html += "<main><h1 class='network-page-title'>Подключения периферии</h1>";
    html += "<p class='page-intro'>Настройки принадлежат COMMON. Профиль весов APPLICATION должен соответствовать параметрам UART.</p>";
    html += "<form action='/connections-save' method='POST'>";
    html += "<h2 class='network-subheading'>UART весов</h2>";
    html += "<label for='uartBaud'>Скорость передачи (baud)</label>";
    html += "<input id='uartBaud' name='uartBaud' type='number' min='300' max='115200' step='1' required value='";
    html += static_cast<unsigned long>(settings->uartBaud);
    html += "'>";
    html += "<div class='status-info-grid'>";
    html += "<div><label for='uartRxPin'>UART RX — GPIO ESP32-C3</label>";
    html += "<input id='uartRxPin' name='uartRxPin' type='number' min='0' max='21' step='1' required value='";
    html += static_cast<unsigned long>(settings->uartRxPin);
    html += "'></div>";
    html += "<div><label for='uartTxPin'>UART TX — GPIO ESP32-C3</label>";
    html += "<input id='uartTxPin' name='uartTxPin' type='number' min='0' max='21' step='1' required value='";
    html += static_cast<unsigned long>(settings->uartTxPin);
    html += "'></div></div>";
    html += "<p class='page-intro'>Формат UART: 8N1. RX подключается к TX преобразователя, TX — к RX преобразователя. После изменения GPIO или скорости требуется перезапуск контроллера.</p>";
    html += "<h2 class='network-subheading'>Принтер</h2>";
    html += "<label for='printerIp'>IPv4-адрес принтера</label>";
    html += "<input id='printerIp' name='printerIp' type='text' maxlength='15' required value='";
    html += settings->printerAddress.toString();
    html += "'>";
    html += "<label for='printerPort'>TCP-порт</label>";
    html += "<input id='printerPort' name='printerPort' type='number' min='1' max='65535' step='1' required value='";
    html += static_cast<unsigned long>(settings->printerPort);
    html += "'>";
    html += "<div class='form-actions'><button type='submit'>Сохранить настройки</button>";
    html += "<a class='button' href='/maintenance'>Назад</a></div></form></main>";
    htmlFooterStream(html);
    html.finish();
}

void handleCommonConnectionsSave()
{
    if (!requireWebAuth()) return;
    if (!server.hasArg("uartBaud") || !server.hasArg("uartRxPin") || !server.hasArg("uartTxPin") || !server.hasArg("printerIp") || !server.hasArg("printerPort")) {
        server.send(400, "text/plain; charset=UTF-8", "Не заданы все параметры подключения.");
        return;
    }
    const String baudText = server.arg("uartBaud");
    const String rxPinText = server.arg("uartRxPin");
    const String txPinText = server.arg("uartTxPin");
    const String ipText = server.arg("printerIp");
    const String portText = server.arg("printerPort");
    const auto isDigits = [](const String& value) {
        if (value.length() == 0) return false;
        for (size_t i = 0; i < value.length(); ++i)
            if (value[i] < '0' || value[i] > '9') return false;
        return true;
    };
    if (!isDigits(baudText) || baudText.length() > 6 ||
        !isDigits(rxPinText) || rxPinText.length() > 2 ||
        !isDigits(txPinText) || txPinText.length() > 2 ||
        !isDigits(portText) || portText.length() > 5 ||
        ipText.length() == 0 || ipText.length() > 15) {
        server.send(400, "text/plain; charset=UTF-8", "Некорректный формат параметров.");
        return;
    }
    const unsigned long baud = strtoul(baudText.c_str(), nullptr, 10);
    const unsigned long rxPin = strtoul(rxPinText.c_str(), nullptr, 10);
    const unsigned long txPin = strtoul(txPinText.c_str(), nullptr, 10);
    const unsigned long port = strtoul(portText.c_str(), nullptr, 10);
    if (baud < 300 || baud > 115200 || rxPin > 21 || txPin > 21 ||
        rxPin == txPin || port == 0 || port > 65535) {
        server.send(400, "text/plain; charset=UTF-8",
                    "Проверьте скорость UART, GPIO RX/TX (0–21, разные выводы) и TCP-порт.");
        return;
    }
    CommonConnectionSettings updated = {
        static_cast<uint32_t>(baud), static_cast<uint8_t>(rxPin),
        static_cast<uint8_t>(txPin), IPAddress(), static_cast<uint16_t>(port)
    };
    if (!commonParseIPv4(ipText.c_str(), updated.printerAddress)) {
        server.send(400, "text/plain; charset=UTF-8", "Некорректный IPv4-адрес принтера.");
        return;
    }
    if (!commonSaveConnectionSettings(updated, ipText.c_str())) {
        server.send(500, "text/plain; charset=UTF-8", "Не удалось сохранить настройки. Предыдущие настройки сохранены.");
        return;
    }
    server.send(200, "text/html; charset=UTF-8",
        "<!doctype html><html lang='ru'><meta charset='utf-8'><title>Настройки сохранены</title>"
        "<body><h2>Настройки подключений сохранены</h2>"
        "<p>Новые параметры UART RX/TX и скорость будут применены после перезапуска контроллера.</p>"
        "<p><a href='/connections'>Вернуться к подключениям</a></p>"
        "<p><a href='/maintenance'>Перейти к обслуживанию и перезапустить контроллер</a></p></body></html>");
}

void handleMaintenance()
{
    if (!requireWebAuth()) return;

    beginHtmlStreamResponse();
    HtmlStreamWriter html(384);
    htmlHeaderStream(html, "Обслуживание");

    html += "<main class='maintenance-page'>";
    html += "<h1 class='network-page-title'>Обслуживание</h1>";

    html += "<section class='maintenance-section'>";
    html += "<h2>Подключения периферии</h2>";
    html += "<p>Параметры UART весов и сетевого подключения принтера.</p>";
    html += "<a class='button' href='/connections'>Настроить подключения</a>";
    html += "</section>";

    html += "<section class='maintenance-section'>";
    html += "<h2>Перезапуск</h2>";
    html += "<button type='button' data-common-nav='/restart'>Перезапустить</button>";
    html += "</section>";

    html += "<section class='maintenance-section'>";
    html += "<h2>Reset Settings</h2>";
    html += "<p>Сбрасывает настройки COMMON и APPLICATION. Device ID и Serial Number сохраняются.</p>";
    html += "<button type='button' data-service-action='/reset-settings' data-service-message='Сбросить настройки?'>Reset Settings</button>";
    html += "</section>";

    html += "<section class='maintenance-section'>";
    html += "<h2>Factory Reset</h2>";
    html += "<p>Сбрасывает настройки COMMON и APPLICATION. Пользовательские данные APPLICATION будут удаляться APPLICATION-модулем.</p>";
    html += "<button type='button' data-service-action='/factory-reset' data-service-message='Выполнить Factory Reset?'>Factory Reset</button>";
    html += "</section>";

    html += "</main>";

    html += "<div id='serviceActionModal' class='service-modal-overlay'>";
    html += "<div class='service-modal-panel'>";
    html += "<h2>Требуется сервисный пароль</h2>";
    html += "<p id='serviceActionText'>Для выполнения операции требуется сервисный пароль.</p>";
    html += "<form id='serviceActionForm' method='POST'>";
    html += "<label>Сервисный пароль</label>";
    html += "<input type='password' name='servicePassword' id='serviceActionPassword' autocomplete='current-password' required>";
    html += "<div class='service-modal-actions'>";
    html += "<button type='submit'>Подтвердить</button>";
    html += "<button type='button' data-close-modal='serviceActionModal'>Отмена</button>";
    html += "</div></form></div></div>";

    htmlFooterStream(html);
    html.finish();
}




// ============================================================
// COMMON — OTA UPDATE PAGE
// ============================================================

void handleOTA()
{
    if (!requireWebAuth()) return;

    beginHtmlStreamResponse();
    HtmlStreamWriter html(384);

    htmlHeaderStream(
        html,
        "Обновление прошивки"
    );

    html +=
        "<h1>Обновление прошивки</h1>";

    html +=
        "<div class='info'>";

    html +=
        "<b>Текущая версия:</b> ";

    html +=
        FIRMWARE_VERSION;

    html +=
        "<br>";

    html +=
        "<b>IP:</b> ";

    if (WiFi.status() == WL_CONNECTED)
    {
        html +=
            WiFi.localIP();
    }
    else
    {
        html +=
            "нет подключения";
    }

    html +=
        "</div>";

    html +=
        "<div class='info'>"
        "Здесь загружается бинарный файл прошивки "
        "(.bin), созданный Arduino IDE. "
        "Не отключайте питание во время обновления."
        "</div>";

    html +=
        "<form id='otaForm' "
        "method='POST' "
        "action='/ota-upload' "
        "enctype='multipart/form-data'>";

    html +=
        "<input type='file' id='otaFile' "
        "name='firmware' accept='.bin' required>";

    html +=
        "<br><br>";

    html +=
        "<button type='submit' id='otaButton'>"
        "Обновить прошивку"
        "</button>";

    html +=
        "</form>";

    html +=
        "<div id='otaStatus' class='info ota-status'>"
        "Подготовка..."
        "</div>";

    html +=
        "<progress id='otaProgress' class='ota-progress' value='0' max='100'>"
        "</progress>";

    ;

    htmlFooterStream(html);
    html.finish();
}


// ============================================================
// COMMON — OTA UPLOAD HANDLER
// ============================================================

void handleOTAUploadData()
{
    HTTPUpload& upload = server.upload();

    if (upload.status == UPLOAD_FILE_START)
    {
        if (!requireWebAuth())
        {
            otaUploadError = true;
            otaErrorMessage = "Требуется авторизация Web.";
            return;
        }

        otaUploadStarted = false;
        otaUploadSuccess = false;
        otaUploadError = false;
        otaRestartPending = false;
        otaRestartAt = 0;
        otaErrorMessage = "";

        Serial.println();
        Serial.println("========================================");
        Serial.println("OTA UPDATE START");
        Serial.println("========================================");
        Serial.print("File: ");
        Serial.println(upload.filename);

        const size_t filenameLength = upload.filename.length();
        bool isBinFile = filenameLength >= 4;

        if (isBinFile)
        {
            const char* filename = upload.filename.c_str();
            const size_t extensionStart = filenameLength - 4;
            isBinFile =
                filename[extensionStart] == '.' &&
                (filename[extensionStart + 1] | 0x20) == 'b' &&
                (filename[extensionStart + 2] | 0x20) == 'i' &&
                (filename[extensionStart + 3] | 0x20) == 'n';
        }

        if (!isBinFile)
        {
            otaUploadError = true;
            otaErrorMessage =
                "Неверный файл. Требуется файл .bin.";

            Serial.println(otaErrorMessage);
            return;
        }

        size_t updateSize = UPDATE_SIZE_UNKNOWN;

        if (server.hasArg("size"))
        {
            updateSize =
                (size_t)server.arg("size").toInt();
        }

        Serial.print("Update size: ");
        Serial.println((unsigned long)updateSize);

        if (!Update.begin(updateSize, U_FLASH))
        {
            otaUploadError = true;
            otaErrorMessage = "Не удалось начать OTA: ";
            otaErrorMessage += Update.errorString();

            Serial.println(otaErrorMessage);
            Update.printError(Serial);
            return;
        }

        otaUploadStarted = true;
    }
    else if (upload.status == UPLOAD_FILE_WRITE)
    {
        if (!otaUploadStarted || otaUploadError)
        {
            return;
        }

        size_t written =
            Update.write(
                upload.buf,
                upload.currentSize
            );

        if (written != upload.currentSize)
        {
            otaUploadError = true;
            otaErrorMessage = "Ошибка записи OTA: ";
            otaErrorMessage += Update.errorString();

            Serial.println(otaErrorMessage);
            Update.printError(Serial);
        }
    }
    else if (upload.status == UPLOAD_FILE_ABORTED)
    {
        otaUploadError = true;
        otaErrorMessage =
            "Загрузка OTA прервана.";

        Serial.println(otaErrorMessage);

        if (otaUploadStarted)
        {
            Update.end(false);
        }
    }
    else if (upload.status == UPLOAD_FILE_END)
    {
        if (!otaUploadStarted || otaUploadError)
        {
            return;
        }

        if (Update.end(true))
        {
            otaUploadSuccess = true;

            Serial.print("OTA update successful. Bytes: ");
            Serial.println((unsigned long)upload.totalSize);
            Serial.println("Controller will restart.");
        }
        else
        {
            otaUploadError = true;
            otaErrorMessage = "OTA verification/finalization failed: ";
            otaErrorMessage += Update.errorString();

            Serial.println(otaErrorMessage);
            Update.printError(Serial);
        }
    }
}


void handleOTAUpload()
{
    if (!requireWebAuth()) return;

    server.sendHeader(
        "Connection",
        "close"
    );

    if (otaUploadSuccess && !otaUploadError)
    {
        beginHtmlStreamResponse();

        HtmlStreamWriter html;
        html += "<h2>OTA обновление успешно завершено.</h2>";
        html += "<p>Контроллер перезапускается.</p>";
        html.finish();

        // Перезапуск выполняется после завершения текущего HTTP-обработчика.
        // Это позволяет браузеру получить ответ OTA до перезагрузки ESP32.
        otaRestartPending = true;
        otaRestartAt = millis() + 1000;
        return;
    }

    beginHtmlStreamResponse(500);

    HtmlStreamWriter html;
    html += "<h2>Ошибка OTA</h2><p>";
    if (otaErrorMessage.length() > 0)
        html.writeEscaped(otaErrorMessage);
    else
        html += "OTA обновление не выполнено.";
    html += "</p><p><a href='/ota'>Вернуться к обновлению</a></p>";
    html.finish();
}


// ============================================================
// COMMON — RESET SETTINGS
// ============================================================

void handleResetSettings()
{
    if (!requireServiceAuth()) return;
    if (!resetCommonConfig())
    {
        server.send(500, "text/plain; charset=UTF-8",
                    "Reset Settings не завершён: не удалось очистить или сохранить COMMON NVS. Перезапуск отменён.");
        return;
    }

    if (!appResetConfig())
    {
        server.send(500, "text/plain; charset=UTF-8",
                    "COMMON settings were reset, but APPLICATION storage could not be cleared. Restart cancelled.");
        return;
    }

    beginHtmlStreamResponse();
    HtmlStreamWriter html;
    htmlHeaderStream(html, "Reset Settings");
    html += "<h1>Настройки сброшены</h1>";
    html += "<p>Контроллер будет перезапущен и перейдет в режим первоначальной настройки.</p>";
    html += "<p>После перезапуска подключитесь к Wi-Fi сети контроллера и откройте:</p>";
    html += "<p><a href='http://192.168.4.1/'>http://192.168.4.1/</a></p>";
    html += "<p>Страница текущего подключения после сброса недоступна, поскольку сетевые настройки удаляются.</p>";
    htmlFooterStream(html);
        html.finish();

    configResetRestartPending = true;
    configResetRestartAt = millis() + 1000;
}

// COMMON — FACTORY RESET
// ============================================================

void handleFactoryReset()
{
    if (!requireServiceAuth()) return;

    String savedDeviceId = deviceId;
    String savedSerial = serialNumber;

    // Remove saved Wi-Fi profiles first. Do not continue with the factory
    // reset if the profile namespace could not be cleared.
    if (!clearWiFiProfiles())
    {
        server.send(500, "text/plain; charset=UTF-8",
                    "Factory Reset не выполнен: не удалось очистить сохранённые Wi-Fi профили. Остальные настройки не сброшены.");
        return;
    }

    if (!appNVS.begin(APP_NVS_NAME, false))
    {
        server.send(500, "text/plain; charset=UTF-8",
                    "Factory Reset частично выполнен: Wi-Fi профили очищены, но не удалось открыть NVS приложения. COMMON и приложение не сброшены.");
        return;
    }

    bool appCleared = appNVS.clear();
    appNVS.end();
    if (!appCleared)
    {
        server.send(500, "text/plain; charset=UTF-8",
                    "Factory Reset частично выполнен: Wi-Fi профили очищены, но не удалось очистить NVS приложения. COMMON и приложение не сброшены.");
        return;
    }

    if (!appFactoryReset())
    {
        server.send(500, "text/plain; charset=UTF-8",
                    "APPLICATION reset failed after its NVS namespace was cleared. COMMON reset was not continued.");
        return;
    }

    if (!resetCommonConfig())
    {
        server.send(500, "text/plain; charset=UTF-8",
                    "Factory Reset выполнен частично: Wi-Fi профили и NVS приложения очищены, но COMMON NVS не удалось полностью сбросить и сохранить. Перезапуск отменён.");
        return;
    }

    deviceId = savedDeviceId;
    serialNumber = savedSerial;

    beginHtmlStreamResponse();
    HtmlStreamWriter html;
    htmlHeaderStream(html, "Factory Reset");
    html += "<h1>Factory Reset выполнен</h1>";
    html += "<p>Контроллер будет перезапущен и перейдет в режим первоначальной настройки.</p>";
    html += "<p>После перезапуска подключитесь к Wi-Fi сети контроллера и откройте:</p>";
    html += "<p><a href='http://192.168.4.1/'>http://192.168.4.1/</a></p>";
    html += "<p>Страница текущего подключения после сброса недоступна, поскольку сетевые настройки удаляются.</p>";
    htmlFooterStream(html);
        html.finish();

    configResetRestartPending = true;
    configResetRestartAt = millis() + 1000;
}

// COMMON — RESTART
// ============================================================

void handleRestart()
{
    if (!requireWebAuth()) return;

    beginHtmlStreamResponse();
    HtmlStreamWriter html;
    htmlHeaderStream(html, "Restart");
    html += "<h1>Перезапуск</h1>";
    html += "<p>Контроллер перезапускается.</p>";
    html += "<p>Страница автоматически обновится после восстановления контроллера.</p>";
    html += "<div id='commonRestartPage'></div>";
    htmlFooterStream(html);
        html.finish();

    delay(500);
    ESP.restart();
}

// COMMON — WIFI EVENTS AND WEB SERVER RECOVERY
// ============================================================

void commonWiFiEventHandler(WiFiEvent_t event, WiFiEventInfo_t info)
{
    // Event context only records state. Wi-Fi and WebServer APIs run in loop().
    if (event == ARDUINO_EVENT_WIFI_STA_GOT_IP)
    {
        if (commonWifiDisconnectedAfterIP)
        {
            commonWifiRecoveryPending = true;
            commonWifiDisconnectedAfterIP = false;
        }
        commonWifiHadIP = true;
    }
    else if (event == ARDUINO_EVENT_WIFI_STA_DISCONNECTED && commonWifiHadIP)
    {
        commonWifiDisconnectedAfterIP = true;
        commonWifiLastDisconnectReason = info.wifi_sta_disconnected.reason;
        commonWifiHadIP = false;
    }
}

void commonFinishWiFiRecovery()
{
    const bool wasRecoveryAP = currentMode == "RECOVERY";

    if (wasRecoveryAP)
    {
        WiFi.softAPdisconnect(true);
        WiFi.mode(WIFI_STA);
        currentMode = "NORMAL";
    }

    commonWifiRecoveryState = CommonWiFiRecoveryState::IDLE;
    commonWifiRecoveryProfileIndex = 0;
    commonWifiHadIP = true;
    commonWifiDisconnectedAfterIP = false;
    commonWifiRecoveryPending = false;

    Serial.println("COMMON WIFI RECOVERY: station connection restored.");
    Serial.print("IP address: ");
    Serial.println(WiFi.localIP());
    Serial.print("RSSI: ");
    Serial.print(WiFi.RSSI());
    Serial.println(" dBm");

    if (commonWebServerStarted)
    {
        server.close();
        delay(20);
        server.begin();
        commonWebRecoveryCount++;
        Serial.print("COMMON WIFI RECOVERY: HTTP listener restarted, count=");
        Serial.println(commonWebRecoveryCount);
    }
}

void commonStartWiFiRecoveryAttempt()
{
    const uint8_t profileCount = savedWiFiProfileCount;
    const bool useLegacyConfig = profileCount == 0;

    if (useLegacyConfig && wifiSsid.length() == 0)
    {
        if (currentMode != "RECOVERY")
            startRecoveryAP();
        else
        {
            commonWifiRecoveryState = CommonWiFiRecoveryState::RECOVERY_WAIT;
            commonWifiRecoveryNextAttemptAt = millis() + COMMON_WIFI_RECOVERY_RETRY_INTERVAL_MS;
        }
        return;
    }

    if (!useLegacyConfig && commonWifiRecoveryProfileIndex >= profileCount)
    {
        if (currentMode != "RECOVERY")
            startRecoveryAP();
        else
        {
            commonWifiRecoveryState = CommonWiFiRecoveryState::RECOVERY_WAIT;
            commonWifiRecoveryProfileIndex = 0;
            commonWifiRecoveryNextAttemptAt = millis() + COMMON_WIFI_RECOVERY_RETRY_INTERVAL_MS;
        }
        return;
    }

    if (!useLegacyConfig)
    {
        const SavedWiFiProfile& profile = savedWiFiProfiles[commonWifiRecoveryProfileIndex];
        ++commonWifiRecoveryProfileIndex;

        if (profile.ssid.length() == 0)
        {
            commonWifiRecoveryState = CommonWiFiRecoveryState::WAITING;
            commonWifiRecoveryNextAttemptAt = millis() + COMMON_WIFI_PROFILE_RETRY_DELAY_MS;
            return;
        }

        wifiSsid = profile.ssid;
        wifiPassword = profile.password;
        dhcp = profile.dhcp;
        staticIp = profile.ip;
        subnetMask = profile.subnet;
        gateway = profile.gateway;
        dns = profile.dns;
    }
    else
    {
        // The legacy single-profile configuration remains a supported fallback.
        commonWifiRecoveryProfileIndex = 1;
    }

    const bool keepRecoveryAP = currentMode == "RECOVERY";
    WiFi.mode(keepRecoveryAP ? WIFI_AP_STA : WIFI_STA);
    WiFi.disconnect(false, false);

    bool configAccepted = false;
    if (dhcp)
    {
        configAccepted = WiFi.config(INADDR_NONE, INADDR_NONE, INADDR_NONE);
    }
    else
    {
        IPAddress ip, mask, gw, dnsAddress;
        if (ip.fromString(staticIp) && mask.fromString(subnetMask)
            && gw.fromString(gateway) && dnsAddress.fromString(dns))
        {
            configAccepted = WiFi.config(ip, gw, mask, dnsAddress);
        }
    }

    if (!configAccepted)
    {
        commonWifiRecoveryState = CommonWiFiRecoveryState::WAITING;
        commonWifiRecoveryNextAttemptAt = millis() + COMMON_WIFI_PROFILE_RETRY_DELAY_MS;
        return;
    }

    Serial.print("COMMON WIFI RECOVERY: trying saved profile ");
    Serial.print(useLegacyConfig ? 1 : commonWifiRecoveryProfileIndex);
    Serial.print("/");
    Serial.print(useLegacyConfig ? 1 : profileCount);
    Serial.print(": ");
    Serial.println(wifiSsid);

    WiFi.begin(wifiSsid.c_str(), wifiPassword.c_str());
    commonWifiRecoveryStartedAt = millis();
    commonWifiRecoveryState = CommonWiFiRecoveryState::CONNECTING;
}

void commonProcessWiFiRecovery()
{
    const uint32_t now = millis();

    // A successful connection is checked only while a recovery attempt is active.
    if (commonWifiRecoveryState == CommonWiFiRecoveryState::CONNECTING
        && WiFi.status() == WL_CONNECTED
        && WiFi.localIP() != IPAddress(0, 0, 0, 0))
    {
        commonFinishWiFiRecovery();
        return;
    }

    if (commonWifiRecoveryPending)
    {
        commonWifiRecoveryPending = false;
        if (WiFi.status() == WL_CONNECTED)
        {
            // A normal station auto-reconnect may complete without our own attempt.
            if (commonWifiRecoveryState == CommonWiFiRecoveryState::IDLE)
            {
                Serial.println("COMMON WIFI RECOVERY: station reconnected automatically.");
                if (commonWebServerStarted)
                {
                    server.close();
                    delay(20);
                    server.begin();
                }
            }
            commonWifiHadIP = true;
            commonWifiDisconnectedAfterIP = false;
            commonWifiRecoveryState = CommonWiFiRecoveryState::IDLE;
            return;
        }
    }

    if (commonWifiDisconnectedAfterIP)
    {
        commonWifiDisconnectedAfterIP = false;
        if (commonWifiRecoveryState == CommonWiFiRecoveryState::IDLE)
        {
            Serial.print("COMMON WIFI: station disconnected; reason=");
            Serial.println((unsigned int)commonWifiLastDisconnectReason);
            commonWifiRecoveryState = CommonWiFiRecoveryState::WAITING;
            commonWifiRecoveryProfileIndex = 0;
            commonWifiRecoveryNextAttemptAt = now + COMMON_WIFI_RECONNECT_DELAY_MS;
        }
    }

    if (commonWifiRecoveryState == CommonWiFiRecoveryState::CONNECTING)
    {
        if ((uint32_t)(now - commonWifiRecoveryStartedAt) >= COMMON_WIFI_PROFILE_TIMEOUT_MS)
        {
            WiFi.disconnect(false, false);
            commonWifiRecoveryState = CommonWiFiRecoveryState::WAITING;
            commonWifiRecoveryNextAttemptAt = now + COMMON_WIFI_PROFILE_RETRY_DELAY_MS;
        }
        return;
    }

    if ((commonWifiRecoveryState == CommonWiFiRecoveryState::WAITING
        || commonWifiRecoveryState == CommonWiFiRecoveryState::RECOVERY_WAIT)
        && (int32_t)(now - commonWifiRecoveryNextAttemptAt) >= 0)
    {
        if (commonWifiRecoveryState == CommonWiFiRecoveryState::RECOVERY_WAIT)
            commonWifiRecoveryProfileIndex = 0;
        commonStartWiFiRecoveryAttempt();
    }
}


// ============================================================
// COMMON — START WEB SERVER
// ============================================================

void registerWebServerRoutes()
{
    if (commonWebRoutesRegistered)
    {
        return;
    }

    const char* headerKeys[] = {"Cookie"};
    server.collectHeaders(headerKeys, 1);

    server.on(
        "/login",
        HTTP_ANY,
        handleLogin
    );

    server.on(
        "/common.css",
        HTTP_GET,
        handleCommonCss
    );

    server.on(
        "/common-ui.js",
        HTTP_GET,
        handleCommonUiScript
    );

    server.on(
        "/common/heap",
        HTTP_GET,
        handleCommonHeap
    );

    server.on(
        "/",
        HTTP_GET,
        handleRoot
    );

    server.on(
        "/language-save",
        HTTP_POST,
        handleLanguageSave
    );

    server.on(
        "/status",
        HTTP_GET,
        handleCommonStatus
    );

    server.on(
        "/network",
        HTTP_GET,
        handleNetwork
    );

    server.on("/profiles", HTTP_GET, handleWiFiProfilesPage);
    server.on("/profile-edit-page", HTTP_GET, handleWiFiProfileEditPage);
    server.on("/profile-update", HTTP_POST, handleWiFiProfileUpdate);
    server.on("/network-select-profile", HTTP_GET, handleWiFiProfileSelectPage);
    server.on("/network-connect-profile", HTTP_POST, handleWiFiProfileConnect);
    server.on("/network-new", HTTP_GET, handleNetworkNew);

    server.on(
        "/network-scan",
        HTTP_GET,
        handleNetworkScan
    );

    server.on(
        "/network-save",
        HTTP_POST,
        handleNetworkSave
    );

    server.on("/network-save-cancel", HTTP_GET, handleNetworkSaveCancel);

    server.on("/profile-edit", HTTP_POST, handleWiFiProfileEdit);
    server.on("/profile-delete", HTTP_POST, handleWiFiProfileDelete);

    server.on(
        "/device",
        HTTP_GET,
        handleDevice
    );

    server.on(
        "/device-save",
        HTTP_POST,
        handleDeviceSave
    );

    server.on(
        "/application",
        HTTP_GET,
        handleApplication
    );

    server.on("/products", HTTP_GET, handleApplicationProducts);
    server.on("/scale-profiles", HTTP_GET, handleScaleProfiles);
    server.on("/templates", HTTP_GET, handleApplicationTemplates);
    server.on("/application/settings", HTTP_GET, handleApplicationSettings);
    server.on("/templates/builder", HTTP_GET, handleTemplateBuilder);

    server.on(
        "/application/action",
        HTTP_POST,
        handleApplicationWebAction
    );

    server.on(
        "/application/action-status",
        HTTP_GET,
        handleApplicationWebActionStatus
    );

    server.on(
        "/application/weight-status",
        HTTP_GET,
        handleApplicationWeightStatus
    );

    server.on(
        "/application/catalog-item",
        HTTP_GET,
        handleApplicationCatalogItem
    );

    server.on("/application/preview", HTTP_GET, handleApplicationPreview);

    server.on(
        "/application/products-upload",
        HTTP_POST,
        handleApplicationFileUpload,
        handleApplicationProductsUploadData
    );

    server.on(
        "/application/templates-upload",
        HTTP_POST,
        handleApplicationFileUpload,
        handleApplicationTemplatesUploadData
    );

    server.on("/connections", HTTP_GET, handleCommonConnections);
    server.on("/connections-save", HTTP_POST, handleCommonConnectionsSave);

    server.on("/security", HTTP_GET, handleSecurity);
    server.on("/maintenance", HTTP_GET, handleMaintenance);

    server.on(
        "/security-save",
        HTTP_POST,
        handleSecuritySave
    );

    server.on(
        "/ota",
        HTTP_GET,
        handleOTA
    );

    server.on(
        "/ota-upload",
        HTTP_POST,
        handleOTAUpload,
        handleOTAUploadData
    );

    server.on(
        "/reset-settings",
        HTTP_POST,
        handleResetSettings
    );

    server.on(
        "/factory-reset",
        HTTP_POST,
        handleFactoryReset
    );

    server.on(
        "/restart",
        HTTP_GET,
        handleRestart
    );

    server.onNotFound(
        []()
        {
            server.send(
                404,
                "text/plain; charset=UTF-8",
                "404 - Not Found"
            );
        }
    );

    commonWebRoutesRegistered = true;

    Serial.println("Web Server routes registered.");
}

void startWebServer()
{
    if (commonWebServerStarted)
    {
        return;
    }

    if (!commonWebRoutesRegistered)
    {
        registerWebServerRoutes();
    }

    // WebServer is started only after COMMON networking and APPLICATION
    // initialization have completed. Routes are registered exactly once.
    server.begin();
    commonWebServerStarted = true;

    Serial.println("Web Server started.");
}


// ============================================================
// COMMON — API FOR APPLICATION
// ============================================================

const String& commonGetDeviceId()
{
    return deviceId;
}


const String& commonGetSerialNumber()
{
    return serialNumber;
}


const String& commonGetDeviceName()
{
    return deviceName;
}


const String& commonGetLanguage()
{
    return uiLanguage;
}


bool commonWiFiConnected()
{
    return (
        WiFi.status() ==
        WL_CONNECTED
    );
}


IPAddress commonGetIPAddress()
{
    if (
        WiFi.status() ==
        WL_CONNECTED
    )
    {
        return WiFi.localIP();
    }

    if (
        currentMode == "SETUP" ||
        currentMode == "RECOVERY"
    )
    {
        return WiFi.softAPIP();
    }

    return IPAddress(
        0,
        0,
        0,
        0
    );
}


// Selected APPLICATION implementation. CI stages either the CT stub
// or one concrete application binding at this include point.
#include "ct_application_binding.h"

void commonPublishApplicationWeightSnapshot(float weightKg, bool hasWeight, bool stable, bool uartReady)
{
    portENTER_CRITICAL(&applicationWeightSnapshotMux);
    applicationWeightSnapshot = {weightKg, hasWeight, stable, uartReady};
    portEXIT_CRITICAL(&applicationWeightSnapshotMux);
}

bool commonReadApplicationWeightSnapshot(CommonApplicationWeightSnapshot& snapshot)
{
    portENTER_CRITICAL(&applicationWeightSnapshotMux);
    snapshot = applicationWeightSnapshot;
    portEXIT_CRITICAL(&applicationWeightSnapshotMux);
    return true;
}

// Read-only snapshot endpoint. It does not enter the APPLICATION command
// mailbox and therefore cannot delay print or catalog operations.
void handleApplicationWeightStatus()
{
    if (!requireWebAuth()) return;
    server.sendHeader("Cache-Control", "no-store");
    char response[112];
    CommonApplicationWeightSnapshot snapshot = {};
    commonReadApplicationWeightSnapshot(snapshot);
    snprintf(response, sizeof(response),
        "{\"ok\":true,\"uart\":%s,\"valid\":%s,\"stable\":%s,\"weight\":%.4f}",
        snapshot.uartReady ? "true" : "false",
        snapshot.hasWeight ? "true" : "false",
        snapshot.stable ? "true" : "false",
        static_cast<double>(snapshot.weightKg));
    server.send(200, "application/json; charset=UTF-8", response);
}


// COMMON-owned asynchronous Wi-Fi provisioning and scan manager.
#include "ct_wifi_provisioning_manager.h"

#ifndef CT_ENABLE_BLE
#define CT_ENABLE_BLE 0
#endif

#if CT_ENABLE_BLE
#include "ct_ble_provisioning_server.h"
#endif
void setup()
{
    Serial.begin(
        115200
    );

    delay(500);

    // Register Wi-Fi event monitoring before attempting any saved profile.
    WiFi.onEvent(commonWiFiEventHandler);

    Serial.println();
    Serial.println();

    Serial.println(
        "========================================"
    );

    Serial.println(
        "ESP32 CONTROLLER PLATFORM"
    );

    Serial.print(
        "COMMON v"
    );

    Serial.println(
        FIRMWARE_VERSION
    );

    Serial.println(
        "========================================"
    );

    // --------------------------------------------------------
    // Load COMMON configuration
    // --------------------------------------------------------

    loadCommonConfig();
    loadWiFiProfiles();

    // --------------------------------------------------------
    // Create Device ID
    // --------------------------------------------------------

    createDeviceIdIfNeeded();

    webSessionToken = makeAuthToken();

    Serial.println("Web session token initialized.");

    // --------------------------------------------------------
    // Show configuration
    // --------------------------------------------------------

    Serial.println();
    Serial.println(
        "COMMON CONFIGURATION"
    );

    Serial.println(
        "----------------------------------------"
    );

    Serial.print(
        "Device ID: "
    );

    Serial.println(
        deviceId
    );

    Serial.print(
        "Serial Number: "
    );

    if (
        serialNumber.length() > 0
    )
    {
        Serial.println(
            serialNumber
        );
    }
    else
    {
        Serial.println(
            "(not set)"
        );
    }

    Serial.print(
        "Device Name: "
    );

    Serial.println(
        deviceName
    );

    Serial.print(
        "Controller Type: "
    );

    Serial.println(
        controllerType
    );

    Serial.print(
        "Configured: "
    );

    Serial.println(
        commonConfigured
        ? "YES"
        : "NO"
    );

    // --------------------------------------------------------
    // APPLICATION configuration
    // --------------------------------------------------------

    appLoadConfig();

    // --------------------------------------------------------
    // Network
    // --------------------------------------------------------

    bool wifiConnected =
        false;

    if (
        commonConfigured || savedWiFiProfileCount > 0
    )
    {
        wifiConnected =
            connectToSavedWiFiProfiles();

        if (!wifiConnected)
        {
            startRecoveryAP();
        }
    }
    else
    {
        startSetupAP();
    }

        // --------------------------------------------------------
    // Register Web Server routes once. Actual server start is deferred
    // until APPLICATION and COMMON transport initialization are complete.
    // --------------------------------------------------------

    registerWebServerRoutes();

    // COMMON network initialization is complete.
    commonLifecycleState = CommonLifecycleState::NETWORK_READY;
    startWebServer();
    commonLifecycleState = CommonLifecycleState::WEB_READY;

    // APPLICATION starts only after the COMMON web server is available.
    // Its callbacks now run in a separate FreeRTOS task.
    applicationRuntimeStart();

#if CT_ENABLE_BLE
    // BLE GATT is a COMMON provisioning transport, available only in Setup/Recovery.
    commonBleProvisioningSetup();
#endif

    Serial.println();
    Serial.println(
        "========================================"
    );

    Serial.println(
        "COMMON initialization complete."
    );

    Serial.println(
        "========================================"
    );
}


// ============================================================
// LOOP
// ============================================================

void loop()
{
    // COMMON

    commonProcessWiFiRecovery();
    commonWiFiProvisioningLoop();
#if CT_ENABLE_BLE
    commonBleProvisioningLoop();
#endif
    commonProcessApplicationLifecycleReports();
    commonMonitorApplicationTaskExit();
    commonMonitorApplicationHeartbeat();

#if CT_RUNTIME_TEST_CONSOLE
    commonProcessApplicationRuntimeTestConsole();
#endif

    if (commonWebServerStarted)
    {
        server.handleClient();
    }

    if (otaRestartPending && (long)(millis() - otaRestartAt) >= 0)
    {
        otaRestartPending = false;
        ESP.restart();
    }

    if (configResetRestartPending && (long)(millis() - configResetRestartAt) >= 0)
    {
        configResetRestartPending = false;
        ESP.restart();
    }

    if (networkRestartPending && (long)(millis() - networkRestartAt) >= 0)
    {
        networkRestartPending = false;
        Serial.println("Restarting controller after network configuration change...");
        ESP.restart();
    }

    // Keep the COMMON loop responsive; APPLICATION yields in its own task.
    delay(1);
}
