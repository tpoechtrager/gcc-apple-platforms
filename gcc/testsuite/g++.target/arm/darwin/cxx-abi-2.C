// Test that constructors and destructors return this, except for deleting
// destructors, as in Clang.
// { dg-do compile }
// { dg-options "-O2 -marm -fno-exceptions" }

struct A
{
  A ();
  virtual ~A ();
};

struct B : A
{
  B ();
  ~B ();
  int x;
};

extern void other (B *);

B::B () { other (this); }
B::~B () { other (this); }

// { dg-final { scan-assembler "__ZN1BC2Ev:\n(\t\[^\n\]*\n|LPIC\[0-9\]+:\n)*\tmov\tr0, r4\n\tpop\t{r4, r7, pc}" } }
// { dg-final { scan-assembler "__ZN1BD2Ev:\n(\t\[^\n\]*\n|LPIC\[0-9\]+:\n)*\tmov\tr0, r4\n\tpop\t{r4, r7, pc}" } }
