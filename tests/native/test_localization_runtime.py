#!/usr/bin/env python3
"""Exercise production CT localization functions and generated browser API.

C++ function bodies are extracted verbatim from the firmware translation unit
and compiled against catalog resources generated in a temporary directory.
No production code is copied or linked into firmware by this test.
"""
from __future__ import annotations

import ast
import json
import re
import shutil
import subprocess
import tempfile
from pathlib import Path

ROOT = Path(__file__).resolve().parents[2]
SKETCH = ROOT / "projects/ct_transition_v0_1"
INO = SKETCH / "ct_transition_v0_1.ino"
TOOL = ROOT / "tools/localization/build_catalogs.py"
PUBLIC_HEADER = SKETCH / "ct_localization.h"


def generate_resources(output_dir: Path) -> Path:
    generated_header = output_dir / "ct_localization_generated.h"
    generated_js = output_dir / "ct_localization_generated.js"
    subprocess.run(
        ["python3", str(TOOL), "--catalog", str(ROOT / "localization/ct.json"),
         "--locales", "en,uk,ru", "--output-cpp", str(generated_header),
         "--output-js", str(generated_js)],
        check=True,
    )
    return generated_header


def generate_header_text() -> str:
    with tempfile.TemporaryDirectory(prefix="ct-localization-browser-") as temp:
        return generate_resources(Path(temp)).read_text(encoding="utf-8")


def run_cpp_runtime_test() -> None:
    ino = INO.read_text(encoding="utf-8")
    start_marker = "const char* commonLocalizationCurrentLocale()"
    end_marker = "// Current operating mode"
    start = ino.find(start_marker)
    end = ino.find(end_marker, start + len(start_marker))
    if start < 0 or end < 0:
        raise SystemExit("Could not locate production localization runtime function block")
    production_functions = ino[start:end]

    if not PUBLIC_HEADER.is_file():
        raise SystemExit("Public localization API header is missing")

    harness = r"""
#define PROGMEM
#define pgm_read_ptr(address) (*(address))
#include <cassert>
#include <cstddef>
#include <cstring>
#include <string>
#include "ct_localization.h"
#include "ct_localization_generated.h"

using String = std::string;
String uiLanguage = "en";

__PRODUCTION_LOCALIZATION_FUNCTIONS__

extern bool applicationApiProbe();

int main() {
    assert(commonLocalizationCurrentLocale() != nullptr);
    const char* initialLocale = commonLocalizationCurrentLocale();
    assert(std::strcmp(initialLocale, "en") == 0);
    assert(initialLocale == commonLocalizationLanguageAt(0));

    assert(commonLocalizationHasLocale("en"));
    assert(commonLocalizationHasLocale("uk"));
    assert(commonLocalizationHasLocale("ru"));
    assert(!commonLocalizationHasLocale("de"));
    assert(!commonLocalizationHasLocale(nullptr));

    assert(commonLocalizationLocaleIndex("en") == 0);
    assert(commonLocalizationLocaleIndex("uk") == 1);
    assert(commonLocalizationLocaleIndex("ru") == 2);
    assert(commonLocalizationLocaleIndex("de") == 0);
    assert(commonLocalizationLocaleIndex(nullptr) == 0);

    assert(std::strcmp(commonLocalizationLanguageAt(0), "en") == 0);
    assert(std::strcmp(commonLocalizationLanguageAt(1), "uk") == 0);
    assert(std::strcmp(commonLocalizationLanguageAt(2), "ru") == 0);
    assert(commonLocalizationLanguageAt(CT_LOCALIZATION_LANGUAGE_COUNT) == nullptr);

    // Exercise binary search against every generated key in every locale.
    for (size_t i = 0; i < CT_LOCALIZATION_COUNT; ++i) {
        const CtLocalizationRecord* record = &CT_LOCALIZATION_RECORDS[i];
        const char* key = reinterpret_cast<const char*>(pgm_read_ptr(&record->key));
        assert(key != nullptr);
        for (size_t language = 0; language < CT_LOCALIZATION_LANGUAGE_COUNT; ++language) {
            const char* locale = commonLocalizationLanguageAt(language);
            const char* expected = reinterpret_cast<const char*>(
                pgm_read_ptr(&record->values[language]));
            const char* actual = commonLocalizationTranslate(key, locale);
            assert(actual != nullptr);
            assert(std::strcmp(actual, expected) == 0);
        }
    }

    assert(std::strcmp(commonLocalizationTranslate(nullptr, "uk"), "") == 0);
    assert(std::strcmp(commonLocalizationTranslate("ct.missing.key", "uk"),
                       "ct.missing.key") == 0);
    assert(std::strcmp(commonLocalizationTranslate("ct.navigation.language", "de"),
                       "Language") == 0);
    assert(std::strcmp(commonLocalizationTranslate("ct.navigation.language", nullptr),
                       "Language") == 0);

    uiLanguage = "uk";
    assert(std::strcmp(commonLocalizationCurrentLocale(), "uk") == 0);
    assert(std::strcmp(initialLocale, "en") == 0);
    assert(std::strcmp(commonLocalizationTranslate("ct.navigation.language"), "Мова") == 0);

    // Separate translation unit models an APPLICATION consumer of the public API.
    assert(applicationApiProbe());
    return 0;
}
"""
    consumer = r"""
#include <cstring>
#include "ct_localization.h"

bool applicationApiProbe() {
    return commonLocalizationHasLocale("uk") &&
           commonLocalizationLocaleIndex("uk") == 1 &&
           std::strcmp(commonLocalizationCurrentLocale(), "uk") == 0 &&
           std::strcmp(commonLocalizationLanguageAt(1), "uk") == 0 &&
           std::strcmp(commonLocalizationTranslate("ct.navigation.language"), "Мова") == 0 &&
           std::strcmp(commonLocalizationTranslate("ct.navigation.language", "uk"), "Мова") == 0;
}
"""

    with tempfile.TemporaryDirectory(prefix="ct-localization-runtime-") as temp:
        temp_path = Path(temp)
        generate_resources(temp_path)
        (temp_path / "pgmspace.h").write_text(
            "#pragma once\n#ifndef PROGMEM\n#define PROGMEM\n#endif\n#ifndef pgm_read_ptr\n#define pgm_read_ptr(address) (*(address))\n#endif\n",
            encoding="utf-8",
        )
        (temp_path / "runtime_test.cpp").write_text(
            harness.replace("__PRODUCTION_LOCALIZATION_FUNCTIONS__", production_functions),
            encoding="utf-8",
        )
        (temp_path / "application_consumer.cpp").write_text(consumer, encoding="utf-8")
        binary = temp_path / "runtime_test"
        subprocess.run(
            [
                "g++", "-std=c++11", "-Wall", "-Wextra", "-Werror",
                f"-I{temp_path}", f"-I{SKETCH}", str(temp_path / "runtime_test.cpp"),
                str(temp_path / "application_consumer.cpp"), "-o", str(binary),
            ],
            check=True,
        )
        subprocess.run([str(binary)], check=True)


