// Test the array cookies of the ARM C++ ABI: the element size and the number
// of elements, 8 bytes or the alignment of the elements if that is larger,
// at the start.
// { dg-do compile }
// { dg-options "-O2 -marm -fno-exceptions" }

struct A
{
  ~A ();
  int x[3];
};

struct __attribute__ ((aligned (16))) B
{
  ~B ();
  int x[4];
};

A *new_a () { return new A[5]; }
B *new_b () { return new B[7]; }
void delete_b (B *p) { delete[] p; }

// { dg-final { scan-assembler "__Z5new_av:\n(\t\[^\n\]*\n)*\tmov\tr0, #68\n(\t\[^\n\]*\n)*\tbl\t__Znam" } }
// { dg-final { scan-assembler "__Z5new_bv:\n(\t\[^\n\]*\n)*\tmov\tr0, #128\n(\t\[^\n\]*\n)*\tbl\t__Zna\[^\n\]*\n(\t\[^\n\]*\n)*\tadd\tr0, r0, #16" } }
// { dg-final { scan-assembler "__Z8delete_bP1B:\n(\t\[^\n\]*\n)*\tldr\tr\[0-9\]+, \\\[r\[0-9\]+, #-12\\\]" } }
