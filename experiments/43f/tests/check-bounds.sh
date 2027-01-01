#!/bin/sh
# Exercise the actual functions in the source diff without a device or the iOS SDK.
set -eu
cd "$(dirname "$0")"
work=$(mktemp -d)
trap 'rm -f "$work/damage.inc" "$work/bounds"; rmdir "$work"' EXIT
awk '
  /^\+\/\* SPDX-License-Identifier: MIT/ { candidate=1; line=substr($0,2); next }
  candidate && /^\+ \* Copy back a conservative union/ { active=1; print line }
  { candidate=0 }
  active && /^\+/ { print substr($0,2) }
  active && /^\+k2_track_write\(/ { last=1 }
  active && last && /^\+\}$/ { complete++; active=last=0 }
  END { if (complete!=1) exit 1 }
' ../mesa/43f-driver.patch > "$work/damage.inc"
"${CC:-cc}" -std=c11 -O2 -Wall -Wextra -Werror -I"$work" bounds.c -o "$work/bounds"
"$work/bounds"
