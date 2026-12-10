/* Test that the aligned attribute without a value uses 16 bytes, like Clang
   does, not the 4 bytes of BIGGEST_ALIGNMENT.  */
/* { dg-do compile } */

struct A { char c; } __attribute__ ((aligned));
char x __attribute__ ((aligned));

typedef char check_size[sizeof (struct A) == 16 ? 1 : -1];
typedef char check_align[__alignof__ (struct A) == 16 ? 1 : -1];
typedef char check_var[__alignof__ (x) == 16 ? 1 : -1];
