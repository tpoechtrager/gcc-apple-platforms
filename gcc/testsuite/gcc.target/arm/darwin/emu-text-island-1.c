/* Test a call over more than 16 MB of Thumb code.  ld64 makes the branch
   islands that it needs only within a section, so the cold function that is
   called must be in __text like the other code.  Without it, the link
   failed with "thumb2 branch out of range".  The files are linked in the
   order of this one, near, pad and far.

   Most of the static C library of macho-run is in __TEXT,__mrunlibc, which
   calls from __text could not reach over the padding either.  The option
   -rename_section puts it into __text for this link.  */
/* { dg-do run } */
/* { dg-require-effective-target arm_thumb2_ok } */
/* { dg-options "-O2 -mthumb -Wl,-rename_section,__TEXT,__mrunlibc,__TEXT,__text" } */
/* { dg-additional-sources "emu-text-island-2.c emu-text-island-3.c emu-text-island-4.c" } */

extern int near_fn (int);

int
main (void)
{
  return near_fn (2) == 7 ? 0 : 1;
}
