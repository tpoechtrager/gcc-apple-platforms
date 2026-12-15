#include "path.h"
#include <vector>
#include <unistd.h>
#ifdef __APPLE__
#include <mach-o/dyld.h>
#include <climits>
#endif

std::string joinPath(const std::string& a, const std::string& b) {
  if (!b.empty() && b[0] == '/') {
    return b;
  }

  if (a.empty() || a.back() == '/') {
    return a + b;
  }

  return a + "/" + b;
}

std::string dirnameOf(const std::string& p) {
  size_t i = p.rfind('/');

  if (i == std::string::npos) {
    return "";
  }

  std::string d = p.substr(0, i + 1);

  while (d.size() > 1 && d.back() == '/') {
    d.pop_back(); // like os.path.dirname: keep the root
  }

  return d;
}

std::string selfExePath() {
#ifdef __APPLE__
  char buf[PATH_MAX], real[PATH_MAX];
  uint32_t size = sizeof buf;

  if (_NSGetExecutablePath(buf, &size) != 0 || !realpath(buf, real)) {
    return "";
  }

  return real;
#else
  char self[4096];
  ssize_t n = readlink("/proc/self/exe", self, sizeof self - 1);
  return n > 0 ? std::string(self, n) : std::string();
#endif
}

std::string abspath(const std::string& p) {
  std::string full = p;

  if (p.empty() || p[0] != '/') {
    char buf[4096];
    full = joinPath(getcwd(buf, sizeof buf) ? buf : "/", p);
  }

  std::vector<std::string> parts;
  size_t i = 0;

  while (i <= full.size()) {
    size_t j = full.find('/', i);

    if (j == std::string::npos) {
      j = full.size();
    }

    std::string c = full.substr(i, j - i);
    if (c == "..") {
      if (!parts.empty()) {
        parts.pop_back();
      }
    } else if (!c.empty() && c != ".") {
      parts.push_back(c);
    }

    i = j + 1;
  }

  std::string r;

  for (auto& c : parts) {
    r += "/" + c;
  }

  return r.empty() ? "/" : r;
}
