
/* Thread-local variables of arm64, x86_64 and 32-bit ARM programs: one thread, so one block for each image (the program, and
   the C library image when it has some). The loader writes the range of the descriptors
   (__thread_vars) and of the template (__thread_data followed by __thread_bss) of each image into
   emu_tls_info before the program starts: descriptors start, descriptors end, template start, bytes
   with initial values, bytes in total, alignment of the block. */
#include <stddef.h>
#include <string.h>

/* One word of the tables the loader writes: 8 bytes, or 4 bytes for arm64_32 (ILP32) and 32-bit ARM. */
#if defined(__ILP32__) || defined(__arm__)
typedef unsigned long emu_word;
#else
typedef unsigned long long emu_word;
#endif

extern void* calloc(size_t, size_t);
extern void* malloc(size_t);
extern void free(void*);
extern void* emu_aligned(size_t, size_t); /* macho-runtime/libc/libc.c */
extern unsigned long emu_tself(void); /* macho-runtime/libc/pthread-stubs.c */
extern int pthread_setspecific(unsigned long, const void*);

emu_word emu_tls_info[256][6];

/* The blocks of each thread (thread 1 is the main thread), by image; the table of a thread is allocated when it has
   its first variable. 4096 is MAXT of pthread-stubs.c. */
static void** blocks[4097];

/* The functions that _tlv_atexit has registered, of each thread, the last one first. */
struct tlv_dtor {
  void (*func)(void*);
  void* arg;
  struct tlv_dtor* next;
};
static struct tlv_dtor* dtors[4097];

/* Like dyld: call FUNC(ARG) when the current thread ends. For the main thread, that is at exit. A thread
   runs the functions as the destructor of key 0 (see pthread-stubs.c), so the value of that key must not be NULL. */
void _tlv_atexit(void (*func)(void*), void* arg) {
  struct tlv_dtor* d = malloc(sizeof *d);

  if (!d)
    return;
  d->func = func;
  d->arg = arg;
  unsigned long me = emu_tself();

  d->next = dtors[me];
  dtors[me] = d;
  pthread_setspecific(0, d);
}

/* The current thread ends: call what _tlv_atexit has registered. A function may register more. */
void emu_tlv_run_dtors(void) {
  struct tlv_dtor* d;
  unsigned long me = emu_tself();

  while ((d = dtors[me])) {
    dtors[me] = d->next;
    d->func(d->arg);
    free(d);
  }
}

/* A thread ends: free its blocks. */
void emu_tls_free(void) {
  unsigned long me = emu_tself();
  void** mine = blocks[me];

  if (!mine)
    return;
  for (int i = 0; i < 256; i++)
    free(mine[i]);
  free(mine);
  blocks[me] = 0;
}

/* Address of the variable of descriptor DESC (thunk, key, offset); called by __tlv_bootstrap. */
void* emu_tls_get(emu_word* desc) {
  for (int i = 0; i < 256; i++) {
    emu_word* r = emu_tls_info[i];

    if ((emu_word)desc >= r[0] && (emu_word)desc < r[1]) {
      unsigned long me = emu_tself();

      if (!blocks[me]) {
        blocks[me] = calloc(256, sizeof(void*));
        if (!blocks[me])
          return 0;
      }

      void** b = &blocks[me][i];

      if (!*b) {
        size_t size = r[4] ? r[4] : 16;

        /* The variables have the alignment of their sections. */
        *b = r[5] > 16 ? emu_aligned(r[5], size) : malloc(size);
        if (!*b)
          return 0;
        memset(*b, 0, size);
        if (r[3])
          memcpy(*b, (void*)r[2], r[3]);
      }

      return (char*)*b + desc[2];
    }
  }

  return 0;
}
