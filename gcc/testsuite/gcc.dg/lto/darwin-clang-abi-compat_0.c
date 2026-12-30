/* The last -fclang-abi-compat= of an object wins at link time too.  The
   object of _1.c has two, the link line none.  */
/* { dg-lto-do run } */
/* { dg-require-effective-target avx_runtime } */
/* { dg-skip-if "x86_64 Darwin only" { ! { x86_64-*-darwin* } } } */
/* { dg-lto-options { { -O2 -flto -mavx } } } */

int not_used;
