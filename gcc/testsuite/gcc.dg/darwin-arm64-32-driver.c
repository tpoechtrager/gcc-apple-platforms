/* { dg-do link { target { arm64_32-apple-darwin* aarch64_32-apple-darwin* } } } */
/* { dg-options "-mwatchos-version-min=10.2 -###" } */

int
f (int x)
{
  return x + 1;
}

/* { dg-message "-arch arm64_32 .*mwatchos-version-min=10.2" "assembler target" { target *-*-* } 0 } */
/* { dg-message "-arch arm64_32 .*platform_version watchos 10.2" "linker target" { target *-*-* } 0 } */
/* { dg-excess-errors "" } */
