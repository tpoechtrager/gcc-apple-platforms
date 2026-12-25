/* __has_attribute gives 1 in the headers of the Apple SDKs, as with Clang,
   also when their macros are expanded in user code.  */
/* { dg-do compile { target *-*-darwin* } } */

#include "darwin-has-attribute-1.h"

SYS_CHECK (noreturn);
SYS_CHECK (deprecated);
int check_noreturn[sys_noreturn == 1 ? 1 : -1];
int check_deprecated[sys_deprecated == 1 ? 1 : -1];
SYS_DECLARE (noreturn) void f (void);
#if SYS_HAS (noreturn) != 1
#error system macro
#endif

/* User code keeps the values that GCC documents.  */
#if __has_attribute (noreturn) <= 1 || __has_attribute (deprecated) <= 1
#error user code
#endif
#if __has_attribute (noinline) != 1
#error noinline
#endif
