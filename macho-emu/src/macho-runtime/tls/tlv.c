
/* Thread-local variables of arm64 programs: one thread, so one block for each image (the program, and
   the C library image when it has some). The loader writes the range of the descriptors
   (__thread_vars) and of the template (__thread_data followed by __thread_bss) of each image into
   emu_tls_info before the program starts: descriptors start, descriptors end, template start, bytes
   with initial values, bytes in total, block (set here). */
#include <stddef.h>
#include <string.h>

/* One word of the tables the loader writes: 8 bytes, or 4 bytes for arm64_32 (ILP32). */
#ifdef __ILP32__
typedef unsigned long emu_word;
#else
typedef unsigned long long emu_word;
#endif

extern void* calloc(size_t, size_t);
extern void free(void*);
extern unsigned long emu_thread_current; /* macho-runtime/libc/pthread-stubs.c */

emu_word emu_tls_info[256][6];

/* The block of each thread (thread 1 is the main thread) and image. */
static void* blocks[65][256];

/* A thread ends: free its blocks. */
void emu_tls_free(void) {
  for (int i = 0; i < 256; i++) {
    free(blocks[emu_thread_current][i]);
    blocks[emu_thread_current][i] = 0;
  }
}

/* Address of the variable of descriptor DESC (thunk, key, offset); called by __tlv_bootstrap. */
void* emu_tls_get(emu_word* desc) {
  for (int i = 0; i < 256; i++) {
    emu_word* r = emu_tls_info[i];

    if ((emu_word)desc >= r[0] && (emu_word)desc < r[1]) {
      void** b = &blocks[emu_thread_current][i];

      if (!*b) {
        *b = calloc(1, r[4] ? r[4] : 16);
        if (r[3])
          memcpy(*b, (void*)r[2], r[3]);
      }

      return (char*)*b + desc[2];
    }
  }

  return 0;
}
