// Test the calling convention of the wrapper function of an inline
// thread_local variable, which is comdat, and of compiled code that calls
// it.  The linker may take the wrapper from an object of Clang, which only
// changes rax, rdi and the flags.  Neither the wrapper nor the caller may
// need more, so values live in other registers than rax and rdi must survive
// the call, and the caller must not expect rdi to survive.  check_wrapper
// and many are as in darwin-tls-wrapper-abi-1.C and test both.
// { dg-do run { target { x86_64-*-darwin* && c++17 } } }
// { dg-require-effective-target darwin_macos }
// { dg-options "-O2 -fno-inline -mmacosx-version-min=12.0" }

struct S { int x; S (); ~S (); };

static int count;
S::S () : x (++count) {}
S::~S () {}

inline thread_local S obj;

extern "C" unsigned long check_wrapper (unsigned long *changed);

asm (".text\n.globl _check_wrapper\n_check_wrapper:\n"
     "\tpushq\t%rbp\n\tpushq\t%rbx\n\tpushq\t%r12\n\tpushq\t%r13\n\tpushq\t%r14\n\tpushq\t%r15\n\tpushq\t%rdi\n"
     "\tmovq\t$0x1111, %rbx\n\tmovq\t$0x2222, %rcx\n\tmovq\t$0x3333, %rdx\n\tmovq\t$0x4444, %rsi\n\tmovq\t$0x5555, %r8\n\tmovq\t$0x6666, %r9\n\tmovq\t$0x7777, %r10\n\tmovq\t$0x8888, %r11\n\tmovq\t$0x9999, %r12\n\tmovq\t$0xaaaa, %r13\n\tmovq\t$0xbbbb, %r14\n\tmovq\t$0xcccc, %r15\n\tmovq\t$0xdddd, %rbp\n"
     "\ttestq\t$15, %rsp\n\tjz\t14f\n\tud2\n14:\n\tcall\t__ZTW3obj\n"
     "\tmovq\t%rax, %rdi\n\txorl\t%eax, %eax\n"
     "\tcmpq\t$0x1111, %rbx\n\tje 1f\n\tmovl $1, %eax\n1:\n"
     "\tcmpq\t$0x2222, %rcx\n\tje 2f\n\tmovl $1, %eax\n2:\n"
     "\tcmpq\t$0x3333, %rdx\n\tje 3f\n\tmovl $1, %eax\n3:\n"
     "\tcmpq\t$0x4444, %rsi\n\tje 4f\n\tmovl $1, %eax\n4:\n"
     "\tcmpq\t$0x5555, %r8\n\tje 5f\n\tmovl $1, %eax\n5:\n"
     "\tcmpq\t$0x6666, %r9\n\tje 6f\n\tmovl $1, %eax\n6:\n"
     "\tcmpq\t$0x7777, %r10\n\tje 7f\n\tmovl $1, %eax\n7:\n"
     "\tcmpq\t$0x8888, %r11\n\tje 8f\n\tmovl $1, %eax\n8:\n"
     "\tcmpq\t$0x9999, %r12\n\tje 9f\n\tmovl $1, %eax\n9:\n"
     "\tcmpq\t$0xaaaa, %r13\n\tje 10f\n\tmovl $1, %eax\n10:\n"
     "\tcmpq\t$0xbbbb, %r14\n\tje 11f\n\tmovl $1, %eax\n11:\n"
     "\tcmpq\t$0xcccc, %r15\n\tje 12f\n\tmovl $1, %eax\n12:\n"
     "\tcmpq\t$0xdddd, %rbp\n\tje 13f\n\tmovl $1, %eax\n13:\n"
     "\tpopq\t%rsi\n\tmovq\t%rax, (%rsi)\n\tmovq\t%rdi, %rax\n"
     "\tpopq\t%r15\n\tpopq\t%r14\n\tpopq\t%r13\n\tpopq\t%r12\n\tpopq\t%rbx\n\tpopq\t%rbp\n\tret\n");

// Many values live across the accesses.
__attribute__ ((noinline)) long
many (long a, long b, long c, long d, long e, long f)
{
  long s = a * 3 + b * 5 + c * 7 + d * 11 + e * 13 + f * 17;
  long p1 = (long) &obj;
  long t = s + a + b + c + d + e + f;
  long p2 = (long) &obj;
  return t + (p1 == p2 ? s : 0) + a * b - c * d + e * f;
}

int
main ()
{
  unsigned long changed = 1;
  unsigned long addr = check_wrapper (&changed);
  if (changed || addr != (unsigned long) &obj || obj.x != 1 || count != 1)
    __builtin_abort ();
  // The second call does not run the initialization.
  changed = 1;
  addr = check_wrapper (&changed);
  if (changed || addr != (unsigned long) &obj || count != 1)
    __builtin_abort ();
  long s = 1 * 3 + 2 * 5 + 3 * 7 + 4 * 11 + 5 * 13 + 6 * 17;
  if (many (1, 2, 3, 4, 5, 6) != s + 21 + s + 2 - 12 + 30)
    __builtin_abort ();
  return 0;
}