def run_generated_browser_api_test() -> None:
    header = generate_header_text()
    match = re.search(
        r"static const char CT_LOCALIZATION_JS\[\] PROGMEM = ("
        r'"(?:\\.|[^"\\])*");',
        header,
    )
    if not match:
        raise SystemExit("Embedded generated browser localization script not found")
    script = ast.literal_eval(match.group(1))

    if shutil.which("node") is None:
        raise SystemExit("Node.js is required for generated browser API tests")

    node_test = r"""
const assert = require('node:assert/strict');
const vm = require('node:vm');
const source = process.argv[1];

for (const locale of ['en', 'uk', 'ru']) {
  const sandbox = { window: { CT_UI_LANGUAGE: locale } };
  vm.runInNewContext(source, sandbox);
  const w = sandbox.window;
  assert.deepEqual(Array.from(w.CT_LOCALIZATION.locales), ['en', 'uk', 'ru']);
  assert.equal(typeof w.commonTranslateKey, 'function');
  assert.equal(typeof w.commonTranslateSource, 'function');
  assert.equal(w.commonTranslate, w.commonTranslateSource);

  for (const [key, entry] of Object.entries(w.CT_LOCALIZATION.messages)) {
    const expected = entry[locale] || entry.en;
    assert.equal(w.commonTranslateKey(key), expected, 'key lookup: ' + key + '/' + locale);
    if (entry.source) {
      assert.equal(
        w.commonTranslateSource(entry.source),
        expected,
        'legacy source lookup: ' + key + '/' + locale
      );
    }
  }

  assert.equal(w.commonTranslateKey('ct.unknown.key'), 'ct.unknown.key');
  assert.equal(w.commonTranslateSource('untranslated text'), 'untranslated text');
  assert.equal(w.commonTranslateSource(null), null);
  w.CT_UI_LANGUAGE = locale === 'uk' ? 'ru' : 'uk';
  const switched = w.CT_UI_LANGUAGE;
  assert.equal(
    w.commonTranslateKey('ct.navigation.language'),
    switched === 'ru' ? 'Язык' : 'Мова'
  );
}

const w = {};
vm.runInNewContext(source, { window: w });
w.CT_UI_LANGUAGE = 'uk';
const longAlias = Object.values(w.CT_LOCALIZATION.messages)
  .filter(entry => entry.source)
  .sort((left, right) => right.source.length - left.source.length)[0];
assert.ok(longAlias, 'expected compatibility alias exists');
assert.equal(
  w.commonTranslateSource('prefix ' + longAlias.source + ' suffix'),
  'prefix ' + longAlias.uk + ' suffix'
);
"""
    subprocess.run(["node", "-e", node_test, script], check=True)


def check_dashboard_stable_keys() -> None:
    ino = INO.read_text(encoding="utf-8")
    start = ino.find("\nvoid handleRoot()\n{")
    end = ino.find("\nvoid handleCommonStatus()\n{", start)
    if start < 0 or end < 0:
        raise SystemExit("Could not locate CT dashboard handler")
    dashboard = ino[start:end]
    required = [
        "ct.dashboard.intro",
        "ct.dashboard.network.title", "ct.dashboard.network.description",
        "ct.dashboard.identity.title", "ct.dashboard.identity.description",
        "ct.dashboard.security.title", "ct.dashboard.security.description",
        "ct.dashboard.status.title", "ct.dashboard.status.description",
        "ct.dashboard.updates.title", "ct.dashboard.updates.description",
        "ct.dashboard.maintenance.title", "ct.dashboard.maintenance.description",
    ]
    if any(key not in dashboard for key in required):
        raise SystemExit("Dashboard must use stable localization keys for all visible card text")

    header_start = ino.rfind("void htmlHeaderStream(HtmlStreamWriter& html, const char* titleKey)")
    header_end = ino.find("void htmlFooterStream(HtmlStreamWriter& html)", header_start)
    header = ino[header_start:header_end]
    for key in ["ct.navigation.device_settings", "ct.navigation.language"]:
        if key not in header:
            raise SystemExit("Shared navigation missing stable key: " + key)
    for label in ['html += "English"', 'html += "Українська"', 'html += "Русский"']:
        if label not in header:
            raise SystemExit("Language selector missing native-language label: " + label)
    for key in [
        "ct.localization.language.english", "ct.localization.language.ukrainian",
        "ct.localization.language.russian",
    ]:
        if key in header:
            raise SystemExit("Language selector labels must not depend on active locale: " + key)


