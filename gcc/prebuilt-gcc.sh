#! /bin/sh
# Prepare gcc/ of a build with --with-prebuilt-gcc-build=DIR: check that the
# compiler of DIR is the one that this tree would build, then take its
# programs and generated headers.  DIR is only read.  Run by gcc/Makefile in
# the gcc/ directory of the new build.

# This file is part of GCC.

# GCC is free software; you can redistribute it and/or modify it under
# the terms of the GNU General Public License as published by the Free
# Software Foundation; either version 3, or (at your option) any later
# version.

# GCC is distributed in the hope that it will be useful, but WITHOUT ANY
# WARRANTY; without even the implied warranty of MERCHANTABILITY or
# FITNESS FOR A PARTICULAR PURPOSE.  See the GNU General Public License
# for more details.

# You should have received a copy of the GNU General Public License
# along with GCC; see the file COPYING3.  If not see
# <http://www.gnu.org/licenses/>.

# Usage: prebuilt-gcc.sh DIR FLAGS SRCDIR BUILD_OBJDIR HEADERS PROGRAMS

set -e
set -f
unset CDPATH

dir=$1
flags=" $2 "
srcdir=$3
build_objdir=$4
headers=$5
programs=$6

tmp=prebuilt-gcc.tmp
rm -rf $tmp
mkdir $tmp
trap 'rm -rf $tmp' 0
trap 'exit 1' 1 2 15

fail ()
{
  echo "error: --with-prebuilt-gcc-build=$dir: $*" >&2
  exit 1
}

# The value of the variable $2 in the Makefile of the directory $1.
var ()
{
  sed -n "s/^$2 *= *//p" "$1/Makefile" | sed 1q
}

for f in Makefile auto-host.h configargs.h specs xgcc cc1; do
  test -f "$dir/gcc/$f" || fail "no gcc/$f; run 'make all-gcc' there"
done

# The sources of the compiler must be those that DIR was built from.
their_srcdir=`var "$dir/gcc" srcdir`
own_srcdir=`var . srcdir`
their_top=`cd "$dir/gcc" && cd "$their_srcdir/.." && pwd -P` \
  || fail "its source directory $their_srcdir does not exist any more"
top=`cd "$srcdir/.." && pwd -P`

# Print the source files of the compiler below the current directory.
sources ()
{
  find gcc include libcpp libcody libiberty libdecnumber libbacktrace \
    \( -name testsuite -o -name po -o -name doc -o -name 'ChangeLog*' \
       -o -name '.?*' -o -name '*~' -o -name '*.orig' -o -name '*.rej' \
       -o -name __pycache__ -o -name '*.pyc' -o -name cstamp-h.in \) -prune \
    -o -type f "$@" -print
}

# The newest program, because a change of the driver alone does not relink
# cc1.
newest=`cd "$dir/gcc" && ls -t xgcc cc1 cc1plus cc1obj cc1objplus f951 lto1 \
	  collect2 2>/dev/null | sed 1q`
changed=`cd "$their_top" && sources -newer "$dir/gcc/$newest" | sed 1q`
# make relinks nothing after a change of a file that no program of DIR depends
# on, such as a header of another target.
test -z "$changed" \
  || fail "$their_top/$changed is newer than its compiler; run 'make all-gcc'" \
	  "in $dir, and if that builds nothing, 'touch $dir/gcc/xgcc'"
if test "$top" != "$their_top"; then
  (cd "$their_top" && sources | xargs cksum) | LC_ALL=C sort -k 3 > $tmp/their
  (cd "$top" && sources | xargs cksum) | LC_ALL=C sort -k 3 > $tmp/own
  changed=`diff $tmp/their $tmp/own | sed -n 's/^[<>] [0-9]* [0-9]* //p' | sed 1q`
  test -z "$changed" \
    || fail "$changed differs between its source $their_top and $top"
fi

# The languages of this build are a part of those of DIR.
their_languages=" `var "$dir/gcc" CONFIG_LANGUAGES` "
for l in `var . CONFIG_LANGUAGES`; do
  case $their_languages in
    *" $l "*) ;;
    *) fail "it was not configured for the language $l" ;;
  esac
done

# The configuration of the compiler.  Triples are not compared, only what
# configure made of them.
for v in host tm_file_list tm_include_list tm_p_include_list xm_file_list \
	 xm_include_list xm_defines tmake_file md_file out_file \
	 extra_modes_file extra_opt_files; do
  a=`var "$dir/gcc" $v | sed "s|$their_srcdir/|S/|g"`
  b=`var . $v | sed "s|$own_srcdir/|S/|g"`
  test "$a" = "$b" || fail "$v of gcc/Makefile differs: '$a' there, '$b' here"
done

thread_model ()
{
  sed -n 's/.*thread_model\[\] = "\(.*\)";.*/\1/p' "$1"
}
a=`thread_model "$dir/gcc/configargs.h"`
b=`thread_model configargs.h`
test "$a" = "$b" || fail "the thread model is $a there, $b here"

