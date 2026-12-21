# Sourced by build.sh when ZLIB=1: build zlib as /usr/lib/libz.1.dylib. The sources are the zlib/ directory of
# the GCC tree (G) when it exists, else zlib 1.3.1 from the fossils of zlib.net, checked against its SHA-256.
# It uses the variables and functions of build.sh: O, CF, G, TMPDIR, par, wait_jobs, dylib_link, run.
step "zlib (ZLIB=1)"
ZV=1.3.1
ZSUM=9a93b2b7dfdac77ceba5a558a580e74667dd6fede4585b91eefb60f03b72df23
if [ -f "$G/zlib/zlib.h" ] && grep -q "ZLIB_VERSION \"$ZV\"" "$G/zlib/zlib.h"; then
  ZSRC=$G/zlib
else
  ZSRC=$TMPDIR/zlib-$ZV
  if [ ! -f "$ZSRC/zlib.h" ]; then
    echo "Fetching zlib $ZV into $ZSRC" >&2
    curl -fsSL -o "$TMPDIR/zlib-$ZV.tar.gz" "https://zlib.net/fossils/zlib-$ZV.tar.gz"
    [ "$(sha256sum "$TMPDIR/zlib-$ZV.tar.gz" 2>/dev/null | cut -d' ' -f1 || shasum -a 256 "$TMPDIR/zlib-$ZV.tar.gz" | cut -d' ' -f1)" = "$ZSUM" ] || {
      echo "build.sh: zlib-$ZV.tar.gz has the wrong checksum" >&2
      exit 1
    }
    tar -xzf "$TMPDIR/zlib-$ZV.tar.gz" -C "$TMPDIR"
  fi
fi
mkdir -p "$O/zobj"
for f in adler32 compress crc32 deflate gzclose gzlib gzread gzwrite infback inffast inflate inftrees trees uncompr zutil; do
  par clang $CF -w -DHAVE_UNISTD_H -DHAVE_STDARG_H -I"$ZSRC" -c "$ZSRC/$f.c" -o "$O/zobj/$f.o"
done
wait_jobs
SDKROOT=$SDK run "$LD" -arch "$EMU_ARCH" -dylib -install_name /usr/lib/libz.1.dylib -current_version 1.3.1 -compatibility_version 1.0.0 \
  $EMU_LD_MIN "$EMU_VER" $EMU_LD_SDK -syslibroot "$SDK" "$O"/zobj/*.o "$O/libhelpers.a" -lSystem -o "$O/libz.1.dylib" 2>&1 | grep -v "directory not found for option '-F" || true
[ -f "$O/libz.1.dylib" ] || {
  echo "build.sh: cannot link libz.1.dylib" >&2
  exit 1
}
