#!/usr/bin/env bash
set -euo pipefail

cd -- "$(dirname -- "${BASH_SOURCE[0]}")/../.."

if [[ ! -x ./FinalProject ]]; then
    echo "Build FinalProject before running this test." >&2
    exit 1
fi

# Option 9 only uses the local earnings and sector CSV files; no EODHD key is needed.
output="$(printf '9\n10\n' | ./FinalProject)"
for expected in \
    "Loaded 2504 report-time earnings events." \
    "Sector Summary Report" \
    "Financials" \
    "ALL"; do
    if [[ "$output" != *"$expected"* ]]; then
        echo "Part 4 menu check failed: missing '$expected'" >&2
        exit 1
    fi
done

echo "Part 4 menu and sector-summary smoke test passed."