def check_page_titles_use_stable_keys() -> None:
    ino = INO.read_text(encoding="utf-8")
    keys = re.findall(r'htmlHeaderStream\((?:html|errorHtml),\s*"(ct\.page\.title\.[a-z_]+)"\)', ino)
    if len(keys) != 40:
        raise SystemExit(f"Expected 40 stable CT page title references, found {len(keys)}")
    if "commonLocalizationTranslate(titleKey, uiLanguage.c_str())" not in ino:
        raise SystemExit("Shared HTML header must translate page-title keys using the active locale")

def check_firmware_browser_wiring() -> None:
    ino = INO.read_text(encoding="utf-8")
    footer_start = ino.find("void htmlFooterStream")
    footer_end = ino.find("void handleCommonLocalizationScript", footer_start)
    if footer_start < 0 or footer_end < 0:
        raise SystemExit("Shared HTML footer or localization script handler is missing")
    footer = ino[footer_start:footer_end]
    localization_tag = footer.find("/common-localization.js?lang=")
    ui_tag = footer.find("/common-ui.js?lang=")
    if localization_tag < 0 or ui_tag < 0 or localization_tag > ui_tag:
        raise SystemExit("Localization script must load before COMMON UI behavior script")

    handler_start = ino.find("void handleCommonLocalizationScript")
    handler_end = ino.find("void handleCommonUiScript", handler_start)
    handler = ino[handler_start:handler_end]
    language_assignment = handler.find("window.CT_UI_LANGUAGE='")
    catalog_output = handler.find("CT_LOCALIZATION_JS + offset")
    if language_assignment < 0 or catalog_output < 0 or language_assignment > catalog_output:
        raise SystemExit("Selected locale must be assigned before generated catalog execution")

    language_start = ino.find("void handleLanguageSave")
    language_end = ino.find("// COMMON — MAIN PAGE", language_start)
    language_handler = ino[language_start:language_end]
    required = [
        "commonLocalizationHasLocale(requested.c_str())",
        "saveUiLanguage()",
        'server.sendHeader("Location", target, true)',
        'server.send(303, "text/plain; charset=UTF-8"',
    ]
    if any(token not in language_handler for token in required):
        raise SystemExit("Language selector validation, persistence or redirect wiring changed")

    if "data-submit-on-change" not in ino or "form.dataset.commonSubmitting='1'" not in ino or "HTMLFormElement.prototype.submit.call(form)" not in ino:
        raise SystemExit("Language selector must submit once and guard overlapping locale changes")
    route = ino.find('"/common-localization.js"')
    route_handler = ino.find("handleCommonLocalizationScript", route)
    if route < 0 or route_handler < 0:
        raise SystemExit("Generated localization resource route is not registered")
    common_ui_start = ino.find("static const char COMMON_UI_JS[] PROGMEM")
    common_ui_end = ino.find(")COMMONUI", common_ui_start)
    common_ui = ino[common_ui_start:common_ui_end]
    if "new MutationObserver" not in common_ui or "translate();" not in common_ui:
        raise SystemExit("Existing COMMON dynamic DOM translation hook is missing")



def check_network_overview_stable_keys() -> None:
    ino = INO.read_text(encoding="utf-8")
    required = [
        "ct.network.title",
        "ct.network.profiles",
        "ct.network.current_settings",
        "ct.network.no_active_connection",
        "ct.network.select_profile_connect",
        "ct.network.connect_new_network",
        "ct.wifi.profiles.heading",
        "ct.wifi.profiles.intro",
        "ct.wifi.profiles.empty",
        "ct.wifi.profiles.active",
    ]
    missing = [key for key in required if key not in ino]
    if missing:
        raise SystemExit("Network overview/profile list missing stable keys: " + ", ".join(missing))
    if "htmlWriteLocalized(HtmlStreamWriter& html, const char* key)" not in ino:
        raise SystemExit("Escaped HTML localization helper is missing")


