// Thread-local variables of the program next to the library's own (the exception globals of libstdc++).
#include <cstdio>
#include <stdexcept>
#include <string>

struct Counter { int n = 10; ~Counter() { std::printf("~Counter %d\n", n); } };
thread_local Counter counter;
thread_local int plain = 5;
thread_local std::string text = "tls string";
static int use(int k) { plain += k; counter.n += k; return plain; }
int main() {
  int a = use(1);
  int b = use(2);
  std::printf("%d %d %s\n", a, b, text.c_str());
  try { throw std::runtime_error("with tls"); } catch (const std::exception &e) { std::printf("%s %d\n", e.what(), counter.n); }
  text += "!";
  std::printf("%s %d\n", text.c_str(), plain);
  return 0;
}
