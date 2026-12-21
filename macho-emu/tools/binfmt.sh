#!/usr/bin/env bash
# Registers macho-emu with the Linux kernel (binfmt_misc), so that Mach-O programs start directly.
# See "Run Mach-O files directly" in README.md.

usage() {
  cat <<USAGE
usage: tools/binfmt.sh [-n] [-F] [-i INTERPRETER] register | unregister | status | conf

  register    add the entries to $MNT/register (needs root)
  unregister  remove them (needs root)
  status      show which of them are registered
  conf        print the entries as a file for /etc/binfmt.d/ (systemd-binfmt)

  -n          print what would be done, change nothing
  -F          fix-binary: the kernel opens the interpreter at registration, so that it also works in
              chroots and mount namespaces; a rebuilt emu-binfmt is used only after unregister and register
  -i PATH     the interpreter, default: emu-binfmt next to the Makefile of macho-emu
USAGE
  exit 2
}

MNT=/proc/sys/fs/binfmt_misc
dry=0
flags=PO
dir=$(cd "$(dirname "$0")/.." && pwd -P)
interp=$dir/emu-binfmt

while getopts nFi:h opt; do
  case $opt in
    n) dry=1;;
    F) flags=POF;;
    i) interp=$OPTARG;;
    *) usage;;
  esac
done
shift $((OPTIND - 1))
[ $# -eq 1 ] || usage
cmd=$1

# Thin and universal files by their first bytes, as they are on disk (the kernel matches the file
# contents, not the byte order of the host):
#   cffaedfe ?? 000001   MH_MAGIC_64, cputype x86_64 (0x01000007) or arm64 (0x0100000c)
#   cefaedfe 0c 0000 ??  MH_MAGIC, cputype arm (0x0c) or arm64_32 (0x0200000c)
#   cafebabe|f 000000 NN FAT_MAGIC or FAT_MAGIC_64 with at most 31 architectures. A Java class file
#                        also starts with cafebabe, then a minor and a major version (at least 45 =
#                        0x2d), so the mask on the last byte of the architecture count (0xe0) leaves out
#                        every class file.
# The entries are NAME:MAGIC:MASK (the kernel reads \xHH in both). The byte that a mask ignores is 00.
entries() {
  cat <<ENTRIES
macho-emu-64:\xcf\xfa\xed\xfe\x00\x00\x00\x01:\xff\xff\xff\xff\x00\xff\xff\xff
macho-emu-32:\xce\xfa\xed\xfe\x0c\x00\x00\x00:\xff\xff\xff\xff\xff\xff\xff\x00
macho-emu-fat:\xca\xfe\xba\xbe\x00\x00\x00\x00:\xff\xff\xff\xfe\xff\xff\xff\xe0
ENTRIES
}

line() { # NAME MAGIC MASK
  printf ':%s:M::%s:%s:%s:%s\n' "$1" "$2" "$3" "$interp" "$flags"
}

each_entry() { # calls "$1" NAME MAGIC MASK for each entry
  local n m k
  entries | while IFS=: read -r n m k; do
    "$1" "$n" "$m" "$k"
  done
}

run() { # print the command in dry mode, else run it
  if [ $dry = 1 ]; then
    echo "would run: $*"
  else
    "$@"
  fi
}

write_register() { # NAME MAGIC MASK
  local l
  l=$(line "$1" "$2" "$3")

  if [ $dry = 1 ]; then
    echo "would write to $MNT/register: $l"
    return
  fi

  printf '%s\n' "$l" > "$MNT/register" || { echo "binfmt.sh: cannot register $1" >&2; return 1; }
  echo "registered $1"
}

remove() { # NAME
  if [ ! -e "$MNT/$1" ]; then
    echo "$1: not registered"
  elif [ $dry = 1 ]; then
    echo "would write -1 to $MNT/$1"
  else
    echo -1 > "$MNT/$1" && echo "removed $1"
  fi
}

show() { # NAME
  if [ -e "$MNT/$1" ]; then
    echo "$1: $(sed -n 's/^\(enabled\|disabled\)$/\1/p' "$MNT/$1" | head -n 1), $(sed -n 's/^interpreter //p' "$MNT/$1"), flags: $(sed -n 's/^flags: //p' "$MNT/$1")"
  else
    echo "$1: not registered"
  fi
}

case $cmd in
  register)
    case $interp in
      *:* | *'
'*) echo "binfmt.sh: the interpreter path must not contain ':' or a newline: $interp" >&2; exit 1;;
    esac
    case $interp in /*) ;; *) echo "binfmt.sh: the interpreter path must be absolute: $interp" >&2; exit 1;; esac
    [ -x "$interp" ] || { echo "binfmt.sh: $interp is missing: run make loader in $dir" >&2; exit 1; }

    if [ ! -e "$MNT/register" ]; then
      run mount -t binfmt_misc binfmt_misc "$MNT" || exit 1
    fi

    if [ $dry = 0 ] && [ "$(id -u)" != 0 ]; then
      echo "binfmt.sh: registering needs root (use -n to see what it would do)" >&2
      exit 1
    fi

    # Registered entries stay as they are: remove them first, so that a changed interpreter or
    # flag takes effect.
    for n in $(entries | cut -d: -f1); do
      [ ! -e "$MNT/$n" ] || remove "$n"
    done

    each_entry write_register;;
  unregister)
    if [ $dry = 0 ] && [ "$(id -u)" != 0 ]; then
      echo "binfmt.sh: unregistering needs root (use -n to see what it would do)" >&2
      exit 1
    fi

    for n in $(entries | cut -d: -f1); do remove "$n"; done;;
  status)
    if [ ! -e "$MNT/status" ]; then
      echo "binfmt_misc is not mounted at $MNT (mount -t binfmt_misc binfmt_misc $MNT, as root)"
      exit 1
    fi

    echo "binfmt_misc: $(cat "$MNT/status")"
    for n in $(entries | cut -d: -f1); do show "$n"; done;;
  conf)
    each_entry_line() { line "$1" "$2" "$3"; }
    each_entry each_entry_line;;
  *) usage;;
esac
