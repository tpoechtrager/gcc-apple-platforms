/* Exceptions in several threads at the same time. Every thread has its own chain of registered SJLJ frames, and the
   threads switch while their frames are registered. A chain that the threads share makes a search walk through
   the frames of other threads.
   armv6, armv7 and armv7s unwind with SJLJ. The test registers its frames by hand, as the code that Clang emits
   does, because the static runtime has no personality routine. armv7k unwinds with DWARF and runs forced
   unwinds with cleanup handlers instead; it passes either way. Build with -fexceptions. */
#include <pthread.h>
#include <sched.h>
#include <setjmp.h>
#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <unwind.h>

#define NTHREADS 4
#define ROUNDS 5

struct ctx {
  struct _Unwind_Exception exc;
  int order[4], n;
#if !__USING_SJLJ_EXCEPTIONS__
  jmp_buf jb;
#endif
};

#if __USING_SJLJ_EXCEPTIONS__

/* The function context of the SJLJ unwinder (libunwind/src/Unwind-sjlj.c), 32-bit layout. */
struct fc {
  struct fc* prev;
  uint32_t resume_location;
  uint32_t resume_parameters[4];
  _Unwind_Reason_Code (*personality)(int, _Unwind_Action, uint64_t, struct _Unwind_Exception*, struct _Unwind_Context*);
  uintptr_t lsda;
  void* jbuf[5];
};

/* lsda is 0 for a frame that only cleans up and 1 for the frame that catches. */
static _Unwind_Reason_Code personality(int version, _Unwind_Action actions, uint64_t cls,
                                       struct _Unwind_Exception* exc, struct _Unwind_Context* uc) {
  struct fc* f = (struct fc*)uc;

  sched_yield();
  if (actions & _UA_SEARCH_PHASE)
    return f->lsda ? _URC_HANDLER_FOUND : _URC_CONTINUE_UNWIND;
  f->resume_parameters[0] = (uint32_t)(uintptr_t)exc;
  return _URC_INSTALL_CONTEXT;
}

/* Runs NEXT in a frame that registers itself. Cleanup frames note their ID and go on unwinding, the catching frame
   (ID 1) returns. */
static void __attribute__((noinline)) frame(struct ctx* c, int id, void (*next)(struct ctx*)) {
  struct fc f;

  f.personality = personality;
  f.lsda = id == 1;
  f.resume_location = 1;
  _Unwind_SjLj_Register((void*)&f);
  if (__builtin_setjmp(f.jbuf) == 0) {
    next(c);
    _Unwind_SjLj_Unregister((void*)&f);
    return;
  }
  c->order[c->n++] = id;
  _Unwind_SjLj_Unregister((void*)&f);
  if (id == 1)
    return;
  _Unwind_SjLj_Resume((struct _Unwind_Exception*)(uintptr_t)f.resume_parameters[0]);
}

static void __attribute__((noinline)) leaf(struct ctx* c) {
  for (int i = 0; i < 3; i++)
    sched_yield();
  _Unwind_SjLj_RaiseException(&c->exc);
  abort();
}

static void __attribute__((noinline)) mid(struct ctx* c) {
  frame(c, 3, leaf);
}

static void __attribute__((noinline)) top(struct ctx* c) {
  frame(c, 2, mid);
}

static int run(struct ctx* c) {
  c->n = 0;
  c->exc.exception_class = 0;
  frame(c, 1, top);
  return c->n == 3 && c->order[0] == 3 && c->order[1] == 2 && c->order[2] == 1;
}

#else

static void note2(struct ctx** c) {
  sched_yield();
  (*c)->order[(*c)->n++] = 2;
}

static void note3(struct ctx** c) {
  sched_yield();
  (*c)->order[(*c)->n++] = 3;
}

static _Unwind_Reason_Code stop(int version, _Unwind_Action actions, uint64_t cls, struct _Unwind_Exception* ex,
                                struct _Unwind_Context* uc, void* arg) {
  sched_yield();
  if (actions & _UA_END_OF_STACK)
    longjmp(((struct ctx*)arg)->jb, 1);
  return _URC_NO_REASON;
}

static void __attribute__((noinline)) leaf(struct ctx* c) {
  struct ctx* p __attribute__((cleanup(note3))) = c;

  for (int i = 0; i < 3; i++)
    sched_yield();
  _Unwind_ForcedUnwind(&c->exc, stop, c);
  abort();
}

static void __attribute__((noinline)) mid(struct ctx* c) {
  struct ctx* p __attribute__((cleanup(note2))) = c;

  leaf(c);
  abort();
}

static int run(struct ctx* c) {
  c->n = 0;
  if (setjmp(c->jb) == 0) {
    mid(c);
    abort();
  }
  return c->n == 2 && c->order[0] == 3 && c->order[1] == 2;
}

#endif

static void* work(void* arg) {
  int bad = 0;

  for (int r = 0; r < ROUNDS; r++)
    if (!run(arg))
      bad = 1;
  return (void*)(long)bad;
}

int main(void) {
  static struct ctx cx[NTHREADS];
  pthread_t t[NTHREADS];
  int errors = 0;

  for (int i = 0; i < NTHREADS; i++)
    pthread_create(&t[i], 0, work, &cx[i]);
  for (int i = 0; i < NTHREADS; i++) {
    void* r;

    pthread_join(t[i], &r);
    errors += r != 0;
  }
  printf("errors %d\n", errors);
  return errors;
}
