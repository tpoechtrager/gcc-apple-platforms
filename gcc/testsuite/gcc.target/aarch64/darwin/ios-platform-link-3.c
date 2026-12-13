/* Test that a version of macOS in the environment does not become the
   version of the iOS platform.  */
/* { dg-do link } */
/* { dg-additional-options "-mios-version-min=13.0 -###" } */
/* { dg-set-compiler-env-var MACOSX_DEPLOYMENT_TARGET "12.0" } */

int main (void)
{
  return 0;
}

/* { dg-message "-platform_version ios 13.0 \[0-9\]+(\\.\[0-9\]+)*" "ios" { target *-*-* } 0 } */
/* { dg-bogus "-platform_version macos" "macos" { target *-*-* } 0 } */
/* { dg-excess-errors "" } */
