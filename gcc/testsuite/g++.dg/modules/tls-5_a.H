// { dg-additional-options "-fmodule-header" }
// { dg-module-cmi {} }

struct test {
  static int get () { return value; }
  static thread_local int value;
};
