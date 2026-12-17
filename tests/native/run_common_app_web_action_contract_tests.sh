#!/usr/bin/env sh
set -eu
ROOT="$(CDPATH= cd -- "$(dirname -- "$0")/../.." && pwd)"
BIN="$(mktemp)"
trap 'rm -f "$BIN"' EXIT
c++ -std=c++11 -Wall -Wextra -Werror \
  "$ROOT/tests/native/common_app_web_action_contract_test.cpp" -o "$BIN"
"$BIN"
