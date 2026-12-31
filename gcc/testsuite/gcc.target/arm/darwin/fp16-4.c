/* Test that -mfp16-format=none still takes _Float16 away.  */
/* { dg-do compile } */
/* { dg-additional-options "-std=gnu23 -mfp16-format=none" } */

_Float16 a; /* { dg-error "'_Float16' is not supported on this target" } */
