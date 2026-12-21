#!/usr/bin/env bash
# Checks the magic and mask of tools/binfmt.sh the way the kernel applies them (the first bytes of the
# file ANDed with the mask must equal the magic): generated headers, then the files named as arguments
# (expected: "match" for Mach-O files, "none" for others, as NAME=match|none).
# usage: tests/binfmt-magic.sh [FILE=match|none ...]
B=$(cd "$(dirname "$0")/.." && pwd)
fail=0

bytes() { printf '%s' "$1" | sed 's/\\x/ /g'; }

# prints the names of the entries that match the first 8 bytes HEX (e.g. "cf fa ed fe 07 00 00 01")
matches() {
  local hex=($1) line name magic mask i ok m k
  while IFS=: read -r _ name _ _ magic mask _; do
    magic=($(bytes "$magic")); mask=($(bytes "$mask")); ok=1
    for i in 0 1 2 3 4 5 6 7; do
      m=$((16#${magic[i]})); k=$((16#${mask[i]}))
      [ $(( 16#${hex[i]:-0} & k )) -eq $(( m & k )) ] || ok=0
    done
    [ $ok = 1 ] && printf '%s ' "$name"
  done < <("$B/tools/binfmt.sh" -i /x conf)
  echo
}

check() { # DESCRIPTION HEX EXPECTED-ENTRY|none
  local got
  got=$(matches "$2" | sed 's/ *$//')
  [ -z "$got" ] && got=none

  if [ "$got" = "$3" ]; then
    echo "ok   $1: $got"
  else
    echo "FAIL $1: $got (expected $3)"; fail=$((fail + 1))
  fi
}

check "x86_64"                 "cf fa ed fe 07 00 00 01" macho-emu-64
check "arm64"                  "cf fa ed fe 0c 00 00 01" macho-emu-64
check "arm"                    "ce fa ed fe 0c 00 00 00" macho-emu-32
check "arm64_32"               "ce fa ed fe 0c 00 00 02" macho-emu-32
check "i386"                   "ce fa ed fe 07 00 00 00" none
check "ppc (big endian)"       "fe ed fa ce 00 00 00 12" none
check "fat, 1 architecture"    "ca fe ba be 00 00 00 01" macho-emu-fat
check "fat, 2 architectures"   "ca fe ba be 00 00 00 02" macho-emu-fat
check "fat, 31 architectures"  "ca fe ba be 00 00 00 1f" macho-emu-fat
check "fat64, 2 architectures" "ca fe ba bf 00 00 00 02" macho-emu-fat
check "Java 1.1 (major 45)"    "ca fe ba be 00 03 00 2d" none
check "Java 8 (major 52)"      "ca fe ba be 00 00 00 34" none
check "Java 21 (major 65)"     "ca fe ba be 00 00 00 41" none
check "Java 26 (major 70)"     "ca fe ba be 00 00 00 46" none
check "Java preview"           "ca fe ba be ff ff 00 46" none
check "ELF"                    "7f 45 4c 46 02 01 01 00" none
check "script"                 "23 21 2f 62 69 6e 2f 73" none
check "PE"                     "4d 5a 90 00 03 00 00 00" none

for a in "$@"; do
  f=${a%=*}; want=${a##*=}
  hex=$(od -An -tx1 -N8 "$f" | tr -s ' \n' ' ' | sed 's/^ //')
  got=$(matches "$hex" | sed 's/ *$//')
  [ -z "$got" ] && got=none
  case $want in
    match) [ "$got" != none ] && r=ok || r=FAIL;;
    *) [ "$got" = none ] && r=ok || r=FAIL;;
  esac
  echo "$r   $f: $got"
  [ $r = FAIL ] && fail=$((fail + 1))
done

[ $fail = 0 ] && echo "binfmt-magic: all passed" || echo "binfmt-magic: $fail failed"
exit $((fail > 0))
