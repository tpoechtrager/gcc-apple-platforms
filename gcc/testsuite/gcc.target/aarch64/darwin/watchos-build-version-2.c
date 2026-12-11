/* Test that the assembly file of the watchOS Simulator has no build version
   directive, which LLVM's assembler warns about, and that no macOS version
   is there.  The assembler gets the platform from its options.  */
/* { dg-do compile } */
/* { dg-options "-mwatchos-simulator-version-min=10.4.1" } */

int dummy;

/* { dg-final { scan-assembler-not "build_version|macosx_version_min" } } */
