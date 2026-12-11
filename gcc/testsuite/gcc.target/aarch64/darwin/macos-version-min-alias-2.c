/* Test that -mmacos-version-min= gives the macOS level to the linker.  */
/* { dg-do link } */
/* { dg-additional-options "-mmacos-version-min=12.0 -###" } */

int main (void)
{
  return 0;
}

/* { dg-message "-macos_version_min 12.0 " "link" { target *-*-* } 0 } */
/* { dg-excess-errors "" } */
