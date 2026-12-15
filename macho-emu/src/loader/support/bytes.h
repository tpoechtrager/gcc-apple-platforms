#pragma once
#include <cstdarg>
#include <cstdint>
#include <cstdio>
#include <cstring>
#include <memory>
#include <sys/mman.h>
#include <unistd.h>
#include <stdexcept>
#include <string>
#include <unordered_map>
#include <vector>

#include "error.h"

// The bytes of a file or of a buffer. Either owned (a vector) or a read-only view of a file mapping
// (MAP_PRIVATE, shared by the copies; a slice of a fat file is a view with an offset). FD and OFF
// tell where a view comes from.
struct FileMap {
  int fd = -1;
  void* base = MAP_FAILED;
  size_t len = 0;

  ~FileMap() {
    if (base != MAP_FAILED) {
      munmap(base, len);
    }

    if (fd >= 0) {
      close(fd);
    }
  }
};

class Bytes {
  std::vector<uint8_t> v;
  std::shared_ptr<FileMap> m;
  const uint8_t* p = nullptr;
  size_t n = 0;

public:
  Bytes() {}

  explicit Bytes(size_t k) : v(k) {}

  Bytes(const uint8_t* a, const uint8_t* b) : v(a, b) {}

  static Bytes view(std::shared_ptr<FileMap> fm, size_t off, size_t len) {
    Bytes b;
    b.m = fm;
    b.p = (const uint8_t*)fm->base + off;
    b.n = len;
    return b;
  }

  Bytes slice(size_t off, size_t len) const {
    if (!m) {
      return Bytes(data() + off, data() + off + len);
    }

    Bytes b = *this;
    b.p += off;
    b.n = len;
    return b;
  }

  bool mapped() const {
    return (bool)m;
  }

  int fd() const {
    return m ? m->fd : -1;
  }

  size_t fileOff() const {
    return m ? (size_t)(p - (const uint8_t*)m->base) : 0;
  }

  const uint8_t* data() const {
    return m ? p : v.data();
  }

  // Writing to a slice must leave the file mapping and sibling slices intact.
  uint8_t* mutableData() {
    own();
    return v.data();
  }

  size_t size() const {
    return m ? n : v.size();
  }

  bool empty() const {
    return size() == 0;
  }

  const uint8_t& operator[](size_t i) const {
    return data()[i];
  }

  const uint8_t* begin() const {
    return data();
  }

  const uint8_t* end() const {
    return data() + size();
  }

  void push_back(uint8_t c) {
    own();
    v.push_back(c);
  }

  void resize(size_t k, uint8_t val = 0) {
    own();
    v.resize(k, val);
  }

  void assign(const uint8_t* a, const uint8_t* b) {
    m.reset();
    v.assign(a, b);
  }

  void insert(const uint8_t*, const uint8_t* a, const uint8_t* b) {
    own();
    v.insert(v.end(), a, b);
  } // append only

  bool operator==(const Bytes& o) const {
    return size() == o.size() && !memcmp(data(), o.data(), size());
  }

  void own() {
    if (m) {
      v.assign(p, p + n);
      m.reset();
    }
  }
};

typedef std::unordered_map<std::string, uint64_t> SymMap;

// Little endian reads at OFF; a read past the end is a damaged file.
template <class T> inline T get(const Bytes& d, uint64_t off) {
  if (off > d.size() || sizeof(T) > d.size() - off) {
    throw Fail(EXIT_BAD_IMAGE, "truncated Mach-O file");
  }

  T v;
  memcpy(&v, d.data() + off, sizeof(T));
  return v;
}

template <class T> inline void put(uint8_t* p, T v) {
  memcpy(p, &v, sizeof(T));
}

// Append the N-byte word V (4 or 8).
inline void pushWord(Bytes& b, uint64_t v, int n) {
  for (int i = 0; i < n; i++) {
    b.push_back((uint8_t)(v >> (8 * i)));
  }
}

// A host block of SIZE bytes (anonymous, private): the pages of the file D at OFF..OFF+FILESIZE
// mapped into it (copy on write), the rest zero. Null when D is not a file mapping or OFF is not
// host page aligned.
uint8_t* hostBlock(const Bytes& d, uint64_t off, uint64_t filesize, uint64_t size);
std::string cstrAt(const Bytes& d, uint64_t off); // NUL terminated string in D
uint64_t uleb(const Bytes& d, uint64_t& i);
int64_t sleb(const Bytes& d, uint64_t& i);
