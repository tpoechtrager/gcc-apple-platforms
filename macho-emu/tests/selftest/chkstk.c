// ____chkstk_darwin on x86_64 and ___chkstk_darwin on arm64 and arm64_32: the stack probe that Apple's Clang calls for a
// large frame (size in rax on x86_64, in x9 on arm64 and arm64_32). Default: every register survives (x16, x17 and the
// flags excepted), the stack pointer does not change, and a probe of 300000 bytes below the stack works.
// MODE=hole: the probe runs on a mapped region with an unmapped page in the middle and must fault on it (exit 112),
// which shows that it reads every page and not only the last one. MODE=plain: the same without the hole.
#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <sys/mman.h>
#include <unistd.h>

#define NREGS 16
typedef unsigned long long u64;

// regs(size, out): load the registers with known values, call the probe, store the registers (out[0..NREGS-1])
// and the distance between the frame pointer and the stack pointer (out[NREGS]).
// stack_call(top, size): the same call with the stack pointer at top.
#if defined(__x86_64__)
__asm__(
    ".text\n"
    ".globl _regs\n"
    "_regs:\n"
    "  pushq %rbp\n  movq %rsp, %rbp\n  pushq %rbx\n  pushq %r12\n  pushq %r13\n  pushq %r14\n  pushq %r15\n"
    "  subq $8, %rsp\n"
    "  movq %rsi, %r15\n"
    "  movq %rdi, %rax\n"
    "  movabsq $0x1101, %rbx\n  movabsq $0x1102, %rcx\n  movabsq $0x1103, %rdx\n  movabsq $0x1104, %rsi\n"
    "  movabsq $0x1105, %rdi\n  movabsq $0x1106, %r8\n  movabsq $0x1107, %r9\n  movabsq $0x1108, %r10\n"
    "  movabsq $0x1109, %r11\n  movabsq $0x110a, %r12\n  movabsq $0x110b, %r13\n  movabsq $0x110c, %r14\n"
    "  callq ____chkstk_darwin\n"
    "  movq %rax, 0(%r15)\n  movq %rbx, 8(%r15)\n  movq %rcx, 16(%r15)\n  movq %rdx, 24(%r15)\n"
    "  movq %rsi, 32(%r15)\n  movq %rdi, 40(%r15)\n  movq %r8, 48(%r15)\n  movq %r9, 56(%r15)\n"
    "  movq %r10, 64(%r15)\n  movq %r11, 72(%r15)\n  movq %r12, 80(%r15)\n  movq %r13, 88(%r15)\n"
    "  movq %r14, 96(%r15)\n"
    "  movq %rbp, %rax\n  subq %rsp, %rax\n  movq %rax, 128(%r15)\n"
    "  addq $8, %rsp\n  popq %r15\n  popq %r14\n  popq %r13\n  popq %r12\n  popq %rbx\n  popq %rbp\n  retq\n"
    ".globl _stack_call\n"
    "_stack_call:\n"
    "  pushq %rbx\n  movq %rsp, %rbx\n  movq %rdi, %rsp\n  movq %rsi, %rax\n  callq ____chkstk_darwin\n"
    "  movq %rbx, %rsp\n  popq %rbx\n  retq\n");
