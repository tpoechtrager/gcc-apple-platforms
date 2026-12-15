// A dylib of its own: initializers, a thread-local variable, an exception that crosses the image boundary,
// a weak (inline) function that the program defines too, and a callback into the program.
#include <cstdio>
#include <stdexcept>
#include <string>
#include <mach-o/dyld.h>

struct Init { Init() { std::printf("mylib init\n"); } ~Init() {} };
static Init init;
__thread int lib_tls = 100;

inline int wvar = 1;    // a weak definition, also in the program (with another value): the first image's wins
extern "C" {
int mylib_weak() { return wvar; }
int mylib_tls(int d) { lib_tls += d; return lib_tls; }
void mylib_throw(const char *m) { throw std::runtime_error(m); }
int mylib_call(int (*f)(int), int x) { return f(x) + 1; }
unsigned mylib_images() { return _dyld_image_count(); }
const char *mylib_image_name(unsigned i) { return _dyld_get_image_name(i); }
}