def check_wifi_setup_and_profile_forms_use_stable_keys() -> None:
    ino = INO.read_text(encoding="utf-8")
    required = [
        "ct.wifi.setup.access_point_notice",
        "ct.wifi.setup.available_networks",
        "ct.wifi.setup.refresh",
        "ct.wifi.setup.scanning", "ct.wifi.setup.scanning_networks",
        "ct.wifi.setup.choose_network",
        "ct.wifi.setup.select_placeholder",
        "ct.wifi.setup.hidden_network",
        "ct.wifi.setup.scan_not_updated",
        "ct.wifi.setup.selected_security", "ct.wifi.setup.security_unknown",
        "ct.wifi.setup.password",
        "ct.wifi.setup.show_password",
        "ct.wifi.setup.manual_ssid",
        "ct.wifi.setup.manual_ssid_hint",
        "ct.wifi.setup.ip_acquisition",
        "ct.network.dhcp",
        "ct.network.static_ip_mode",
        "ct.network.static_ip",
        "ct.network.subnet_mask",
        "ct.network.gateway",
        "ct.network.dns",
        "ct.wifi.setup.port_forward",
        "ct.wifi.setup.external_ip",
        "ct.wifi.setup.external_port",
        "ct.wifi.setup.external_ip_hint",
        "ct.wifi.setup.external_port_hint",
        "ct.wifi.setup.port_forward_warning",
        "ct.wifi.setup.save_connect",
        "ct.wifi.setup.service_password_required",
        "ct.wifi.setup.service_password_required_desc",
        "ct.wifi.profile.service_password",
        "ct.wifi.setup.confirm",
        "ct.wifi.setup.cancel",
        "ct.wifi.setup.current_state",
        "ct.wifi.setup.connected",
        "ct.network.ip_address",
        "ct.wifi.setup.mask",
        "ct.wifi.setup.gateway",
        "ct.wifi.setup.dns",
        "ct.wifi.setup.rssi",
        "ct.wifi.setup.not_connected",
        "ct.wifi.profile.ssid",
        "ct.wifi.profile.new_password_hint",
        "ct.wifi.profile.ip_acquisition",
        "ct.wifi.profile.subnet_mask",
        "ct.wifi.profile.save",
        "ct.wifi.profile.cancel",
        "ct.wifi.profile_select.heading",
        "ct.wifi.profile_select.none",
        "ct.wifi.profile_select.saved_profile",
        "ct.wifi.profile_select.connect",
        "ct.wifi.profile_connect.heading",
        "ct.wifi.profile_connect.selected",
        "ct.wifi.profile_connect.apply_restart",
        "ct.wifi.profile_connect.after_restart",
    ]
    missing = [key for key in required if key not in ino]
    if missing:
        raise SystemExit("Wi-Fi setup/profile forms missing stable localization keys: " + ", ".join(missing))
    if "htmlWriteLocalized(HtmlStreamWriter& html, const char* key)" not in ino:
        raise SystemExit("Escaped HTML localization writer helper is missing")
    legacy_browser_phrases = [
        "Сканирование...", "Идёт сканирование Wi-Fi сетей...", "Не определена"
    ]
    if any("commonTranslate('" + phrase + "')" in ino for phrase in legacy_browser_phrases):
        raise SystemExit("Browser UI must use stable localization keys instead of phrase aliases")


def check_network_status_and_profile_list_use_stable_keys() -> None:
    ino = INO.read_text(encoding="utf-8")
    required = [
        "ct.network.mode",
        "ct.network.access_point",
        "ct.network.access_point_ssid",
        "ct.network.additional_wifi_connected",
        "ct.network.saved_wifi_disconnected",
        "ct.network.connection_profile",
        "ct.network.ip_mode",
        "ct.network.signal_strength",
        "ct.wifi.profiles.edit",
        "ct.wifi.profiles.delete",
        "ct.wifi.profiles.back",
        "ct.wifi.profiles.storage_unavailable",
    ]
    missing = [key for key in required if key not in ino]
    if missing:
        raise SystemExit("Network status/profile list missing stable localization keys: " + ", ".join(missing))


def check_network_save_outcomes_use_stable_keys() -> None:
    ino = INO.read_text(encoding="utf-8")
    catalog = (ROOT / "localization/ct.json").read_text(encoding="utf-8")
    required = [
        "ct.network.save.wifi_profile_error",
        "ct.network.save.wifi_profile_connection_not_persisted",
        "ct.network.save.wifi_profile_retry",
        "ct.network.save.wifi_settings_error",
        "ct.network.save.profile_restored_restart_cancelled",
        "ct.network.status.wifi_connected",
        "ct.network.status.subnet_mask",
        "ct.network.save.new_configuration_saved_restart_3s",
        "ct.network.save.after_restart_connect_to_network",
        "ct.network.save.old_setup_address_unavailable",
        "ct.network.status.wifi_not_connected",
        "ct.network.save.new_configuration_not_saved_old_preserved",
        "ct.network.save.profile_not_saved_retry",
        "ct.network.save.network_not_applied_restart_cancelled",
        "ct.network.save.network_settings_error",
        "ct.network.save.previous_settings_restored",
        "ct.network.save.settings_saved",
        "ct.network.save.restarting_to_connect_new_network",
        "ct.network.save.connection_details_after_connect",
    ]
    missing_source = [key for key in required if f'commonLocalizationTranslate("{key}"' not in ino]
    missing_catalog = [key for key in required if f'"{key}"' not in catalog]
    if missing_source or missing_catalog:
        raise SystemExit(
            "Network save localization incomplete; source="
            + ", ".join(missing_source)
            + "; catalog="
            + ", ".join(missing_catalog)
        )
    for key in required:
        match = re.search(r'"' + re.escape(key) + r'"\s*:\s*\{([^}]+)\}', catalog)
        if not match:
            raise SystemExit("Missing network result catalog entry: " + key)
        for locale in ['"en":', '"uk":', '"ru":']:
            if locale not in match.group(1):
                raise SystemExit("Missing locale " + locale + " for " + key)



