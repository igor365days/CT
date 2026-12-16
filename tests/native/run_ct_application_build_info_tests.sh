#!/usr/bin/env sh
set -eu

TEST="tests/native/ct_application_build_info_test.cpp"
TMP_DIR="$(mktemp -d)"
trap 'rm -rf "$TMP_DIR"' EXIT

g++ -std=c++11 -Wall -Wextra -Werror "$TEST" -o "$TMP_DIR/default"
"$TMP_DIR/default"

g++ -std=c++11 -Wall -Wextra -Werror -DEXPECT_INTEGRATION_METADATA \
  -DCT_APP_BUILD_NAME='"Example Application"' \
  -DCT_APP_BUILD_VERSION='"2.4.1"' \
  -DCT_APP_BUILD_COMMIT='"0123456789abcdef"' \
  -DCT_APP_BUILD_BRANCH='"feature/example"' \
  -DCT_APP_BUILD_PR='"42"' \
  -DCT_APP_BUILD_RUN='"105"' \
  -DCT_APP_BUILD_TYPE='"pull_request"' \
  "$TEST" -o "$TMP_DIR/integration"
"$TMP_DIR/integration"

python3 - <<'PY'
from pathlib import Path

source = Path("projects/ct_transition_v0_1/ct_transition_v0_1.ino").read_text(encoding="utf-8")
expected = (
    r"CT_APP_BUILD_NAME[0] == '\\0'",
    r"CT_APP_BUILD_VERSION[0] != '\\0'",
    r"CT_APP_BUILD_COMMIT[0] != '\\0'",
    r"CT_APP_BUILD_BRANCH[0] != '\\0'",
    r"CT_APP_BUILD_PR[0] != '\\0'",
    r"CT_APP_BUILD_RUN[0] != '\\0'",
)
for expression in expected:
    if expression not in source:
        raise SystemExit(f"missing correct APPLICATION empty-string check: {expression}")
if r"'\\\\0'" in source:
    raise SystemExit("multi-character backslash-zero literal found in CT status renderer")
PY

echo "APPLICATION status metadata empty-field checks: PASS"
echo "APPLICATION build metadata tests: PASS"
