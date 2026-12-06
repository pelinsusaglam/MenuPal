#!/usr/bin/env bash
set -euo pipefail

BIN="${1:-./build/menupal}"

if [ ! -x "$BIN" ]; then
    echo "Error: binary '$BIN' not found or not executable." >&2
    exit 1
fi

OUTPUT=$(NO_COLOR=1 "$BIN" <<'EOF'
1
1
3
burger
2
5
1
2
7
1
0
1
4111-2222-3333-4444
4
5
0
2
admin123
2
Tiramisu
5.99
12
4
5
6
5
7
0
0
EOF
)

assert_contains() {
    local needle="$1"
    if ! printf "%s" "$OUTPUT" | grep -Fq "$needle"; then
        echo "Smoke test failed: expected output to contain '$needle'" >&2
        printf "%s\n" "$OUTPUT" >&2
        exit 1
    fi
}

assert_contains "Restaurant Management & Order Tracking System"
assert_contains "Veggie Burger"
assert_contains "Payment received via Credit Card (****-****-****-4444). Total: \$17.47"
assert_contains "Order queued for the kitchen!"
assert_contains "Admin login successful!"
assert_contains "Added 'Tiramisu' as Food #17 (\$5.99, stock: 12)."
assert_contains "Served Order #1 -> Table 5: 2 x Burger"
assert_contains "Total Amount: \$17.47"
assert_contains "Card Revenue : \$17.47 (1 tx)"
assert_contains "Goodbye! Cleaning up resources..."

echo "  [PASS] End-to-end CLI smoke test"