def check_status_page_uses_stable_localization_keys() -> None:
    ino = INO.read_text(encoding="utf-8")
    catalog = json.loads((ROOT / "localization/ct.json").read_text(encoding="utf-8"))
    required = [
        "ct.status.title", "ct.status.platform", "ct.status.common_lifecycle",
        "ct.status.application_lifecycle", "ct.status.application_state_age",
        "ct.status.application_last_error", "ct.status.ct_version", "ct.status.mode",
        "ct.status.common_configuration", "ct.status.completed", "ct.status.not_completed",
        "ct.status.device_id", "ct.status.serial_number", "ct.status.not_set", "ct.status.name",
        "ct.status.controller_type", "ct.status.microcontroller_model", "ct.status.chip_revision",
        "ct.status.flash_size", "ct.status.uptime", "ct.status.days_short", "ct.status.hours_short",
        "ct.status.minutes_short", "ct.status.free_ram", "ct.status.ct_build_identity",
        "ct.status.build_type", "ct.status.source_branch", "ct.status.commit", "ct.status.ci_build",
        "ct.status.application_build_identity", "ct.status.application_not_selected",
        "ct.status.version", "ct.status.git_commit", "ct.status.git_branch", "ct.status.pull_request",
        "ct.status.build_type_app", "ct.status.memory_snapshot", "ct.status.total_heap",
        "ct.status.used_heap", "ct.status.free_now", "ct.status.minimum_free_since_boot",
        "ct.status.largest_contiguous_block", "ct.status.heap_fragmentation_estimate",
        "ct.status.loop_stack_minimum", "ct.status.application_stack_minimum",
        "ct.status.task_not_created", "ct.status.queue_overflows", "ct.status.heap_fragmentation_note",
        "ct.status.flash_ota", "ct.status.current_firmware_size", "ct.status.ota_available",
        "ct.status.physical_flash", "ct.status.flash_ota_note", "ct.status.network", "ct.status.state",
        "ct.status.connected", "ct.status.not_connected_wifi", "ct.status.ap_ip", "ct.status.rssi",
        "ct.status.open_network_settings",
    ]
    missing_source = [key for key in required if key not in ino]
    missing_catalog = [key for key in required if key not in catalog["messages"]]
    if missing_source or missing_catalog:
        raise SystemExit(
            "Status page localization incomplete; source="
            + ", ".join(missing_source)
            + "; catalog="
            + ", ".join(missing_catalog)
        )
    for key in required:
        translations = catalog["messages"][key]
        if not all(isinstance(translations.get(locale), str) and translations[locale] for locale in ("en", "uk", "ru")):
            raise SystemExit("Missing en/uk/ru status translation: " + key)
    if "ESP.getFreeHeap()" not in ino or "uxTaskGetStackHighWaterMark" not in ino:
        raise SystemExit("Status page runtime memory diagnostics were unexpectedly removed")


def check_security_maintenance_connections_and_ota_use_stable_keys() -> None:
    ino = INO.read_text(encoding="utf-8")
    catalog = json.loads((ROOT / "localization/ct.json").read_text(encoding="utf-8"))
    required = [
        "ct.security.back", "ct.security.title", "ct.security.intro",
        "ct.security.admin_new", "ct.security.admin_confirm", "ct.security.admin_change",
        "ct.security.service_current", "ct.security.service_new",
        "ct.security.service_confirm", "ct.security.service_change",
        "ct.maintenance.title", "ct.maintenance.connections_title",
        "ct.maintenance.connections_description", "ct.maintenance.connections_configure",
        "ct.maintenance.restart_title", "ct.maintenance.restart_now",
        "ct.maintenance.reset_title", "ct.maintenance.reset_description",
        "ct.maintenance.reset_confirm", "ct.maintenance.factory_title",
        "ct.maintenance.factory_description", "ct.maintenance.factory_confirm",
        "ct.maintenance.service_required", "ct.maintenance.service_required_description",
        "ct.maintenance.service_password", "ct.maintenance.confirm", "ct.maintenance.cancel",
        "ct.ota.title", "ct.ota.current_version", "ct.ota.no_connection",
        "ct.ota.upload_instructions", "ct.ota.choose_file", "ct.ota.no_file",
        "ct.ota.upload", "ct.ota.preparing",
        "ct.ota.error.auth", "ct.ota.error.invalid_file", "ct.ota.error.begin",
        "ct.ota.error.write", "ct.ota.error.aborted", "ct.ota.error.finalize",
        "ct.ota.success", "ct.ota.restarting", "ct.ota.error.title",
        "ct.ota.error.failed", "ct.ota.return",
        "ct.connections.title", "ct.connections.intro", "ct.connections.scale_uart",
        "ct.connections.baud", "ct.connections.printer", "ct.connections.printer_ip",
        "ct.connections.tcp_port", "ct.connections.save", "ct.connections.back",
        "ct.page.title.saved", "ct.connections.saved_heading",
        "ct.connections.restart_note", "ct.connections.return", "ct.connections.maintenance",
        "ct.connections.error.missing", "ct.connections.error.format",
        "ct.connections.error.values", "ct.connections.error.ipv4", "ct.connections.error.save",
    ]
    missing_source = [key for key in required if key not in ino]
    missing_catalog = [key for key in required if key not in catalog["messages"]]
    if missing_source or missing_catalog:
        raise SystemExit(
            "Security/maintenance/connections/OTA localization incomplete; source="
            + ", ".join(missing_source) + "; catalog=" + ", ".join(missing_catalog)
        )
    for key in required:
        values = catalog["messages"][key]
        if not all(isinstance(values.get(locale), str) and values[locale]
                   for locale in ("en", "uk", "ru")):
            raise SystemExit("Missing en/uk/ru translation: " + key)

    ranges = [
        ("\nvoid handleSecurity()\n{", "\nvoid handleCommonConnections()\n{"),
        ("\nvoid handleCommonConnections()\n{", "\nvoid handleCommonConnectionsSave()\n{"),
        ("void handleMaintenance()\n{", "void handleOTA()\n{"),
        ("void handleOTA()\n{", "void handleOTAUploadData()\n{"),
    ]
    for start, end in ranges:
        a = ino.find(start)
        b = ino.find(end, a + len(start))
        if a < 0 or b < 0:
            raise SystemExit("Could not locate migrated page handler: " + start)
        body = ino[a:b]
        if "commonLocalizationTranslate(" not in body and "htmlWriteLocalized(" not in body:
            raise SystemExit("Page handler does not use the localization API: " + start)

    if "id='otaFileName'" not in ino or "ct.ota.no_file" not in ino:
        raise SystemExit("OTA file picker must display a localized selected/empty filename")


