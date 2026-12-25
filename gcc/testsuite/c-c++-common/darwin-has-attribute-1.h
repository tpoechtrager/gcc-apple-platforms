#pragma GCC system_header

#define SYS_HAS(x) __has_attribute (x)
#define SYS_CHECK(x) enum { sys_##x = __has_attribute (x) }
#define SYS_CHOOSE_0(...)
#define SYS_CHOOSE_1(...) __VA_ARGS__
#define SYS_PASTE_(a, b) a##b
#define SYS_PASTE(a, b) SYS_PASTE_ (a, b)
#define SYS_DECLARE(x) \
  SYS_PASTE (SYS_CHOOSE_, __has_attribute (x)) (__attribute__ ((__##x##__)))

#if __has_attribute (noreturn) != 1 || __has_attribute (deprecated) != 1
#error system header
#endif
