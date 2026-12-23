/* The empty structure of 128 bytes is passed in memory on Darwin, which
   -Wpsabi notes.  */
/* { dg-options "-Wno-psabi" { target x86_64-*-darwin* } } */
#include "../../../gcc.dg/compat/pr83487-2_x.c"
