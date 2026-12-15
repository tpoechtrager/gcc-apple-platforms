#include "bytes.h"

std::string cstrAt(const Bytes& d, uint64_t off) {
  if (off > d.size()) {
    throw Fail(EXIT_BAD_IMAGE, "truncated Mach-O file");
  }

  const void* z = memchr(d.data() + off, 0, d.size() - off);
  if (!z) {
    throw Fail(EXIT_BAD_IMAGE, "truncated Mach-O file");
  }

  return std::string((const char*)d.data() + off, (const char*)z);
}

uint64_t uleb(const Bytes& d, uint64_t& i) {
  uint64_t v = 0;
  int s = 0;

  for (;;) {
    uint8_t b = get<uint8_t>(d, i++);

    if (s < 64) {
      v |= (uint64_t)(b & 0x7f) << s;
    }

    s += 7;
    if (!(b & 0x80)) {
      return v;
    }
  }
}

int64_t sleb(const Bytes& d, uint64_t& i) {
  int64_t v = 0;
  int s = 0;

  for (;;) {
    uint8_t b = get<uint8_t>(d, i++);

    if (s < 64) {
      v |= (int64_t)((uint64_t)(b & 0x7f) << s);
    }

    s += 7;
    if (!(b & 0x80)) {
      if ((b & 0x40) && s < 64) {
        v |= -((int64_t)1 << s);
      }

      return v;
    }
  }
}

// ---- Memory helpers ----
