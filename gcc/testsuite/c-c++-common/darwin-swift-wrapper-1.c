/* The SDK headers use swift_wrapper and swift_newtype on typedefs.  They
   mean nothing without Swift.  */
/* { dg-do compile { target *-*-darwin* } } */

typedef const struct S *A __attribute__((swift_wrapper(struct)));
typedef int B __attribute__((swift_wrapper(enum)));
typedef int C __attribute__((__swift_newtype__(struct)));
typedef int D __attribute__((swift_newtype(enum)));

#if !__has_attribute(swift_wrapper) || !__has_attribute(swift_newtype)
#error missing
#endif

int x __attribute__((swift_wrapper(struct))); /* { dg-warning "only applies to typedefs" } */
typedef int E __attribute__((swift_wrapper(union))); /* { dg-warning "argument is not supported" } */
A a;
B b = 1;
