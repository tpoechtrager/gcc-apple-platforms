#!/usr/bin/env bash
# Starts Mach-O programs through the kernel's binfmt_misc, in a user namespace with its own binfmt_misc
# mount (needs Linux 6.7 or later and unprivileged user namespaces; skipped otherwise). Registers with
# tools/binfmt.sh, so the entries are the ones that the script writes. Builds a program for EMU_ARCH
# (default: the host's architecture) like selftest.sh.
# usage: tests/binfmt-run.sh [-F]   (-F: register with the flag F)
case $(uname -m) in x86_64) : "${EMU_ARCH:=x86_64}";; *) : "${EMU_ARCH:=arm64}";; esac
export EMU_ARCH
. "$(dirname "$0")/../env.sh"
OUT=${BINFMT_OUT:-$TMPDIR/binfmt-run-$EMU_ARCH}; mkdir -p "$OUT/bin"
OPTS=; [ "$1" = -F ] && OPTS=-F

if ! unshare -Urm sh -c 'mount -t binfmt_misc binfmt_misc /proc/sys/fs/binfmt_misc' 2> /dev/null; then
  echo "binfmt-run: skipped, no binfmt_misc in a user namespace"
  exit 0
fi

"$B/tests/clang-ref" -O2 -c "$B/tests/selftest/binfmt-args.c" -o "$OUT/args.o" &&
  "$B/tests/link-static" -o "$OUT/bin/args" "$OUT/args.o" || { echo "binfmt-run: cannot build the test program"; exit 1; }
rm -f "$OUT/bin/noread"; cp "$OUT/bin/args" "$OUT/bin/noread"
chmod 755 "$OUT/bin/args"; chmod 111 "$OUT/bin/noread"

# The user of the namespace is root, who reads every file: take that capability away for the unreadable one.
export FOO=bar B OUT OPTS
unshare -Urm bash -c '
  mount -t binfmt_misc binfmt_misc /proc/sys/fs/binfmt_misc
  "$B/tools/binfmt.sh" $OPTS register > /dev/null || exit 1
  cd "$OUT/bin"
  fail=0
  t() { # DESCRIPTION EXPECTED-OUTPUT-LINE ... (reads the output of the run from stdin)
    local d=$1 out; shift; out=$(cat)
    for want in "$@"; do
      printf "%s\n" "$out" | grep -qxF -- "$want" || { echo "FAIL $d: missing \"$want\""; fail=$((fail + 1)); }
    done
  }
  ./args 3 "a b" "" | t "relative path" "argc=4" "argv[0]=./args" "argv[2]=a b" "argv[3]=" "FOO=bar"
  [ "$(./args 3 > /dev/null; echo $?)" = 3 ] || { echo "FAIL exit status"; fail=$((fail + 1)); }
  PATH=$PWD:$PATH args 0 z | t "found in PATH" "argv[0]=args" "argv[2]=z"
  (exec -a custom ./args 0) | t "exec -a" "argv[0]=custom"
  setpriv --bounding-set=-dac_override,-dac_read_search ./noread 0 q | t "execute without read" "argv[0]=./noread" "argv[2]=q"
  [ "$(setpriv --bounding-set=-dac_override,-dac_read_search cat noread 2>&1 | head -c 4)" = "cat:" ] ||
    { echo "FAIL the unreadable file is readable"; fail=$((fail + 1)); }
  [ $fail = 0 ] && echo "binfmt-run: passed" || echo "binfmt-run: $fail failed"
  exit $((fail > 0))
'