def check_security_outcomes_and_maintenance_responses_use_stable_keys() -> None:
    ino = INO.read_text(encoding="utf-8")
    catalog = json.loads((ROOT / "localization/ct.json").read_text(encoding="utf-8"))
    required = ['ct.security.error.title','ct.security.error.password_too_short','ct.security.error.password_mismatch','ct.security.error.invalid_service_password','ct.security.error.admin_save_title','ct.security.error.service_save_title','ct.security.error.previous_password_preserved','ct.security.success.admin_password_changed','ct.security.success.service_password_changed','ct.security.success.password_effective_next_auth','ct.security.return','ct.maintenance.reset.error.common_nvs','ct.maintenance.reset.error.application_storage','ct.maintenance.factory.error.wifi_profiles','ct.maintenance.factory.error.application_nvs_open','ct.maintenance.factory.error.application_nvs_clear','ct.maintenance.factory.error.application_reset','ct.maintenance.factory.error.common_nvs','ct.maintenance.reset.success_title','ct.maintenance.factory.success_title','ct.maintenance.reset.restarting','ct.maintenance.reset.connect_wifi','ct.maintenance.reset.connection_unavailable','ct.maintenance.restart.title','ct.maintenance.restart.message','ct.maintenance.restart.wait','ct.maintenance.confirm_operation','ct.wifi.profiles.delete_confirm','ct.maintenance.service_password_prompt','ct.ota.error.invalid_extension','ct.ota.uploading','ct.ota.progress_prefix','ct.ota.error.http_status','ct.ota.error.connection_lost']
    missing_source = [key for key in required if key not in ino]
    missing_catalog = [key for key in required if key not in catalog["messages"]]
    if missing_source or missing_catalog:
        raise SystemExit(
            "Security/maintenance response localization incomplete; source="
            + ", ".join(missing_source) + "; catalog=" + ", ".join(missing_catalog)
        )
    for key in required:
        values = catalog["messages"][key]
        if not all(isinstance(values.get(locale), str) and values[locale]
                   for locale in ("en", "uk", "ru")):
            raise SystemExit("Missing en/uk/ru response translation: " + key)

    security_start = ino.find("\nvoid handleSecuritySave()\n{")
    security_end = ino.find("\nvoid handleSecurity()\n{", security_start)
    if security_start < 0 or security_end < 0:
        raise SystemExit("Could not locate security save handler")
    security = ino[security_start:security_end]
    if "htmlWriteLocalized(" not in security:
        raise SystemExit("Security save outcomes must use the localization API")

    for start, end in [
        ("\nvoid handleResetSettings()\n{", "// COMMON — FACTORY RESET"),
        ("\nvoid handleFactoryReset()\n{", "// COMMON — RESTART"),
        ("\nvoid handleRestart()\n{", "// COMMON — WIFI EVENTS"),
    ]:
        a = ino.find(start)
        b = ino.find(end, a + len(start))
        if a < 0 or b < 0:
            raise SystemExit("Could not locate maintenance handler: " + start)
        body = ino[a:b]
        if "commonLocalizationTranslate(" not in body and "htmlWriteLocalized(" not in body:
            raise SystemExit("Maintenance handler must use the localization API: " + start)

    common_ui_start = ino.find("static const char COMMON_UI_JS[] PROGMEM")
    common_ui_end = ino.find(")COMMONUI", common_ui_start)
    common_ui = ino[common_ui_start:common_ui_end]
    for literal in ["Ошибка: выберите файл .bin", "Загрузка прошивки...", "Подтвердить операцию?", "Удалить профиль?", "Сервисный пароль"]:
        if literal in common_ui:
            raise SystemExit("Hardcoded browser UI string remains: " + literal)


def check_login_device_and_wifi_profile_responses_use_stable_keys() -> None:
    ino = INO.read_text(encoding="utf-8")
    catalog = json.loads((ROOT / "localization/ct.json").read_text(encoding="utf-8"))
    required = ['ct.wifi.profile.error.invalid_index','ct.wifi.profile.error.ssid_required','ct.wifi.profile.error.duplicate_ssid','ct.wifi.profile.error.save_failed','ct.wifi.profile.error.config_save_failed','ct.wifi.profile.error.update_config_save_failed','ct.wifi.profile.error.delete_failed','ct.wifi.profile.error.order_save_failed','ct.wifi.profile.error.selection_save_failed','ct.device.controller_type','ct.device.device_id','ct.device.error.save_description','ct.device.error.save_title','ct.device.heading','ct.device.name','ct.device.return','ct.device.save','ct.device.saved','ct.device.serial_number','ct.login.access_required','ct.login.heading','ct.login.invalid_password','ct.login.password_label','ct.login.submit']
    missing_source = [key for key in required if key not in ino]
    missing_catalog = [key for key in required if key not in catalog["messages"]]
    if missing_source or missing_catalog:
        raise SystemExit("Login/device localization incomplete; source="
                         + ", ".join(missing_source) + "; catalog=" + ", ".join(missing_catalog))
    for key in required:
        values = catalog["messages"][key]
        if not all(isinstance(values.get(locale), str) and values[locale]
                   for locale in ("en", "uk", "ru")):
            raise SystemExit("Missing en/uk/ru translation: " + key)
    for literal in [
        "Вход в контроллер", "Неверный пароль администратора.",
        "Для доступа к веб-интерфейсу требуется пароль администратора.",
        "Устройство</h1>", "<label>Serial Number</label>", "<label>Device Name</label>", "<label>Controller Type</label>",
    ]:
        if literal in ino:
            raise SystemExit("Hardcoded login/device UI string remains: " + literal)


