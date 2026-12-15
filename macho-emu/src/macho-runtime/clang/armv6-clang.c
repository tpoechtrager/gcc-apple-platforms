
/* Single-guest-thread support for the armv6 Clang binary. These atomic
   operations are atomic only because the emulator cannot run guest threads. */
#include <stdint.h>
#include <errno.h>
#include <string.h>
#include <stddef.h>
typedef uint64_t u64;
u64 atomic_load8(const volatile u64* p, int model) __asm("___atomic_load_8");
void atomic_store8(volatile u64* p, u64 v, int model) __asm("___atomic_store_8");
u64 atomic_add8(volatile u64* p, u64 v, int model) __asm("___atomic_fetch_add_8");
_Bool atomic_cas8(volatile u64* p, u64* expected, u64 desired, int success,
                  int failure) __asm("___atomic_compare_exchange_8");

u64 atomic_load8(const volatile u64* p, int model) {
  (void)model;
  return *p;
}

void atomic_store8(volatile u64* p, u64 v, int model) {
  (void)model;
  *p = v;
}

u64 atomic_add8(volatile u64* p, u64 v, int model) {
  u64 old = *p;
  (void)model;
  *p = old + v;
  return old;
}

_Bool atomic_cas8(volatile u64* p, u64* expected, u64 desired, int success, int failure) {
  u64 old = *p;
  (void)success;
  (void)failure;

  if (old == *expected) {
    *p = desired;
    return 1;
  }
  *expected = old;
  return 0;
}

int pthread_getname_np(void* t, char* s, size_t n) {
  (void)t;

  if (n)
    *s = 0;
  return 0;
}

int pthread_setname_np(const char* s) {
  (void)s;
  return 0;
}

int pthread_sigmask(int how, const void* set, void* old) {
  (void)how;
  (void)set;
  (void)old;
  return 0;
}

unsigned mach_thread_self(void) {
  return 1;
}

int mach_port_deallocate(unsigned task, unsigned port) {
  (void)task;
  (void)port;
  return 0;
}

int dup(int fd) {
  (void)fd;
  errno = ENOSYS;
  return -1;
}
