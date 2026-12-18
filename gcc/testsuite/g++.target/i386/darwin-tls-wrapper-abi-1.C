// Test the calling convention of the wrapper function of a C++ thread_local
// variable.  Code of Clang assumes that a call of the wrapper only changes
// rax, which has the result, rdi and the flags (Clang's CXX_FAST_TLS
// convention), also when the wrapper has to run the dynamic initialization
// of the variable.  check_wrapper calls the wrapper with values in rbx, rcx,
// rdx, rsi, r8 to r15 and rbp, and stores in *CHANGED whether one of them
// changed.  It returns the address that the wrapper gave.
// { dg-do run { target { x86_64-*-darwin* && c++11 } } }
// { dg-require-effective-target darwin_macos }
// { dg-options "-O2 -mmacosx-version-min=12.0" }

struct S { int x; S (); ~S (); };

static int count;
S::S () : x (++count) {}
S::~S () {}

thread_local S obj;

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
  return 0;
}
