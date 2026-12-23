// Test that [[no_unique_address]] makes the enclosing class non-layout-POD.
// { dg-do compile { target c++11 } }

struct A {};
struct B1: A {
  int i;
  char c;
};

struct B2 {
  [[no_unique_address]] A a;
  int i;
  char c;
};

struct C1: B1 {
  char d;
};

struct C2: B2 {
  char d;
};

#define SA(X) static_assert((X),#X)
// Darwin follows Clang: C1 puts d into the tail padding of B1, except with
// the C++11 POD rule of arm64 and armv7k.
#if (defined (__APPLE__) && !defined (__aarch64__) \
     && !defined (__ARM_ARCH_7K__))
SA(sizeof(C1) < sizeof(C2));
#else
SA(sizeof(C1) == sizeof(C2));
#endif
