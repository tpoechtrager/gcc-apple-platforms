/* { dg-do compile { target *-*-darwin* } } */
/* { dg-options "-std=c++20 -fmodules" } */

#include <stddef.h>

#define __need_rsize_t
#include <stddef.h>

static_assert (__is_same (rsize_t, size_t));
