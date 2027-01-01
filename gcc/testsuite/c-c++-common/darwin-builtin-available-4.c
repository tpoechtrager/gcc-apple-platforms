/* __builtin_available in the iOS Simulator: the versions of iOS count, and the platform
   number is the one of iOS.  */
/* { dg-do compile { target *-*-darwin* } } */
/* { dg-options "-mtargetos=ios15.0-simulator -fdump-tree-gimple" } */

int r[8];

void
f (void)
{
  r[0] = __builtin_available (iOS 16.1, macOS 99, *);
  r[1] = __builtin_available (ios 19, *);
  r[2] = __builtin_available (iOS 20, *);
  r[3] = __builtin_available (anyAppleOS 27, *);
  r[4] = __builtin_available (anyAppleOS 27, iOS 17, *);
  r[5] = __builtin_available (macCatalyst 18, *);
  r[6] = __builtin_available (iOS 15, anyAppleOS 27, *);
  r[7] = __builtin_available (macOS 99, tvOS 99, watchOS 99, visionOS 99, *);
}

/* { dg-final { scan-tree-dump "__builtin_available \\(2, 16, 1, 0\\)" "gimple" } } */
/* { dg-final { scan-tree-dump "__builtin_available \\(2, 26, 0, 0\\)" "gimple" } } */
/* { dg-final { scan-tree-dump "__builtin_available \\(2, 27, 0, 0\\)" "gimple" } } */
/* { dg-final { scan-tree-dump "__builtin_available \\(2, 17, 0, 0\\)" "gimple" } } */
/* { dg-final { scan-tree-dump-times "__builtin_available \\(2, 27, 0, 0\\)" 2 "gimple" } } */
/* { dg-final { scan-tree-dump-times "__builtin_available" 5 "gimple" } } */
