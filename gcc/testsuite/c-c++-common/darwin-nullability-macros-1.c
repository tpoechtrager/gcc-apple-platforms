/* Clang predefines these on Darwin; SDK headers such as
   <OpenAL/MacOSX_OALExtensions.h> use them.  */
/* { dg-do compile { target *-*-darwin* } } */

#include <stddef.h>

typedef void (*F) (const void *__nonnull data, int *__nullable p,
		   int *__null_unspecified q);
void g (const void *_Nonnull a, const void *__nonnull b);
int *__nullable h (void);
