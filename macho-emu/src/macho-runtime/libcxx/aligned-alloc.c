// aligned_alloc for libc++abi.dylib. The SDKs of old deployment targets (iOS before 13, for one) do not export it, and
// libc++abi needs it for aligned operator new. The symbol is private to the dylib (-fvisibility=hidden).
#include <stdlib.h>

void* aligned_alloc(size_t alignment, size_t size) {
  void* p = 0;

  if (alignment < sizeof(void*))
    alignment = sizeof(void*);
  return posix_memalign(&p, alignment, size) ? 0 : p;
}
