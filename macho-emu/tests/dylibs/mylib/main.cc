#include <cstdio>
#include <cstring>
#include <stdexcept>
#include <string>

extern "C" {
int mylib_weak();
int mylib_tls(int);
void mylib_throw(const char *);
int mylib_call(int (*)(int), int);
unsigned mylib_images();
const char *mylib_image_name(unsigned);
}
inline int wvar = 2;
static int twice(int x) { return 2 * x; }
struct Early { Early() { std::printf("program init\n"); } } early;
int main() {
  std::printf("weak %d %d\n", mylib_weak(), wvar);
  std::printf("tls %d %d\n", mylib_tls(1), mylib_tls(2));
  try { mylib_throw("from the library"); } catch (const std::runtime_error &e) { std::printf("caught %s\n", e.what()); }
  std::printf("call %d\n", mylib_call(twice, 20));
  unsigned n = mylib_images();
  int main_ok = std::strstr(mylib_image_name(0), "main") != nullptr;
  int lib = 0, stdcxx = 0;
  for (unsigned i = 0; i < n; i++) {
    lib += std::strstr(mylib_image_name(i), "libmylib.dylib") != nullptr;
    stdcxx += std::strstr(mylib_image_name(i), "libstdc++") != nullptr;
  }
  std::printf("images %d main %d mylib %d libstdc++ %d\n", n >= 4, main_ok, lib, stdcxx);
  return 0;
}
