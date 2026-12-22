#!/usr/bin/env bash
set -euo pipefail
cd "$(dirname "$0")/.."
tmp=$(mktemp -d)
trap 'rm -rf "$tmp"' EXIT
mkdir -p "$tmp/card/sub"
touch "$tmp/card"/{a,b,c,d,e}
printf '%080d' 0 | tr '0' A > "$tmp/card/sub/log"
printf 'B\001\n' >> "$tmp/card/sub/log"
cc -std=gnu17 -Wall -Wextra -Werror -Imain -I../../components/input -I../../components/furi_hal \
    '-DBOARD_INCLUDE="boards/board_m5stack_cardputer_adv.h"' \
    main/keys.c main/browser.c tests/test.c -o "$tmp/test"
"$tmp/test" "$tmp/card"
