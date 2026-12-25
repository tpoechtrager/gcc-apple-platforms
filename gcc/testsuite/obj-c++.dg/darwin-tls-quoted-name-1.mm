/* The name of a thread_local variable in an Objective-C++ method has the
   name of the method and needs quotes in the assembler.  */
/* { dg-do run { target *-*-darwin* } } */
/* { dg-require-effective-target tls_runtime } */
/* { dg-skip-if "NeXT runtime only" { *-*-* } { "-fgnu-runtime" } { "" } } */
/* { dg-additional-options "-std=gnu++11 -Wno-objc-root-class" } */

#include <objc/runtime.h>

static int destroyed;

struct Counter
{
  int n;
  Counter () : n (3) {}
  ~Counter () { destroyed++; }
};

@interface Obj { Class isa; }
+ (int) add:(int) n;
+ (id) class;
@end

@implementation Obj
+ (id) class { return self; }
+ (int) add:(int) n
{
  static __thread int initialized = 3;
  static __thread int zero;
  static thread_local Counter counter;
  auto in_lambda = [] (int i) {
    static thread_local int in = 5;
    return in += i;
  };
  struct Local
  {
    static int get (int i)
    {
      static thread_local long member;
      return member += i;
    }
  };
  initialized += n;
  zero += n;
  counter.n += n;
  return (initialized * 10000 + zero * 1000 + counter.n * 100
	  + in_lambda (n) * 10 + Local::get (n));
}
@end

int
main ()
{
  if ([Obj add:1] != 4 * 10000 + 1000 + 400 + 60 + 1
      || [Obj add:1] != 5 * 10000 + 2000 + 500 + 70 + 2)
    __builtin_abort ();
  return 0;
}
