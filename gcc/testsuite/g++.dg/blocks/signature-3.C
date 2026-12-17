// A const qualifier of a typedef name of a pointer type, as the return type
// of the block or as a parameter, is part of the signature of the block, as
// in Clang (the expected strings come from Clang 23).
// { dg-do run { target c++11 } }
// { dg-require-effective-target blocks_runtime }
// { dg-require-effective-target lp64 }

#include <stdio.h>
#include <string.h>

struct S1 { int a; char b; };
typedef const int *PCI;

struct BL { void *isa; int flags; int reserved; void *invoke; unsigned long *desc; };
static const char *
sig (void *b)
{
  BL *l = (BL *) b;
  if (!(l->flags & (1 << 30)))
    return "(none)";
  unsigned long *d = l->desc + 2;
  if (l->flags & (1 << 25))
    d += 2;
  return *(const char **) d;
}

typedef int *const CIP;
typedef const char *const CCC;
typedef struct S1 *const CSP;

CIP (^r1) (void) = ^CIP (void) { return 0; };
CSP (^r2) (void) = ^CSP (void) { return 0; };
CCC (^r3) (void) = ^CCC (void) { return 0; };
PCI (^r4) (void) = ^PCI (void) { return 0; };
int *(^r5) (void) = ^int *(void) { return 0; };
void (^a1) (CIP) = ^(CIP x) { };
void (^a2) (CCC) = ^(CCC x) { };
void (^m1) (int, CIP, char) = ^(int p, CIP x, char q) { };
void (^m2) (int, PCI, char) = ^(int p, PCI x, char q) { };

static int failed;
#define CHECK(b, s) \
  if (strcmp (sig ((void *) b), s) != 0) \
    { printf ("%s: %s, expected %s\n", #b, sig ((void *) b), s); failed = 1; }

int
main ()
{
  CHECK (r1, "r^i8@?0");
  CHECK (r2, "r^{S1=ic}8@?0");
  CHECK (r3, "r*8@?0");
  CHECK (r4, "^i8@?0");
  CHECK (r5, "^i8@?0");
  CHECK (a1, "v16@?0r^i8");
  CHECK (a2, "v16@?0r*8");
  CHECK (m1, "v24@?0i8r^i12c20");
  CHECK (m2, "v24@?0i8^i12c20");
  return failed;
}
