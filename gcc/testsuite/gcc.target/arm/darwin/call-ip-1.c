/* Test that a call clobbers r12 (ip).  ld64 makes stubs and the shims between
   ARM and Thumb code that use it.  */
/* { dg-do compile } */
/* { dg-options "-O2 -marm -fdump-rtl-expand" } */

extern void g (void);

void f (void)
{
  g ();
}

/* { dg-final { scan-rtl-dump "clobber \\(reg:SI 12 ip\\)" "expand" } } */
