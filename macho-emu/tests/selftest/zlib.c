// A program that links /usr/lib/libz.1.dylib (built into the runtime directory with ZLIB=1): compress and
// uncompress, deflate and inflate as streams, a checksum and a gzip file. The exit code is the number of
// the first failed check.
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <unistd.h>
#include <zlib.h>

static int n;
#define CHECK(c)   \
  do {             \
    n++;           \
    if (!(c))      \
      return n;    \
  } while (0)

int main(void) {
  static char text[20000], back[20000];
  static unsigned char packed[30000];

  for (int i = 0; i < (int)sizeof text; i++)
    text[i] = "the quick brown fox jumps over the lazy dog "[i % 44];

  uLongf plen = sizeof packed;
  CHECK(compress2(packed, &plen, (const Bytef*)text, sizeof text, 6) == Z_OK && plen < 600);
  uLongf blen = sizeof back;
  CHECK(uncompress((Bytef*)back, &blen, packed, plen) == Z_OK && blen == sizeof text && !memcmp(back, text, blen));
  CHECK(crc32(0, (const Bytef*)"123456789", 9) == 0xcbf43926u);
  CHECK(adler32(1, (const Bytef*)"Wikipedia", 9) == 0x11E60398u);

  z_stream d;
  memset(&d, 0, sizeof d);
  CHECK(deflateInit2(&d, 9, Z_DEFLATED, 31, 8, Z_DEFAULT_STRATEGY) == Z_OK); // a gzip stream
  d.next_in = (Bytef*)text;
  d.avail_in = sizeof text;
  d.next_out = packed;
  d.avail_out = sizeof packed;
  CHECK(deflate(&d, Z_FINISH) == Z_STREAM_END);
  uLong glen = d.total_out;
  deflateEnd(&d);
  CHECK(packed[0] == 0x1f && packed[1] == 0x8b);

  z_stream s;
  memset(&s, 0, sizeof s);
  CHECK(inflateInit2(&s, 31) == Z_OK);
  s.next_in = packed;
  s.avail_in = (uInt)glen;
  memset(back, 0, sizeof back);
  s.next_out = (Bytef*)back;
  s.avail_out = sizeof back;
  CHECK(inflate(&s, Z_FINISH) == Z_STREAM_END && s.total_out == sizeof text && !memcmp(back, text, sizeof text));
  inflateEnd(&s);

  char path[] = "/tmp/zlib-selftest-XXXXXX";
  int fd = mkstemp(path);
  CHECK(fd >= 0);
  close(fd);
  gzFile g = gzopen(path, "wb");
  CHECK(g && gzwrite(g, text, sizeof text) == (int)sizeof text && gzclose(g) == Z_OK);
  g = gzopen(path, "rb");
  memset(back, 0, sizeof back);
  CHECK(g && gzread(g, back, sizeof back) == (int)sizeof text && !memcmp(back, text, sizeof text));
  gzclose(g);
  unlink(path);

  CHECK(strcmp(zlibVersion(), "1.3.1") == 0);
  return 0;
}
