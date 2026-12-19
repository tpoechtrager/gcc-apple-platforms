/* The complete state of a thread survives preemption and thread switches: general registers, the carry flag
   and all FP and SIMD registers. Each thread runs the same chain of additions that mixes all of them, from its
   own seed. The main thread computes the result of every seed first (alone, so nothing interrupts it). Threads
   never yield, so with --native only the timer ends their turns. ROUNDS in the environment sets the length. */
#include <pthread.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#define N 4
#if defined(__ARM_NEON__) || defined(__ARM_NEON)
#define HAVE_NEON 1
#endif
#if defined(__arm__)
typedef unsigned gw;
#else
typedef unsigned long long gw;
#endif
#if defined(__x86_64__)
#define NFP 32 /* xmm0-xmm15 */
#elif defined(__aarch64__)
#define NFP 64 /* v0-v31 */
#else
#define NFP 64 /* d0-d31 */
#endif
struct state
{
  gw g[5];
  gw cf;
  unsigned long long fp[NFP] __attribute__((aligned(16)));
};
/* One block: load the state, run a long chain that uses every register and the carry flag, store the state. */
static void block(struct state *s)
{
#if defined(__x86_64__)
  __asm__ volatile(
      "movdqu 0(%[f]), %%xmm0\n"
      "movdqu 16(%[f]), %%xmm1\n"
      "movdqu 32(%[f]), %%xmm2\n"
      "movdqu 48(%[f]), %%xmm3\n"
      "movdqu 64(%[f]), %%xmm4\n"
      "movdqu 80(%[f]), %%xmm5\n"
      "movdqu 96(%[f]), %%xmm6\n"
      "movdqu 112(%[f]), %%xmm7\n"
      "movdqu 128(%[f]), %%xmm8\n"
      "movdqu 144(%[f]), %%xmm9\n"
      "movdqu 160(%[f]), %%xmm10\n"
      "movdqu 176(%[f]), %%xmm11\n"
      "movdqu 192(%[f]), %%xmm12\n"
      "movdqu 208(%[f]), %%xmm13\n"
      "movdqu 224(%[f]), %%xmm14\n"
      "movdqu 240(%[f]), %%xmm15\n"
      "movq 0(%[g]), %%rbx\n movq 8(%[g]), %%r12\n movq 16(%[g]), %%r13\n movq 24(%[g]), %%r14\n"
      "movq 32(%[g]), %%r15\n"
      "btq $0, 40(%[g])\n"
      ".rept 150\n"
      "adcq %%r12, %%rbx\n adcq %%r13, %%r12\n adcq %%r14, %%r13\n adcq %%r15, %%r14\n adcq %%rbx, %%r15\n"
      "paddq %%xmm1, %%xmm0\n"
      "paddq %%xmm2, %%xmm1\n"
      "paddq %%xmm3, %%xmm2\n"
      "paddq %%xmm4, %%xmm3\n"
      "paddq %%xmm5, %%xmm4\n"
      "paddq %%xmm6, %%xmm5\n"
      "paddq %%xmm7, %%xmm6\n"
      "paddq %%xmm8, %%xmm7\n"
      "paddq %%xmm9, %%xmm8\n"
      "paddq %%xmm10, %%xmm9\n"
      "paddq %%xmm11, %%xmm10\n"
      "paddq %%xmm12, %%xmm11\n"
      "paddq %%xmm13, %%xmm12\n"
      "paddq %%xmm14, %%xmm13\n"
      "paddq %%xmm15, %%xmm14\n"
      "paddq %%xmm0, %%xmm15\n"
      ".endr\n"
      "setc %%al\n movzbl %%al, %%eax\n movq %%rax, 40(%[g])\n"
      "movq %%rbx, 0(%[g])\n movq %%r12, 8(%[g])\n movq %%r13, 16(%[g])\n movq %%r14, 24(%[g])\n"
      "movq %%r15, 32(%[g])\n"
      "movdqu %%xmm0, 0(%[f])\n"
      "movdqu %%xmm1, 16(%[f])\n"
      "movdqu %%xmm2, 32(%[f])\n"
      "movdqu %%xmm3, 48(%[f])\n"
      "movdqu %%xmm4, 64(%[f])\n"
      "movdqu %%xmm5, 80(%[f])\n"
      "movdqu %%xmm6, 96(%[f])\n"
      "movdqu %%xmm7, 112(%[f])\n"
      "movdqu %%xmm8, 128(%[f])\n"
      "movdqu %%xmm9, 144(%[f])\n"
      "movdqu %%xmm10, 160(%[f])\n"
      "movdqu %%xmm11, 176(%[f])\n"
      "movdqu %%xmm12, 192(%[f])\n"
      "movdqu %%xmm13, 208(%[f])\n"
      "movdqu %%xmm14, 224(%[f])\n"
      "movdqu %%xmm15, 240(%[f])\n"
      :
      : [g] "r"(s->g), [f] "r"(s->fp)
      : "rax", "rbx", "r12", "r13", "r14", "r15", "xmm0", "xmm1", "xmm2", "xmm3", "xmm4", "xmm5", "xmm6", "xmm7", "xmm8", "xmm9", "xmm10", "xmm11", "xmm12", "xmm13", "xmm14", "xmm15", "cc", "memory");
#elif defined(__aarch64__)
  unsigned long long g = (unsigned long long) (__UINTPTR_TYPE__) s->g, f = (unsigned long long) (__UINTPTR_TYPE__) s->fp;
  __asm__ volatile(
      "ldp x19, x20, [%[g]]\n ldp x21, x22, [%[g], #16]\n ldr x23, [%[g], #32]\n ldr x9, [%[g], #40]\n"
      "cmp x9, #1\n"
      "ldp q0, q1, [%[f], #0]\n"
      "ldp q2, q3, [%[f], #32]\n"
      "ldp q4, q5, [%[f], #64]\n"
      "ldp q6, q7, [%[f], #96]\n"
      "ldp q8, q9, [%[f], #128]\n"
      "ldp q10, q11, [%[f], #160]\n"
      "ldp q12, q13, [%[f], #192]\n"
      "ldp q14, q15, [%[f], #224]\n"
      "ldp q16, q17, [%[f], #256]\n"
      "ldp q18, q19, [%[f], #288]\n"
      "ldp q20, q21, [%[f], #320]\n"
      "ldp q22, q23, [%[f], #352]\n"
      "ldp q24, q25, [%[f], #384]\n"
      "ldp q26, q27, [%[f], #416]\n"
      "ldp q28, q29, [%[f], #448]\n"
      "ldp q30, q31, [%[f], #480]\n"
      ".rept 150\n"
      "adcs x19, x19, x20\n adcs x20, x20, x21\n adcs x21, x21, x22\n adcs x22, x22, x23\n adcs x23, x23, x19\n"
      "add v0.2d, v0.2d, v1.2d\n"
      "add v1.2d, v1.2d, v2.2d\n"
      "add v2.2d, v2.2d, v3.2d\n"
      "add v3.2d, v3.2d, v4.2d\n"
      "add v4.2d, v4.2d, v5.2d\n"
      "add v5.2d, v5.2d, v6.2d\n"
      "add v6.2d, v6.2d, v7.2d\n"
      "add v7.2d, v7.2d, v8.2d\n"
      "add v8.2d, v8.2d, v9.2d\n"
      "add v9.2d, v9.2d, v10.2d\n"
      "add v10.2d, v10.2d, v11.2d\n"
      "add v11.2d, v11.2d, v12.2d\n"
      "add v12.2d, v12.2d, v13.2d\n"
      "add v13.2d, v13.2d, v14.2d\n"
      "add v14.2d, v14.2d, v15.2d\n"
      "add v15.2d, v15.2d, v16.2d\n"
      "add v16.2d, v16.2d, v17.2d\n"
      "add v17.2d, v17.2d, v18.2d\n"
      "add v18.2d, v18.2d, v19.2d\n"
      "add v19.2d, v19.2d, v20.2d\n"
      "add v20.2d, v20.2d, v21.2d\n"
      "add v21.2d, v21.2d, v22.2d\n"
      "add v22.2d, v22.2d, v23.2d\n"
      "add v23.2d, v23.2d, v24.2d\n"
      "add v24.2d, v24.2d, v25.2d\n"
      "add v25.2d, v25.2d, v26.2d\n"
      "add v26.2d, v26.2d, v27.2d\n"
      "add v27.2d, v27.2d, v28.2d\n"
      "add v28.2d, v28.2d, v29.2d\n"
      "add v29.2d, v29.2d, v30.2d\n"
      "add v30.2d, v30.2d, v31.2d\n"
      "add v31.2d, v31.2d, v0.2d\n"
      ".endr\n"
      "cset x9, cs\n"
      "stp x19, x20, [%[g]]\n stp x21, x22, [%[g], #16]\n str x23, [%[g], #32]\n str x9, [%[g], #40]\n"
      "stp q0, q1, [%[f], #0]\n"
      "stp q2, q3, [%[f], #32]\n"
      "stp q4, q5, [%[f], #64]\n"
      "stp q6, q7, [%[f], #96]\n"
      "stp q8, q9, [%[f], #128]\n"
      "stp q10, q11, [%[f], #160]\n"
      "stp q12, q13, [%[f], #192]\n"
      "stp q14, q15, [%[f], #224]\n"
      "stp q16, q17, [%[f], #256]\n"
      "stp q18, q19, [%[f], #288]\n"
      "stp q20, q21, [%[f], #320]\n"
      "stp q22, q23, [%[f], #352]\n"
      "stp q24, q25, [%[f], #384]\n"
      "stp q26, q27, [%[f], #416]\n"
      "stp q28, q29, [%[f], #448]\n"
      "stp q30, q31, [%[f], #480]\n"
      :
      : [g] "r"(g), [f] "r"(f)
      : "x9", "x19", "x20", "x21", "x22", "x23", "v0", "v1", "v2", "v3", "v4", "v5", "v6", "v7", "v8", "v9", "v10", "v11", "v12", "v13", "v14", "v15", "v16", "v17", "v18", "v19", "v20", "v21", "v22", "v23", "v24", "v25", "v26", "v27", "v28", "v29", "v30", "v31", "cc", "memory");
#else
  __asm__ volatile(
      "mov r12, %[g]\n ldmia r12, {r4, r5, r6, r8, r10}\n ldr r0, [r12, #20]\n"
      "cmp r0, #1\n"
#ifdef HAVE_NEON
      "mov r12, %[f]\n vldmia r12!, {d0-d15}\n vldmia r12!, {d16-d31}\n"
#endif
      ".rept 150\n"
      "adcs r4, r4, r5\n adcs r5, r5, r6\n adcs r6, r6, r8\n adcs r8, r8, r10\n adcs r10, r10, r4\n"
#ifdef HAVE_NEON
      "vadd.i64 q0, q0, q1\n"
      "vadd.i64 q1, q1, q2\n"
      "vadd.i64 q2, q2, q3\n"
      "vadd.i64 q3, q3, q4\n"
      "vadd.i64 q4, q4, q5\n"
      "vadd.i64 q5, q5, q6\n"
      "vadd.i64 q6, q6, q7\n"
      "vadd.i64 q7, q7, q8\n"
      "vadd.i64 q8, q8, q9\n"
      "vadd.i64 q9, q9, q10\n"
      "vadd.i64 q10, q10, q11\n"
      "vadd.i64 q11, q11, q12\n"
      "vadd.i64 q12, q12, q13\n"
      "vadd.i64 q13, q13, q14\n"
      "vadd.i64 q14, q14, q15\n"
      "vadd.i64 q15, q15, q0\n"
#endif
      ".endr\n"
      "mov r0, #0\n adc r0, r0, #0\n"
#ifdef HAVE_NEON
      "mov r12, %[f]\n vstmia r12!, {d0-d15}\n vstmia r12!, {d16-d31}\n"
#endif
      "mov r12, %[g]\n stmia r12, {r4, r5, r6, r8, r10}\n str r0, [r12, #20]\n"
      :
      : [g] "r"(s->g), [f] "r"(s->fp)
      : "r0", "r4", "r5", "r6", "r8", "r10", "r12",
#ifdef HAVE_NEON
      "q0", "q1", "q2", "q3", "q4", "q5", "q6", "q7", "q8", "q9", "q10", "q11", "q12", "q13", "q14", "q15",
#endif
      "cc", "memory");
#endif
}
static void init(struct state *s, unsigned long long seed)
{
  unsigned long long x = seed * 0x9e3779b97f4a7c15ull + 1;
  memset(s, 0, sizeof *s);
  for (size_t i = 0; i < sizeof s->g; i++)
    {
      x ^= x << 13, x ^= x >> 7, x ^= x << 17;
      ((unsigned char *) s->g)[i] = (unsigned char) x;
    }
  for (size_t i = 0; i < sizeof s->fp; i++)
    {
      x ^= x << 13, x ^= x >> 7, x ^= x << 17;
      ((unsigned char *) s->fp)[i] = (unsigned char) x;
    }
  s->cf = (gw) (seed & 1);
}
static int rounds = 100;
static void run(struct state *s)
{
  for (int i = 0; i < rounds; i++)
    block(s);
}
static struct state ref[N], got[N];
static void *work(void *arg)
{
  long id = (long) arg;
  init(&got[id], id + 1);
  run(&got[id]);
  return 0;
}
/* Atomic increments with compare-and-swap (ldrex/strex, ldxr/stxr, lock cmpxchg): no increment may get lost. */
static long counter;
static int cas_rounds = 2000;
static void *count(void *arg)
{
  (void) arg;
  for (int i = 0; i < cas_rounds; i++)
    {
      long old = __atomic_load_n(&counter, __ATOMIC_RELAXED);
      while (!__atomic_compare_exchange_n(&counter, &old, old + 1, 0, __ATOMIC_ACQ_REL, __ATOMIC_RELAXED))
        ;
    }
  return 0;
}
int main(void)
{
  const char *e = getenv("ROUNDS");
  if (e)
    rounds = atoi(e), cas_rounds = rounds * 50;
  pthread_t t[N];
  int bad = 0;
  for (long i = 0; i < N; i++)
    {
      init(&ref[i], i + 1);
      run(&ref[i]);
    }
  for (long i = 0; i < N; i++)
    pthread_create(&t[i], 0, work, (void *) i);
  for (int i = 0; i < N; i++)
    pthread_join(t[i], 0);
  for (int i = 0; i < N; i++)
    if (memcmp(&ref[i], &got[i], sizeof ref[i]))
      {
        printf("thread %d: the state differs from the run without switches\n", i);
        bad = 1;
      }
  for (long i = 0; i < N; i++)
    pthread_create(&t[i], 0, count, 0);
  for (int i = 0; i < N; i++)
    pthread_join(t[i], 0);
  if (counter != (long) N * cas_rounds)
    {
      printf("counter %ld, expected %ld\n", counter, (long) N * cas_rounds);
      bad = 1;
    }
  if (!bad)
    puts("ok");
  return bad;
}
