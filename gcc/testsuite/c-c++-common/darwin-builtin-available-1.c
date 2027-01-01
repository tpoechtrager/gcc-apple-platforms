/* The names and versions that __builtin_available takes, and the calls that it
   becomes on macOS.  A check of a version that is not later than the
   deployment target, or of no version at all, is true without a call.  */
/* { dg-do compile { target *-*-darwin* } } */
/* { dg-options "-mmacosx-version-min=11.0 -fdump-tree-gimple" } */

#define VERSION 13.4
#define PLATFORM macOS

int r[32];

void
f (void)
{
  r[0] = __builtin_available (macOS 99.1.2, iOS 98.3, *);
  r[1] = __builtin_available (*, macosx 12);
  r[2] = __builtin_available (macOSX 12_1, *);
  r[3] = __builtin_available (PLATFORM VERSION, *);
  /* Announced as macOS 16 to 19, released as 26 and later.  */
  r[4] = __builtin_available (macos 16, *);
  r[5] = __builtin_available (macos 19.9, *);
  r[6] = __builtin_available (macOS 20.0.1, *);
  r[7] = __builtin_available (anyAppleOS 27.1, *);
  r[8] = __builtin_available (anyappleos 28, macos 28.1, *);
  r[9] = __builtin_available (macOS 1000.300.300, *);
  r[10] = __builtin_available (macos 100000, *);

  /* All true.  */
  r[11] = __builtin_available (*);
  r[12] = __builtin_available (macOS 11.0, *);
  r[13] = __builtin_available (macOS 10.16, *);
  r[14] = __builtin_available (macOS 10.9, *);
  r[15] = __builtin_available (macOS 0.0.0, *);
  r[16] = __builtin_available (iOS 99, visionOS 99, watchos 99, tvOS 99, *);
}

void
g (void)
{
  r[17] = __builtin_available (maccatalyst 99, driverkit 99, swift 5,
			       android 30, fuchsia 1, ohos 1, ShaderModel 1,
			       iOSApplicationExtension 99,
			       macos_app_extension 99,
			       visionos_app_extension 99, *);
}

#if !__has_builtin (__builtin_available)
#error "no __has_builtin"
#endif

_Static_assert (sizeof (__builtin_available (*)) == 1, "");

/* { dg-final { scan-tree-dump "__builtin_available \\(1, 99, 1, 2\\)" "gimple" } } */
/* { dg-final { scan-tree-dump-times "__builtin_available \\(1, 12, 0, 0\\)" 1 "gimple" } } */
/* { dg-final { scan-tree-dump "__builtin_available \\(1, 12, 1, 0\\)" "gimple" } } */
/* { dg-final { scan-tree-dump "__builtin_available \\(1, 13, 4, 0\\)" "gimple" } } */
/* { dg-final { scan-tree-dump "__builtin_available \\(1, 26, 0, 0\\)" "gimple" } } */
/* { dg-final { scan-tree-dump "__builtin_available \\(1, 29, 9, 0\\)" "gimple" } } */
/* { dg-final { scan-tree-dump "__builtin_available \\(1, 30, 0, 1\\)" "gimple" } } */
/* { dg-final { scan-tree-dump "__builtin_available \\(1, 27, 1, 0\\)" "gimple" } } */
/* { dg-final { scan-tree-dump "__builtin_available \\(1, 28, 1, 0\\)" "gimple" } } */
/* { dg-final { scan-tree-dump "__builtin_available \\(1, 1000, 300, 300\\)" "gimple" } } */
/* { dg-final { scan-tree-dump "__builtin_available \\(1, 100000, 0, 0\\)" "gimple" } } */
/* { dg-final { scan-tree-dump-times "__builtin_available" 11 "gimple" } } */
/* { dg-final { scan-tree-dump-not "__builtin_available \\(0," "gimple" } } */
/* { dg-final { scan-assembler "___isPlatformVersionAtLeast" } } */
