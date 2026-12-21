
/* The 8-byte atomics of libgcc for armv6, which has no ldrexd and strexd.
   They are atomic only because the emulator cannot run guest threads in
   parallel on armv6. */
#include <stdint.h>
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
