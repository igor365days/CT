#!/usr/bin/env sh
set -eu
ROOT="$(CDPATH= cd -- "$(dirname -- "$0")/../.." && pwd)"
BIN="$(mktemp)"
trap 'rm -f "$BIN"' EXIT
c++ -std=c++11 -Wall -Wextra -Werror \
  "$ROOT/tests/native/common_app_storage_contract_test.cpp" -o "$BIN"
"$BIN"

BIN_DIRECTORY="$(mktemp)"
trap 'rm -f "$BIN" "$BIN_DIRECTORY"' EXIT
c++ -std=c++11 -Wall -Wextra -Werror \
  -I "$ROOT/tests/native/fakes" \
  "$ROOT/tests/native/ct_app_file_storage_directory_test.cpp" -o "$BIN_DIRECTORY"
"$BIN_DIRECTORY"
