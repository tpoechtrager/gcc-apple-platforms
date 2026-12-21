// /usr/lib/libresolv.9.dylib for the programs of macOS that link it: the resolver is not available, so
// res_ninit fails. Clang and other tools of Xcode import exactly these three functions (for the
// network access of their remote caches); they do not use the result for a normal compile.
// The state is an opaque pointer here: the emulator has no name server to configure.
#define EXPORT __attribute__((visibility("default")))

EXPORT int res_9_ninit(void *state) {
  (void)state;
  return -1;
}

EXPORT int res_9_getservers(void *state, void *servers, int count) {
  (void)state;
  (void)servers;
  (void)count;
  return 0;
}

EXPORT void res_9_ndestroy(void *state) {
  (void)state;
}
