/* Run a thread-local variable that another object defines, and one that the
   other object only declares.  */
/* { dg-do run } */
/* { dg-additional-sources emu-tls-2-b.c } */
/* { dg-options "-O2" } */
/* { dg-additional-options "-mios-version-min=15.0" { target { lp64 && { ! darwin_macos } } } } */
/* { dg-additional-options "-mwatchos-version-min=9.0" { target ilp32 } } */

extern void abort (void);

extern __thread int ext_i;
extern __thread long ext_arr[4];
__thread int own = 4;

extern int get_ext (void);
extern void set_ext (int);
extern long *ext_arr_addr (void);
extern int get_own (void);

int
main (void)
{
  if (ext_i != 21 || get_ext () != 21 || ext_arr[2] != 7)
    abort ();
  set_ext (42);
  if (ext_i != 42 || ext_arr_addr () != ext_arr)
    abort ();
  own = 5;
  if (get_own () != 5)
    abort ();
  return 0;
}