#define SAVED 13 /* rax, rbx, rcx, rdx, rsi, rdi, r8 to r14 */
#define VALUE(i) (0x1100u + (i))
#define STACK_DISTANCE 48 /* the frame of regs: rbp, five registers and the alignment */
#elif defined(__aarch64__)
__asm__(
    ".text\n"
    ".globl _regs\n"
    "_regs:\n"
    "  stp x29, x30, [sp, #-48]!\n  mov x29, sp\n  stp x19, x20, [sp, #16]\n  str x21, [sp, #32]\n"
    "  mov x19, x1\n  mov x9, x0\n  mov x20, sp\n"
    "  mov x2, #0x1102\n  mov x3, #0x1103\n  mov x4, #0x1104\n  mov x5, #0x1105\n  mov x6, #0x1106\n"
    "  mov x7, #0x1107\n  mov x8, #0x1108\n  mov x10, #0x110a\n  mov x11, #0x110b\n  mov x12, #0x110c\n"
    "  mov x13, #0x110d\n  mov x14, #0x110e\n  mov x15, #0x110f\n  mov x21, #0x1115\n"
    "  bl ___chkstk_darwin\n"
    "  stp x2, x3, [x19, #16]\n  stp x4, x5, [x19, #32]\n  stp x6, x7, [x19, #48]\n  stp x8, x9, [x19, #64]\n"
    "  stp x10, x11, [x19, #80]\n  stp x12, x13, [x19, #96]\n  stp x14, x15, [x19, #112]\n  str x21, [x19, #8]\n"
    "  str xzr, [x19]\n"
    "  mov x0, sp\n  sub x0, x20, x0\n  str x0, [x19, #128]\n"
    "  ldr x21, [sp, #32]\n  ldp x19, x20, [sp, #16]\n  ldp x29, x30, [sp], #48\n  ret\n"
    ".globl _stack_call\n"
    "_stack_call:\n"
    "  stp x29, x30, [sp, #-32]!\n  mov x29, sp\n  str x19, [sp, #16]\n"
    "  mov x19, sp\n  mov sp, x0\n  mov x9, x1\n  bl ___chkstk_darwin\n  mov sp, x19\n"
    "  ldr x19, [sp, #16]\n  ldp x29, x30, [sp], #32\n  ret\n");
// out[1] is x21 (callee-saved), out[2..15] are x2..x15 (x9 is the size); out[0] is not used.
#define SAVED 15
static const int saved_index[SAVED] = {1, 2, 3, 4, 5, 6, 7, 8, 10, 11, 12, 13, 14, 15, 9};
#define VALUE(i) ((i) == 1 ? 0x1115u : 0x1100u + (i))
#define STACK_DISTANCE 0
#else
#error "chkstk.c: x86_64, arm64 and arm64_32 only"
#endif

// Pointers travel as u64: the upper half of a 32-bit argument register is undefined on arm64_32.
extern void regs(u64 size, u64 out);
extern void stack_call(u64 top, u64 size);

int main(void) {
  const char* mode = getenv("MODE");

  if (!mode || !*mode) {
    u64 out[NREGS + 1];
    size_t sizes[] = {0, 1, 4095, 4096, 4097, 8192, 300000};

    for (unsigned k = 0; k < sizeof sizes / sizeof *sizes; k++) {
      memset(out, 0xee, sizeof out);
      regs(sizes[k], (u64)(uintptr_t)out);
#if defined(__x86_64__)
      if (out[0] != sizes[k]) {
        printf("FAIL size %zu: rax is %llx\n", sizes[k], out[0]);
        return 1;
      }
      for (int i = 1; i < SAVED; i++)
        if (out[i] != VALUE(i)) {
          printf("FAIL size %zu: register %d is %llx, want %x\n", sizes[k], i, out[i], VALUE(i));
          return 2;
        }
#else
      for (int j = 0; j < SAVED; j++) {
        int i = saved_index[j];
        u64 want = i == 9 ? sizes[k] : VALUE(i);

        if (out[i] != want) {
          printf("FAIL size %zu: x%d is %llx, want %llx\n", sizes[k], i == 1 ? 21 : i, out[i], want);
          return 2;
        }
      }
#endif
      if (out[NREGS] != STACK_DISTANCE) {
        printf("FAIL size %zu: the stack pointer moved (%llx)\n", sizes[k], out[NREGS]);
        return 3;
      }
    }
    puts("chkstk: ok");
    return 0;
  }

  size_t page = (size_t)getpagesize();
  char* region = mmap(0, 16 * page, PROT_READ | PROT_WRITE, MAP_PRIVATE | MAP_ANON, -1, 0);

  if (region == MAP_FAILED)
    return 10;

  if (!strcmp(mode, "hole") && munmap(region + 6 * page, page))
    return 11;

  // the top of the region is the stack pointer; the probe spans 12 pages down to the page at region + 4 * page
  stack_call((u64)(uintptr_t)(region + 16 * page), 12 * page);
  puts("chkstk: probe passed");
  return 0;
}
