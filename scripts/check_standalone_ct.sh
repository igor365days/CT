#!/usr/bin/env sh
set -eu

SOURCE_DIR="projects/ct_transition_v0_1"

if [ ! -d "$SOURCE_DIR" ]; then
  echo "ERROR: CT firmware source directory not found: $SOURCE_DIR" >&2
  exit 1
fi

# These names and symbols belong to concrete applications, not the CT platform.
# Scan firmware source only; architecture documentation may describe applications.
if grep -R -n -E 'ScalePrinter|scaleprinter|CAS_PRII|ScaleProfile|ZPL' \
  "$SOURCE_DIR" --include='*.ino' --include='*.h'; then
  echo "ERROR: application-specific implementation detected in standalone CT source." >&2
  exit 1
fi

# The standalone binding must exist and must not select a concrete application.
BINDING="$SOURCE_DIR/ct_application_binding.h"
if [ ! -f "$BINDING" ]; then
  echo "ERROR: standalone CT binding is missing." >&2
  exit 1
fi

if grep -n -E 'ScalePrinter|scaleprinter|CAS_PRII|ScaleProfile|ZPL' "$BINDING"; then
  echo "ERROR: standalone CT binding references a concrete application." >&2
  exit 1
fi

echo "Standalone CT boundary check: PASS"