# Macros that depend on the SDK or the name of the target only.
auto_host ()
{
  sed -e '/HAVE_SYS_SDT_H/d' -e '/HAVE_AS_DWARF2_DEBUG_LINE/d' \
      -e '/PLUGIN_LD_SUFFIX/d' "$1"
}
auto_host "$dir/gcc/auto-host.h" > $tmp/their
auto_host auto-host.h > $tmp/own
cmp -s $tmp/their $tmp/own \
  || fail "auto-host.h differs:" \
	  "`diff $tmp/their $tmp/own | sed -n 's/^[<>] //p' | sed 4q`"

# tm_defines and configure_default_options may differ where an option of
# --with-prebuilt-gcc-flags does the same.
need=
their_defines=
their_versions=
for w in `var "$dir/gcc" tm_defines`; do
  case $w in
    DEF_MIN_OSX_VERSION=* | DARWIN_DEFAULT_PLATFORM_*)
      their_versions="$their_versions $w" ;;
    DEF_LD64=*) ;;
    *) their_defines="$their_defines $w" ;;
  esac
done
own_defines=
own_versions=
for w in `var . tm_defines`; do
  case $w in
    DEF_MIN_OSX_VERSION=* | DARWIN_DEFAULT_PLATFORM_*)
      own_versions="$own_versions $w" ;;
    DEF_LD64=*) ;;
    DARWIN_ARM64_32=1)
      # The arm64 compiler also compiles for arm64_32, see the check of the
      # ABI below.
      case "$their_defines " in
	*" $w "*) own_defines="$own_defines $w" ;;
      esac ;;
    *) own_defines="$own_defines $w" ;;
  esac
done
test "$their_defines" = "$own_defines" \
  || fail "tm_defines differs: '$their_defines' there, '$own_defines' here"
# DEF_LD64 counts only if configure did not find the version of ld.
ld64 ()
{
  var "$1" tm_defines | tr ' ' '\n' | sed -n '/^DEF_LD64=/p'
}
grep '#define LD64_VERSION' auto-host.h > /dev/null \
  || test "`ld64 "$dir/gcc"`" = "`ld64 .`" \
  || fail "DEF_LD64 differs and the version of ld is unknown"

# Whether this build is for arm64_32.  The flags must select the same ABI,
# which the arm64 compiler does not do by default.
ilp32=no
# Whether the compiler of DIR is the arm64 compiler.  It uses apple-s4 for
# arm64_32 and not the CPU that it was configured with.
their_arm64=no
case `var . tm_file_list` in
  *config/aarch64/darwin.h*)
    case " `var "$dir/gcc" tm_defines` " in
      *" DARWIN_ARM64_32=1 "*) ;;
      *) their_arm64=yes ;;
    esac
    case " `var . tm_defines` " in *" DARWIN_ARM64_32=1 "*) ilp32=yes ;; esac
    "$dir/gcc/xgcc" -B"$dir/gcc/" $flags -E -dM -x c /dev/null \
      > $tmp/macros || fail "its compiler does not accept the flags"
    flags_ilp32=no
    grep '^#define __ILP32__ ' $tmp/macros > /dev/null && flags_ilp32=yes
    case $ilp32,$flags_ilp32 in
      yes,no) fail "this build is for arm64_32; pass" \
		   "--with-prebuilt-gcc-flags with: -arch arm64_32" ;;
      no,yes) fail "the flags select arm64_32, but this build is for arm64" ;;
    esac ;;
esac
if test "$their_versions" != "$own_versions"; then
  case $flags in
    *-version-min=* | *" -mtargetos="*) ;;
    *) need=" -m<os>-version-min=<version>" ;;
  esac
fi

