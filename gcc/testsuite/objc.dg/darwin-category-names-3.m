/* The runtime finds the properties and methods of a class and its
   categories.  */
/* { dg-do run { target *-*-darwin* } } */
/* { dg-require-effective-target objc2 } */
/* { dg-skip-if "" { *-*-* } { "-fgnu-runtime" } { "" } } */
/* { dg-options "-Wno-objc-root-class" } */

#include "../objc-obj-c++-shared/runtime.h"
#include <stdlib.h>
#include <string.h>

@interface R { Class isa; int _a; } @property int a; @end
@implementation R @synthesize a = _a; @end
@interface R (C) @property int b; - (void)mc; @end
@implementation R (C) @dynamic b; - (void)mc {} @end
@interface R (D) @property int d; - (void)md; @end
@implementation R (D) @dynamic d; - (void)md {} @end

int
main (void)
{
  Class cls = objc_getClass ("R");
  unsigned int n, i, seen = 0;
  objc_property_t *list = class_copyPropertyList (cls, &n);

  for (i = 0; i < n; i++)
    {
      const char *name = property_getName (list[i]);
      if (!strcmp (name, "a"))
	seen |= 1;
      else if (!strcmp (name, "b"))
	seen |= 2;
      else if (!strcmp (name, "d"))
	seen |= 4;
      else
	abort ();
    }
  free (list);
  if (n != 3 || seen != 7
      || !class_respondsToSelector (cls, sel_registerName ("mc"))
      || !class_respondsToSelector (cls, sel_registerName ("md")))
    abort ();
  return 0;
}
