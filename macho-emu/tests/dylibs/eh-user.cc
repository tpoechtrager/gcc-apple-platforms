// Exceptions of the program's own types through libstdc++, cleanups, nested and rethrown exceptions,
// typeinfo and dynamic_cast across the program and the library, and some library output.
#include <cstdio>
#include <exception>
#include <map>
#include <sstream>
#include <stdexcept>
#include <string>
#include <typeinfo>
#include <vector>
#include <algorithm>

struct Base { virtual ~Base() {} virtual const char *name() const { return "Base"; } };
struct Derived : Base { const char *name() const override { return "Derived"; } };
struct MyError : std::runtime_error { int code; MyError(const char *m, int c) : std::runtime_error(m), code(c) {} };
struct Guard { const char *n; Guard(const char *n) : n(n) {} ~Guard() { std::printf("~Guard %s\n", n); } };

static void thrower(int depth) {
  Guard g("thrower");
  if (depth == 0) throw MyError("deep", 7);
  thrower(depth - 1);
}
static int nested() {
  try { thrower(3); }
  catch (const std::logic_error &) { return -1; }
  catch (const std::runtime_error &e) {
    std::printf("caught runtime_error %s\n", e.what());
    try { throw; } catch (const MyError &m) { std::printf("rethrown as MyError code %d\n", m.code); return m.code; }
  }
  return 0;
}
int main() {
  std::printf("nested -> %d\n", nested());
  try { throw 42; } catch (int i) { std::printf("int %d\n", i); }
  try { std::vector<int> v; v.at(3); } catch (const std::out_of_range &e) { std::printf("out_of_range caught\n"); }
  try { throw std::bad_alloc(); } catch (const std::exception &e) { std::printf("exception %s\n", e.what()); }
  try { std::string s("abc"); s.at(10); } catch (const std::exception &e) { std::printf("string %s\n", typeid(e).name()); }
  std::exception_ptr p;
  try { throw MyError("stored", 3); } catch (...) { p = std::current_exception(); }
  try { std::rethrow_exception(p); } catch (const MyError &e) { std::printf("exception_ptr %s %d\n", e.what(), e.code); }
  Base *b = new Derived;
  std::printf("%s %d %d\n", b->name(), dynamic_cast<Derived *>(b) != nullptr, typeid(*b) == typeid(Derived));
  delete b;
  try { dynamic_cast<Derived &>(*(new Base)); } catch (const std::bad_cast &) { std::printf("bad_cast\n"); }
  std::map<std::string, int> m{{"one", 1}, {"two", 2}, {"three", 3}};
  std::vector<std::string> keys;
  for (auto &kv : m) keys.push_back(kv.first);
  std::sort(keys.rbegin(), keys.rend());
  std::ostringstream os;
  for (auto &k : keys) os << k << '=' << m[k] << ' ';
  os << 3.25 << ' ' << 1e10 << ' ' << std::hex << 255 << std::dec << ' ' << -17;
  std::printf("%s\n", os.str().c_str());
  try { std::terminate_handler h = std::set_terminate([] { std::printf("terminate handler\n"); std::fflush(stdout); std::_Exit(5); }); (void) h; throw 1; } catch (const char *) {}
  return 1;
}
