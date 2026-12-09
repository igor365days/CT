#!/usr/bin/env sh
set -eu
ROOT=$(CDPATH= cd -- "$(dirname -- "$0")/../.." && pwd)
BIN=$(mktemp)
trap 'rm -f "$BIN"' EXIT HUP INT TERM
c++ -std=c++11 -Wall -Wextra -Werror -pedantic \
  -DCONFIG_IDF_TARGET_ESP32C3 \
  -I"$ROOT/tests/native/mocks" \
  "$ROOT/tests/native/common_uart_service_test.cpp" \
  -o "$BIN"
"$BIN"
echo "COMMON UART service tests: PASS"
