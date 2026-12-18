/* Test that __clear_cache of libgcc flushes the instruction cache with
   sys_icache_invalidate, and that the headers of the back end, which
   libgcc2.c includes, do not redefine macros.  libgcc2.c implements
   __clear_cache with CLEAR_INSN_CACHE, and without it the function does
   nothing.  */
/* { dg-do compile } */
/* { dg-options "-O1 -DIN_GCC -DIN_LIBGCC2 -fbuilding-libgcc -DL_clear_cache -I$srcdir/gcc.target/arm/darwin/libgcc-include -I$::rootme -I$srcdir/.. -I$srcdir/../../libgcc -I$srcdir/../../include" } */

#include "libgcc2.c"

/* { dg-final { scan-assembler "bl\[ \t\]+_sys_icache_invalidate" } } */
/* { dg-bogus "redefined" "redefinition" { target *-*-* } 0 } */
