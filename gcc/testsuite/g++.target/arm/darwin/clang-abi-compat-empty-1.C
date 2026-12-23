// Test that -fclang-abi-compat=4 does not pass an empty class, as Clang 19 and
// older do not.  The second argument is in r0 then.
// { dg-do compile { target { c++11 && { ! armv7k-*-darwin* } } } }
// { dg-options "-O2 -fclang-abi-compat=4" }

struct Empty { };
int second (Empty, int i) { return i; }
int
call ()
{
  extern int callee (Empty, Empty, int);
  return callee (Empty (), Empty (), 5) + 1;
}

// { dg-final { scan-assembler "__Z6second5Emptyi:\n(\t\[^\n\]*\n|\[^\t\n\]*:\n)*?\tbx\tlr" } }
// { dg-final { scan-assembler-not "__Z6second5Emptyi:\n(\t\[^\n\]*\n|\[^\t\n\]*:\n)*?\tmov\tr0, r1" } }
// { dg-final { scan-assembler "movs?\tr0, #5" } }
