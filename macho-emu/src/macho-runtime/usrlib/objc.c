// /usr/lib/libobjc.A.dylib for the programs of macOS that import the Objective-C runtime without using it: the
// linker of Xcode (ld) calls it for a JSON file that an option names, and for nothing in a normal link. There are no
// classes: every message returns nil, and reference counting does nothing. EMU_OBJC_TRACE=1 in the environment
// of the program prints the selector of each message to stderr.
#include <stdlib.h>
#include <string.h>
#include <unistd.h>

#define EXPORT __attribute__((visibility("default")))

EXPORT void* objc_msgSend(void* self, const char* sel, ...) {
  static int trace = -1;

  if (trace < 0)
    trace = getenv("EMU_OBJC_TRACE") != 0;

  if (trace) {
    write(2, "objc_msgSend: ", 14);
    write(2, sel, strlen(sel));
    write(2, "\n", 1);
  }

  return 0;
}

EXPORT void* objc_retain(void* obj) {
  return obj;
}

EXPORT void objc_release(void* obj) {
  (void)obj;
}

EXPORT void* objc_retainAutorelease(void* obj) {
  return obj;
}

EXPORT void* objc_claimAutoreleasedReturnValue(void* obj) {
  return obj;
}

// The ARC entry points that the compiler calls around a returned object (not exported on every platform; the
// stand-in has them everywhere).
EXPORT void* objc_retainAutoreleasedReturnValue(void* obj) {
  return obj;
}

EXPORT void* objc_unsafeClaimAutoreleasedReturnValue(void* obj) {
  return obj;
}

EXPORT void* objc_autoreleaseReturnValue(void* obj) {
  return obj;
}

EXPORT void* objc_retainAutoreleaseReturnValue(void* obj) {
  return obj;
}

EXPORT void* objc_autorelease(void* obj) {
  return obj;
}

EXPORT void* objc_autoreleasePoolPush(void) {
  return 0;
}

EXPORT void objc_autoreleasePoolPop(void* pool) {
  (void)pool;
}

// [obj class] and [obj isKindOfClass:cls]: nothing is an instance of anything here.
EXPORT void* objc_opt_class(void* obj) {
  (void)obj;
  return 0;
}

EXPORT int objc_opt_isKindOfClass(void* obj, void* cls) {
  (void)obj;
  (void)cls;
  return 0;
}