def check_network_save_result_ui_uses_stable_keys() -> None:
    ino = INO.read_text(encoding="utf-8")
    catalog = json.loads((ROOT / "localization/ct.json").read_text(encoding="utf-8"))
    required = ['ct.network.error.profile_selection_title','ct.network.error.profile_selection_changed','ct.network.error.return_to_connect','ct.network.error.ssid_required','ct.network.error.external_address','ct.network.profiles.full_title','ct.network.profiles.full_description','ct.network.profiles.replace_warning','ct.network.profiles.replace_action','ct.network.label.current_network','ct.network.label.external_access','ct.network.label.external_ip','ct.network.label.external_port','ct.network.label.channel','ct.network.label.wifi_status','ct.network.label.bssid','ct.network.value.port_forwarding','ct.network.save.open_controller_at','ct.network.access_point_password']
    missing_source = [key for key in required if key not in ino]
    missing_catalog = [key for key in required if key not in catalog["messages"]]
    if missing_source or missing_catalog:
        raise SystemExit("Network result localization incomplete; source="
                         + ", ".join(missing_source) + "; catalog=" + ", ".join(missing_catalog))
    for key in required:
        values = catalog["messages"][key]
        if not all(isinstance(values.get(locale), str) and values[locale]
                   for locale in ("en", "uk", "ru")):
            raise SystemExit("Missing en/uk/ru translation: " + key)
    for literal in [
        "Список профилей заполнен", "Сохранено пять профилей.",
        "Выбранный профиль будет заменён только после успешного подключения",
        "Для внешнего доступа укажите корректный IP и порт."
    ]:
        if literal in ino:
            raise SystemExit("Hardcoded network result UI string remains: " + literal)


def check_home_status_language_feedback_uses_stable_keys() -> None:
    ino = INO.read_text(encoding="utf-8")
    catalog = json.loads((ROOT / "localization/ct.json").read_text(encoding="utf-8"))
    required = [
        "ct.header.application", "ct.language.save_error", "ct.language.saved",
        "ct.home.board", "ct.status.mode", "ct.status.device_id",
        "ct.network.status.wifi_connected", "ct.network.status.wifi_not_connected",
        "ct.network.status.ssid", "ct.network.status.ip_address",
        "ct.network.status.gateway", "ct.network.status.dns",
        "ct.network.access_point", "ct.status.ap_ip", "ct.status.ci_build",
        "ct.units.megabytes_short", "ct.units.kilobytes_short", "ct.units.words_short",
        "ct.security.return",
    ]
    missing_source = [key for key in required if key not in ino]
    missing_catalog = [key for key in required if key not in catalog["messages"]]
    if missing_source or missing_catalog:
        raise SystemExit("Home/status localization incomplete; source="
                         + ", ".join(missing_source) + "; catalog="
                         + ", ".join(missing_catalog))
    for key in required:
        values = catalog["messages"][key]
        if not all(isinstance(values.get(locale), str) and values[locale]
                   for locale in ("en", "uk", "ru")):
            raise SystemExit("Missing en/uk/ru translation: " + key)

    hardcoded = [
        "Застосунок: ", "Приложение: ", "Не удалось сохранить язык интерфейса.",
        "Плата: ", "Wi-Fi підключено", "Wi-Fi подключён",
        "не підключено<br>Точка доступу:", "не подключён<br>Точка доступа:",
        " МБ</div>", " КБ</div>", " слов</div>", "Шлюз:</b>",
        ">Вернуться</a>",
    ]
    for literal in hardcoded:
        if literal in ino:
            raise SystemExit("Hardcoded home/status/language feedback remains: " + literal)

    if 'commonLocalizationTranslate("ct.language.save_error", uiLanguage.c_str())' not in ino:
        raise SystemExit("Language-save failure must use the restored language locale")
    if 'commonLocalizationTranslate("ct.language.saved", uiLanguage.c_str())' not in ino:
        raise SystemExit("Language-save success must use the selected locale")




def check_heap_monitor_uses_stable_keys() -> None:
    ino = INO.read_text(encoding="utf-8")
    catalog = json.loads((ROOT / "localization/ct.json").read_text(encoding="utf-8"))
    required = [
        "ct.status.heap_short", "ct.status.minimum_short", "ct.status.block_short",
        "ct.status.app_stack_short", "ct.status.queue_overflow_short",
        "ct.units.kilobytes_short",
    ]
    missing_source = [key for key in required if key not in ino]
    missing_catalog = [key for key in required if key not in catalog["messages"]]
    if missing_source or missing_catalog:
        raise SystemExit("Heap monitor localization incomplete; source="
                         + ", ".join(missing_source) + "; catalog="
                         + ", ".join(missing_catalog))
    for key in required:
        values = catalog["messages"][key]
        if not all(isinstance(values.get(locale), str) and values[locale]
                   for locale in ("en", "uk", "ru")):
            raise SystemExit("Missing en/uk/ru heap monitor translation: " + key)

    start = ino.find("static const char COMMON_UI_JS[] PROGMEM")
    end = ino.find(")COMMONUI", start)
    if start < 0 or end < 0:
        raise SystemExit("Could not locate shared browser UI script")
    script = ino[start:end]
    for key in required:
        if "commonTranslateKey('" + key + "')" not in script and "t('" + key + "')" not in script:
            raise SystemExit("Heap monitor browser script does not use stable key: " + key)
    for literal in ["'Heap '", "' KB | Min '", "' KB | Block '", "' KB | App stack '", "' | Q overflow '", "'Heap: —'"]:
        if literal in script:
            raise SystemExit("Hardcoded heap monitor UI string remains: " + literal)




