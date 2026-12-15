#include "error.h"
#include <cstdarg>

std::string fmt(const char* f, ...) {
  va_list ap, ap2;
  va_start(ap, f);
  va_copy(ap2, ap);
  int n = vsnprintf(nullptr, 0, f, ap);
  va_end(ap);
  std::string s(n > 0 ? n : 0, '\0');

  if (n > 0) {
    vsnprintf(&s[0], n + 1, f, ap2);
  }

  va_end(ap2);
  return s;
}
