// { dg-additional-options "-fmodules" }
// { dg-module-cmi M }

export module M;

int make () { volatile int x = 7; return x; }

export thread_local int value = make ();

export struct test {
  static int get () { return member; }
  static thread_local int member;
};

thread_local int test::member = make ();

export inline int get_value () { return value; }
