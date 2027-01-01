/* @available and __builtin_available in Objective-C.  */
/* { dg-do compile { target *-*-darwin* } } */
/* { dg-options "-mmacosx-version-min=11.0 -fdump-tree-gimple" } */

int r[4];

void
f (void)
{
  if (@available (macOS 12.1.2, iOS 99, *))
    r[0] = 1;
  r[1] = @available (macOS 11, *);
  r[2] = __builtin_available (macOS 13, *);
  r[3] = @available (*) + 1;
}

void
g (void)
{
  r[0] = @available (macOS 12); /* { dg-error "missing .\\*. in the list of platforms" } */
  r[1] = @available (foo 1, *); /* { dg-error "unrecognized platform name .foo." } */
}

void
h (void)
{
  r[0] = @available; /* { dg-error "expected .\\(." } */
}

/* A name that is not after "@".  */
int available;

_Static_assert (sizeof (@available (*)) == 1, "");

/* { dg-final { scan-tree-dump "__builtin_available \\(1, 12, 1, 2\\)" "gimple" } } */
/* { dg-final { scan-tree-dump "__builtin_available \\(1, 13, 0, 0\\)" "gimple" } } */
/* { dg-final { scan-tree-dump-times "__builtin_available" 2 "gimple" } } */