# Lines of the form name=value.
default_options ()
{
  sed -n '/configure_default_options\[\]/p' "$1" | tr '{' '\n' \
    | sed -n 's/^ *"\([^"]*\)", "\([^"]*\)".*/\1=\2/p'
}
their_options=" `default_options "$dir/gcc/configargs.h" | tr '\n' ' '` "
own_options=" `default_options configargs.h | tr '\n' ' '` "
# Whether the flags have an option that starts with $1.
has ()
{
  case $flags in
    *" $1"*) return 0 ;;
  esac
  return 1
}
machine=
case `var . tm_file_list` in
  *config/aarch64/*) machine=aarch64 ;;
  *config/i386/*) machine=i386 ;;
  *config/arm/*) machine=arm ;;
esac
for o in $own_options; do
  name=${o%%=*}
  value=${o#*=}
  # The CPU of an arm64_32 build, whatever the arm64 compiler was configured
  # with.  From watchOS 26 on, the driver selects apple-s6 in both.
  case $ilp32,$their_arm64,$name,$own_options in
    yes,yes,cpu,*" arch="*) ;;
    yes,yes,cpu,*)
      case $value in apple-s4) continue ;; esac
      "$dir/gcc/xgcc" -B"$dir/gcc/" $flags -'###' -E -x c /dev/null \
	> $tmp/cc1 2>&1 || fail "its compiler does not accept the flags"
      case $flags in
	*" -march="* | *" -mcpu=$value "*) ;;
	*" -mcpu="*) need="$need -mcpu=$value" ;;
	*) grep 'mcpu=apple-s6' $tmp/cc1 > /dev/null \
	     || need="$need -mcpu=$value" ;;
      esac
      continue ;;
  esac
  case $their_options in *" $o "*) continue ;; esac
  case $name in
    mode) want=-m$value ;;
    float) want=-mfloat-abi=$value ;;
    cpu)
      case $machine in
	# The CPU of x86 only selects the tuning.
	i386) want=-mtune=$value ;;
	*)
	  # Not used when there is a default architecture.
	  case $own_options in *" arch="*) continue ;; esac
	  want=-mcpu=$value ;;
      esac ;;
    arch | tune | fpu | abi) want=-m$name=$value ;;
    *) fail "the default --with-$name differs" ;;
  esac
  case $flags in
    *" $want "*) ;;
    *) need="$need $want" ;;
  esac
done
# Defaults that only DIR has.  The driver applies them unless an option in the
# flags, or the default CPU of this build, comes first: see
# OPTION_DEFAULT_SPECS.
for o in $their_options; do
  name=${o%%=*}
  case $own_options in *" $name="*) continue ;; esac
  own_cpu=`default_options configargs.h | sed -n 's/^cpu=//p'`
  case $machine,$name in
    aarch64,arch | arm,arch)
      # The default CPU of this build would not be used.  The CPU of an Apple
      # arm64 platform depends on the platform and its version.
      has -mcpu= || has -march= && continue
      case $machine in
	arm) need="$need -mcpu=${own_cpu:-<cpu>}" ;;
	*) need="$need -mcpu=<CPU of the target platform>" ;;
      esac ;;
    aarch64,tune)
      # -mcpu, also the default of this build, comes before it.
      has -mcpu= || has -mtune= && continue
      case $own_cpu,$own_options in
	,* | *" arch="*) ;;
	*) has -march= || continue ;;
      esac
      need="$need -mtune=<CPU of the target platform>" ;;
    arm,tune)
      has -mcpu= || has -mtune= && continue
      need="$need -mtune=${own_cpu:-<cpu>}" ;;
    i386,tune)
      has -mtune= || has -mcpu= || has -march= && continue
      need="$need -mtune=${own_cpu:-<cpu>}" ;;
    i386,arch)
      has -march= && continue
      need="$need -march=<architecture>" ;;
    *)
      fail "its compiler has a default --with-$name that options cannot undo" ;;
  esac
done
a=`var "$dir/gcc" target_cpu_default`
b=`var . target_cpu_default`
if test "$a" != "$b"; then
  case $own_options in
    *" cpu="*) ;;
    *) fail "target_cpu_default differs: '$a' there, '$b' here" ;;
  esac
fi
test -z "$need" \
  || fail "its compiler has other defaults; pass" \
	  "--with-prebuilt-gcc-flags with:$need"

# Copy $1 to $2 if it is not the same, keeping the time stamp.
update ()
{
  if cmp -s "$1" "$2"; then :; else
    rm -f "$2"
    cp -p "$1" "$2"
    chmod u+w "$2"
  fi
}

# The programs are scripts that run those of DIR.  Unlike a symbolic link,
# nothing that writes to such a file can reach DIR.
for p in $programs; do
  test -f "$dir/gcc/$p" || continue
  printf '#! /bin/sh\nexec "%s" "$@"\n' "$dir/gcc/$p" > $tmp/program
  chmod +x $tmp/program
  if cmp -s $tmp/program $p; then :; else
    rm -f $p
    mv $tmp/program $p
  fi
done
update "$dir/gcc/specs" specs
for h in $headers; do
  test -f "$dir/gcc/$h" || fail "no gcc/$h; run 'make all-gcc' there"
  update "$dir/gcc/$h" $h
done

# fixinc.sh runs in its directory, so it needs a copy.
fixincludes=$dir/`var "$dir/gcc" build_subdir`/fixincludes
if test -f "$fixincludes/fixinc.sh"; then
  if cmp -s "$fixincludes/fixinc.sh" "$build_objdir/fixincludes/fixinc.sh" \
     && cmp -s "$fixincludes/fixincl" "$build_objdir/fixincludes/fixincl"; then
    :
  else
    rm -rf "$build_objdir/fixincludes"
    test -d "$build_objdir" || mkdir "$build_objdir"
    cp -Rp "$fixincludes" "$build_objdir/fixincludes"
    chmod -R u+w "$build_objdir/fixincludes"
  fi
fi
