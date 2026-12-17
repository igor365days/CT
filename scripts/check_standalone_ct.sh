#!/usr/bin/env sh
set -eu

SOURCE_DIR="projects/ct_transition_v0_1"
TEST_DIR="tests/native"
WORKFLOW_DIR=".github/workflows"
TEMP_INTEGRATION_WORKFLOW="$WORKFLOW_DIR/scaleprinter-integration.yml"

for directory in "$SOURCE_DIR" "$TEST_DIR" "$WORKFLOW_DIR"; do
  if [ ! -d "$directory" ]; then
    echo "ERROR: required CT boundary directory not found: $directory" >&2
    exit 1
  fi
done

# Concrete APPLICATION names, protocols, formats and page handlers must not
# enter CT firmware, native tests, or CT-only CI/release workflows.
# The one explicitly allowlisted temporary integration workflow is excluded:
# it remains until the APPLICATION repository owns a passing generic workflow.
FORBIDDEN='ScalePrinter|scaleprinter|appScaleProfilesPage|appSettingsPage|appTemplateBuilderPage|CAS_PRII|ScaleProfile|HPRT|HD600|ZPL|weightSnapshot|productTemplate'

check_tree() {
  label="$1"
  shift
  if grep -R -n -E "$FORBIDDEN" "$@" \
    --include='*.ino' --include='*.h' --include='*.hpp' \
    --include='*.c' --include='*.cc' --include='*.cpp' --include='*.cxx' \
    --include='*.sh' --include='*.yml' --include='*.yaml' \
    --include='*.json' --include='*.ini' --include='*.toml' \
    --include='*.properties'; then
    echo "ERROR: application-specific dependency detected in $label." >&2
    exit 1
  fi
}

check_tree "CT firmware source" "$SOURCE_DIR"
check_tree "native tests" "$TEST_DIR"

# Check CT platform and release workflows, while retaining the temporary
# external-APPLICATION compatibility workflow as an explicit exception.
for workflow in "$WORKFLOW_DIR"/*.yml "$WORKFLOW_DIR"/*.yaml; do
  [ -f "$workflow" ] || continue
  [ "$workflow" = "$TEMP_INTEGRATION_WORKFLOW" ] && continue
  if grep -n -E "$FORBIDDEN" "$workflow"; then
    echo "ERROR: application-specific dependency detected in CT workflow: $workflow" >&2
    exit 1
  fi
done

echo "Standalone CT boundary check: PASS"
