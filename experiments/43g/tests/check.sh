#!/bin/sh
# SPDX-License-Identifier: MIT
set -eu
cd "$(dirname "$0")"
d=$(mktemp -d)
trap 'rm -f "$d/session-test" "$d/rows" "$d/rows.c" "$d/fixture.c"; rmdir "$d"' EXIT
rustc --edition 2021 -Dwarnings --test ../session.rs -o "$d/session-test"
"$d/session-test"
python3 -IB fixture.py > "$d/fixture.c"
cat > "$d/rows.c" <<'C'
#include <assert.h>
#include <stdbool.h>
#include <string.h>
C
sed -n '/^static bool$/N; /static bool\nwants_row(/,/^}/p' "$d/fixture.c" >> "$d/rows.c"
cat >> "$d/rows.c" <<'C'
int main(void) {
    for (int i=0; i<4; ++i) assert(wants_row('I',"GLI")==(i<3));
    for (int i=0; i<4; ++i) assert(wants_row('I',"UI")==(i<3));
    for (int i=0; i<13; ++i) assert(wants_row('E',"UI")==(i<12));
    assert(!wants_row('I',"UNKNOWN"));
}
C
"${CC:-cc}" -std=c11 -O2 -Wall -Wextra -Werror "$d/rows.c" -o "$d/rows"
"$d/rows"
echo "PASS GLI and UI log limits are independent"
