/* The same without blocks.  */
/* { dg-do compile { target *-*-darwin* } } */
/* { dg-additional-options "-fno-blocks" } */

#include <stddef.h>

typedef void (*F) (const void *__nonnull data, int *__nullable p,
		   int *__null_unspecified q);
void g (const void *_Nonnull a, const void *__nonnull b);
int *__nullable h (void);