def check_plain_http_feedback_uses_stable_keys() -> None:
    ino = INO.read_text(encoding="utf-8")
    catalog = json.loads((ROOT / "localization/ct.json").read_text(encoding="utf-8"))
    required = [
        "ct.network.save.cancelled",
        "ct.security.error.invalid_request",
        "ct.connections.error.settings_unavailable",
    ]
    missing_source = [key for key in required if key not in ino]
    missing_catalog = [key for key in required if key not in catalog["messages"]]
    if missing_source or missing_catalog:
        raise SystemExit("Plain HTTP feedback localization incomplete; source="
                         + ", ".join(missing_source) + "; catalog="
                         + ", ".join(missing_catalog))
    for key in required:
        values = catalog["messages"][key]
        if not all(isinstance(values.get(locale), str) and values[locale]
                   for locale in ("en", "uk", "ru")):
            raise SystemExit("Missing en/uk/ru HTTP feedback translation: " + key)
    for literal in [
        '"Cancelled"', '"Invalid security request."', '"Connection settings unavailable."'
    ]:
        if literal in ino:
            raise SystemExit("Hardcoded plain HTTP feedback remains: " + literal)



def check_auth_redirect_returns_to_safe_get_after_protected_post() -> None:
    ino = INO.read_text(encoding="utf-8")
    start = ino.find("\nbool requireWebAuth()\n{")
    end = ino.find("\n\nbool requireServiceAuth()", start)
    if start < 0 or end < 0:
        raise SystemExit("Could not locate web authentication guard")
    auth = ino[start:end]

    expected = """    String target = "/";

    if (server.method() == HTTP_GET)
    {
        target = safeLoginTarget(server.uri());

        if (server.hasArg("next"))
        {
            target = safeLoginTarget(server.arg("next"));
        }
    }"""
    if expected not in auth:
        raise SystemExit(
            "Unauthenticated POST requests must return to a safe GET page after login"
        )
    if "server.uri()" not in auth or '"/"' not in auth:
        raise SystemExit("Web authentication redirect must retain a valid GET landing page")


def check_web_session_idle_timeout_contract() -> None:
    ino = INO.read_text(encoding="utf-8")
    if "WEB_SESSION_IDLE_TIMEOUT_MS = 30UL * 60UL * 1000UL" not in ino:
        raise SystemExit("Web session idle timeout must default to 30 minutes")
    if "webSessionHasActivity" not in ino or "webSessionLastActivityAtMs" not in ino:
        raise SystemExit("Web session activity state is missing")
    if "commonWebSessionIdleExpired(millis(), webSessionLastActivityAtMs, WEB_SESSION_IDLE_TIMEOUT_MS)" not in ino:
        raise SystemExit("Web session expiration must use wrap-safe elapsed-time comparison")
    if 'path == "/common/heap"' not in ino or 'path == "/application/action-status"' not in ino:
        raise SystemExit("Background monitoring routes must be excluded from session refresh")
    auth_start = ino.find("\nbool requireWebAuth()\n{")
    auth_end = ino.find("\n\nbool requireServiceAuth()", auth_start)
    if auth_start < 0 or auth_end < 0:
        raise SystemExit("Could not locate web authentication guard")
    auth_guard = ino[auth_start:auth_end]
    if "if (!isWebSessionBackgroundRequest())" not in auth_guard or "webSessionLastActivityAtMs = millis();" not in auth_guard:
        raise SystemExit("Only non-background protected requests may refresh session activity")
    if 'server.on(\n        "/session-activity",\n        HTTP_POST,\n        handleWebSessionActivity' not in ino:
        raise SystemExit("Explicit user activity endpoint is not registered")
    if "webSessionLastActivityAtMs = millis();\n            webSessionHasActivity = true;" not in ino:
        raise SystemExit("Successful login must initialize the idle deadline")
    script_start = ino.find("static const char COMMON_UI_JS[] PROGMEM")
    script_end = ino.find(")COMMONUI", script_start)
    if script_start < 0 or script_end < 0:
        raise SystemExit("Could not locate shared browser UI script")
    script = ino[script_start:script_end]
    for event in ("pointerdown", "keydown", "touchstart", "input", "change", "submit", "scroll"):
        if "'" + event + "'" not in script:
            raise SystemExit("Browser activity tracking is missing event: " + event)
    if "now-lastPingAt<60000" not in script or "fetch('/session-activity'" not in script:
        raise SystemExit("Browser activity reports must be throttled and event-driven")
    if "keepalive:true" not in script:
        raise SystemExit("Activity reports must survive normal form navigation")
    if "response.status===401" not in script or "'/login?next='" not in script:
        raise SystemExit("Expired sessions must navigate to the login page")
    if "if(location.pathname==='/login')return;" not in script:
        raise SystemExit("The public login page must not send unauthenticated activity pings")


def main() -> None:
    check_auth_redirect_returns_to_safe_get_after_protected_post()
    check_web_session_idle_timeout_contract()
    run_cpp_runtime_test()
    run_generated_browser_api_test()
    check_dashboard_stable_keys()
    check_page_titles_use_stable_keys()
    check_network_overview_stable_keys()
    check_wifi_setup_and_profile_forms_use_stable_keys()
    check_network_status_and_profile_list_use_stable_keys()
    check_network_save_outcomes_use_stable_keys()
    check_status_page_uses_stable_localization_keys()
    check_security_maintenance_connections_and_ota_use_stable_keys()
    check_security_outcomes_and_maintenance_responses_use_stable_keys()
    check_login_device_and_wifi_profile_responses_use_stable_keys()
    check_network_save_result_ui_uses_stable_keys()
    check_home_status_language_feedback_uses_stable_keys()
    check_heap_monitor_uses_stable_keys()
    check_plain_http_feedback_uses_stable_keys()
    check_firmware_browser_wiring()
    print("CT localization runtime and browser API tests passed.")


if __name__ == "__main__":
    main()
