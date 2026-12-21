
/* Helper for emu-run --native: one source for 32-bit ARM (helper32), aarch64 (helper64) and x86_64
 * (helper-x86_64). A static Linux program without libc. The loader (src/loader/cpu/native/) starts it with
 * a socket (descriptor 3, SOCK_SEQPACKET). The loader sends the memory of the Mach-O program as memfds (one per mapping, passed with
 * SCM_RIGHTS); the helper maps them at the addresses of the program, installs a seccomp filter and jumps into
 * the program. A system call of the program (anything outside this image) does not run: the filter returns
 * SECCOMP_RET_TRAP, the kernel sends SIGSYS, and the handler passes the registers to the loader and puts the
 * answer back into the interrupted context.
 *   loader -> helper: u64 nops, u64 run, register block, nops * (u64 kind, address, size, protection);
 *                     kinds: 0 map (the next descriptor of the message, shared), 1 protect, 2 unmap,
 *                     3 map a file privately (the next descriptor; the low byte of the protection is the protection, the
 *                     rest is the file offset in 4 KB pages),
 *                     4 save the context of the interrupted thread into slot `address`, 5 load the context of slot
 *                     `address` into it, 6 time slice in microseconds (`address`; 0: no preemption),
 *                     7 start a thread (the next descriptor is the thread's own channel; address = pc, size = sp)
 *                     followed by 8 (address = first and size = second
 *                     argument), 9 real threads from now on (address = size of a guest word).
 *                     run = 1 ends the message series: continue the program with this register block.
 *   helper -> loader: the register block (system call number in the slot of the architecture), then a u64 kind
 *                     (0: system call, 1: the time slice ended, 2: the thread ends).
 * With real threads (op 9) every thread of the program is a thread of this process with a channel of its own, and a
 * message that has operations carries a sequence number (the third word of the header): threads apply the
 * operations in the order of the numbers. emu_fwait, emu_fwake, emu_tyield and emu_texit do not go to the loader:
 * the handler runs futex and sched_yield itself, and a thread that ends clears and wakes its tid word, tells the
 * loader and exits.
 * A context is what the register block does not hold: all other general registers, the flags (eflags, pstate,
 * cpsr) and the FP and SIMD registers (slot 0: the state at the start of the program, for new threads). The
 * loader keeps the contexts of the threads that do not run; the helper keeps one slot for each.
 * The time slice is a one-shot timer (SIGALRM) that the helper arms each time it continues the program.
 * The register block has REGS slots: r0-r12, sp, lr, pc (32-bit words) on ARM; x0-x30, sp, pc on aarch64;
 * rax, rdi, rsi, rdx, r10, r8, r9, rsp, rcx, r11, rip, -, rbp on x86_64 (64-bit words). */
#if defined(__arm__)
typedef unsigned int reg_t;
#define REGS 16
#define AUDIT_ARCH 0x40000028u
#define NR_read 3
#define NR_write 4
#define NR_close 6
#define NR_munmap 91
#define NR_mprotect 125
#define NR_mmap 192 /* mmap2: offset in pages */
#define NR_prctl 172
#define NR_sigaction 174
#define NR_sigaltstack 186
#define NR_recvmsg 297
#define NR_seccomp 383
#define NR_exit_group 248
#define NR_setitimer 104
#define NR_sigtimedwait 177
#define NR_getpid 20
#define NR_kill 37
#define NR_futex 240
#define NR_sigprocmask 175
#define NR_exit 1
#define NR_sched_yield 158
#define NR_sched_getaffinity 242
#define NR_clock_gettime 263
#define S_NUM 12
#define S_A0 0
#define S_PC 15
#define S_SP 13
#define S_RET 0
#elif defined(__aarch64__)
typedef unsigned long reg_t;
#define REGS 33
#define AUDIT_ARCH 0xc00000b7u
#define NR_read 63
#define NR_write 64
#define NR_close 57
#define NR_munmap 215
#define NR_mprotect 226
#define NR_mmap 222
#define NR_prctl 167
#define NR_sigaction 134
#define NR_sigaltstack 132
#define NR_recvmsg 212
#define NR_seccomp 277
#define NR_exit_group 94
#define NR_setitimer 103
#define NR_sigtimedwait 137
#define NR_getpid 172
#define NR_kill 129
#define NR_futex 98
#define NR_sigprocmask 135
#define NR_exit 93
#define NR_sched_yield 124
#define NR_sched_getaffinity 123
#define NR_clock_gettime 113
#define S_NUM 16
#define S_A0 0
#define S_PC 32
#define S_SP 31
#define S_RET 0
#elif defined(__x86_64__)
typedef unsigned long reg_t;
#define REGS 16
#define AUDIT_ARCH 0xc000003eu
#define NR_read 0
#define NR_write 1
#define NR_close 3
#define NR_munmap 11
#define NR_mprotect 10
#define NR_mmap 9
#define NR_prctl 157
#define NR_sigaction 13
#define NR_sigaltstack 131
#define NR_recvmsg 47
#define NR_seccomp 317
#define NR_exit_group 231
#define NR_setitimer 38
#define NR_sigtimedwait 128
#define NR_getpid 39
#define NR_kill 62
#define NR_futex 202
#define NR_sigprocmask 14
#define NR_exit 60
#define NR_sched_yield 24
#define NR_sched_getaffinity 204
#define NR_clock_gettime 228
#define S_NUM 0
#define S_A0 1
#define S_PC 10
#define S_SP 7
#define S_RET 0
#else
#error "unsupported architecture"
#endif

typedef unsigned int u32;
typedef unsigned long long u64;
typedef unsigned long uptr;

#define FD_SOCK 3
#define MAXOPS 128
#define SIGSYS 31
#define SIGALRM 14
#define NSLOTS 4112 /* contexts: one for the start of the program, one for each thread that does not run */

#if defined(__arm__)
static inline long sc(long n, long a, long b, long c, long d, long e, long f) {
  register long r7 __asm__("r7") = n;
  register long r0 __asm__("r0") = a;
  register long r1 __asm__("r1") = b;
  register long r2 __asm__("r2") = c;
  register long r3 __asm__("r3") = d;
  register long r4 __asm__("r4") = e;
  register long r5 __asm__("r5") = f;
  __asm__ volatile("svc #0"
                   : "+r"(r0)
                   : "r"(r7), "r"(r1), "r"(r2), "r"(r3), "r"(r4), "r"(r5)
                   : "memory");

  return r0;
}
#elif defined(__aarch64__)
static inline long sc(long n, long a, long b, long c, long d, long e, long f) {
  register long x8 __asm__("x8") = n;
  register long x0 __asm__("x0") = a;
  register long x1 __asm__("x1") = b;
  register long x2 __asm__("x2") = c;
  register long x3 __asm__("x3") = d;
  register long x4 __asm__("x4") = e;
  register long x5 __asm__("x5") = f;
  __asm__ volatile("svc #0"
                   : "+r"(x0)
                   : "r"(x8), "r"(x1), "r"(x2), "r"(x3), "r"(x4), "r"(x5)
                   : "memory");

  return x0;
}
#else
static inline long sc(long n, long a, long b, long c, long d, long e, long f) {
  register long r10 __asm__("r10") = d;
  register long r8 __asm__("r8") = e;
  register long r9 __asm__("r9") = f;
  long r;
  __asm__ volatile("syscall"
                   : "=a"(r)
                   : "0"(n), "D"(a), "S"(b), "d"(c), "r"(r10), "r"(r8), "r"(r9)
                   : "rcx", "r11", "memory");

  return r;
}
#endif

__attribute__((noreturn)) static void die(int code) {
  for (;;)
    sc(NR_exit_group, code, 0, 0, 0, 0, 0);
}

extern char __base[], __end[];  /* the image of the helper (helper.ld) */
extern void emu_restorer(void); /* rt_sigreturn, inside the image */
extern void emu_jump(reg_t* regs) __attribute__((noreturn));
/* clone(flags, stack, ctid) in the image, then FN(ARG) on the new stack in the child. */
extern long emu_clone(unsigned long flags, void* stack, void* ctid, void (*fn)(void*), void* arg);

#define POOL 65536 /* the memory of one thread: its state at the start, the stack below it (also the signal stack) */
#define NHT 4104   /* threads at a time: the 4096 of the runtime, one more and some that have ended */
#define HDR 8192   /* the state of a thread is in the first HDR bytes of its memory */

/* The state of a thread of the helper. Without real threads there is one, slot 0. */
struct hthr {
  int sock;      /* the channel of the thread to the loader */
  int claimed;   /* in use (a slot is free again when the kernel has cleared its tid word) */
  void* cur_uc;  /* the context of the signal that is being handled: the interrupted thread */
  volatile u32 alive; /* 1 while the thread exists; the kernel clears it when the thread has ended (CLONE_CHILD_CLEARTID) */
  /* The register block and, behind it, the kind of the message to the loader: one message. */
  struct {
    reg_t r[REGS];
    u64 kind;
  } out;
  char buf[24 + REGS * 8 + MAXOPS * 32] __attribute__((aligned(8)));
  char ctl[MAXOPS * 4 + 64] __attribute__((aligned(8)));
};
static char pool[NHT][POOL] __attribute__((aligned(POOL)));
#define SLOT(i) ((struct hthr*)pool[i])
/* The state of the thread that runs a signal handler: the signal stack of a thread is in its memory. */
#define ME() ((struct hthr*)((uptr)__builtin_frame_address(0) & ~(uptr)(POOL - 1)))

static int real;      /* real threads (op 9) */
static u64 wmask;     /* the mask of a guest word: 0xffffffff for a 32-bit guest */
static volatile u32 applied; /* real threads: the sequence number of the last operations applied */
static u64 slice_us;  /* the time slice, 0: no preemption */
static int capturing; /* the helper takes the start state of the program (slot 0) */
static int spawn_lock;
static int spin_tries; /* polls of the channel before the helper sleeps in recvmsg; 0 with one CPU */
static void ctx_save(void* uc, u64 slot);
static void ctx_restore(void* uc, u64 slot);
static void timer_disarm(void);

struct iovec {
  void* base;
  uptr len;
};

struct msghdr {
  void* name;
  u32 namelen;
  struct iovec* iov;
  uptr iovlen;
  void* control;
  uptr controllen;
  int flags;
};

struct cmsghdr {
  uptr len;
  int level;
  int type;
};

static void wr(struct hthr* t, const void* p, uptr n) {
  const char* c = p;

  while (n) {
    long r = sc(NR_write, t->sock, (long)c, n, 0, 0, 0);

    if (r <= 0)
      die(120);
    c += r;
    n -= r;
  }
}

static void ctx_jump_child(void* arg);

/* A new thread of the program: its state (registers, channel) is in T. */
static int spawn(int sock, u64 pc, u64 sp, u64 a0, u64 a1) {
  struct hthr* c = 0;

  while (__atomic_exchange_n(&spawn_lock, 1, __ATOMIC_ACQUIRE))
    sc(NR_sched_yield, 0, 0, 0, 0, 0, 0);
  for (int i = 1; i < NHT && !c; i++) {
    struct hthr* h = SLOT(i);

    /* Free: never used, or the thread has ended. */
    if (!h->claimed || !h->alive)
      c = h;
  }

  if (!c)
    die(126);
  c->claimed = 1;
  c->sock = sock;
  c->alive = 1;
  c->cur_uc = 0;
  for (int i = 0; i < REGS; i++)
    c->out.r[i] = 0;
  c->out.r[S_PC] = pc;
  c->out.r[S_SP] = sp;
  c->out.r[S_A0] = a0;
  c->out.r[S_A0 + 1] = a1;
  /* CLONE_VM | CLONE_FS | CLONE_FILES | CLONE_SIGHAND | CLONE_THREAD | CLONE_SYSVSEM | CLONE_CHILD_CLEARTID */
  long r = emu_clone(0x100 | 0x200 | 0x400 | 0x800 | 0x10000 | 0x40000 | 0x200000, (char*)c + POOL - 256,
                     (void*)&c->alive, ctx_jump_child, c);
  if (r < 0) {
    c->claimed = 0;
    sc(NR_close, sock, 0, 0, 0, 0, 0); /* the loader's thread for the channel sees the end of it */
  }

  __atomic_store_n(&spawn_lock, 0, __ATOMIC_RELEASE);
  return r < 0;
}

/* One message of the loader: map, protect and unmap what it says; with run set, take its registers. */
static int getmsg(struct hthr* t) {
  char* buf = t->buf;
  char* ctl = t->ctl;
  int spawn_failed = 0;
  struct iovec iov = {buf, sizeof t->buf};
  struct msghdr mh = {0, 0, &iov, 1, ctl, sizeof t->ctl, 0};
  long n = -11; /* EAGAIN */

  /* The loader usually answers within a few microseconds. Waking a sleeping process takes several times that. */
  for (int i = 0; i < spin_tries && n == -11; i++) {
    n = sc(NR_recvmsg, t->sock, (long)&mh, 0x40 /* MSG_DONTWAIT */, 0, 0, 0);
    if (!n) /* the close of the socket may be reported before the last message, see recvBlock in the loader */
      n = -11;
  }
  if (n == -11)
    n = sc(NR_recvmsg, t->sock, (long)&mh, 0, 0, 0, 0);

  if (n < (long)(24 + sizeof t->out.r))
    die(120);
  u64 nops = ((u64*)buf)[0], run = ((u64*)buf)[1], seq = ((u64*)buf)[2];

  if (nops > MAXOPS)
    die(120);
  const u64* op = (const u64*)(buf + 24 + sizeof t->out.r);
  const int* fd = 0;

  if (mh.controllen >= sizeof(struct cmsghdr))
    fd = (const int*)(ctl +
                      (sizeof(struct cmsghdr) + sizeof(uptr) - 1) / sizeof(uptr) * sizeof(uptr));
  /* Real threads: operations of different threads are applied in the order of their numbers. */
  if (seq) {
    u32 a;

    while ((a = __atomic_load_n(&applied, __ATOMIC_ACQUIRE)) != (u32)(seq - 1))
      sc(NR_futex, (long)&applied, 128, a, 0, 0, 0);
  }

  for (u64 i = 0; i < nops; i++, op += 4) {
    long r;

    if (op[0] == 9) {
      real = 1;
      wmask = op[1] == 4 ? 0xffffffffull : ~0ull;
      continue;
    }

    if (op[0] == 7) {
      if (!fd || i + 1 >= nops)
        die(121);
      int sock = *fd++;

      spawn_failed |= spawn(sock, op[1], op[2], op[5], op[6]);
      i++;
      op += 4;
      continue;
    }

    if (op[0] == 10) { /* PR_SET_NAME: the process takes the name of the program */
      sc(NR_prctl, 15, (long)&op[1], 0, 0, 0, 0);
      continue;
    }

    if (op[0] >= 4) {
      if (!t->cur_uc || (op[0] < 6 && op[1] >= NSLOTS))
        die(121);
      if (op[0] == 4) {
        ctx_save(t->cur_uc, op[1]);
      } else if (op[0] == 5) {
        ctx_restore(t->cur_uc, op[1]);
      } else {
        slice_us = op[1];
        if (!slice_us)
          timer_disarm();
      }
      continue;
    }

    if (op[0] == 0) { /* MAP_SHARED | MAP_FIXED */
      if (!fd)
        die(121);
      r = sc(NR_mmap, op[1], op[2], op[3], 0x01 | 0x10, *fd, 0);
      sc(NR_close, *fd++, 0, 0, 0, 0, 0);
    } else if (
        op[0] ==
        3) { /* MAP_PRIVATE | MAP_FIXED of a file; the protection is in the low byte of op[3], the file offset in pages above it */
      if (!fd)
        die(121);
#if defined(__arm__)
      r = sc(NR_mmap, op[1], op[2], op[3] & 0xff, 0x02 | 0x10, *fd,
             (long)(op[3] >> 8)); /* mmap2: pages */
#else
      r = sc(NR_mmap, op[1], op[2], op[3] & 0xff, 0x02 | 0x10, *fd, (long)(op[3] >> 8) * 4096);
#endif
      sc(NR_close, *fd++, 0, 0, 0, 0, 0);
    } else if (op[0] == 1) {
      r = sc(NR_mprotect, op[1], op[2], op[3], 0, 0, 0);
    } else {
      r = sc(NR_munmap, op[1], op[2], 0, 0, 0, 0);
    }

    if (r < 0 && r > -4096)
      die(121);
  }

  if (seq) {
    __atomic_store_n(&applied, (u32)seq, __ATOMIC_RELEASE);
    sc(NR_futex, (long)&applied, 129, 0x7fffffff, 0, 0, 0);
  }

  if (run) {
    const reg_t* src = (const reg_t*)(buf + 24);

    for (int i = 0; i < REGS; i++)
      t->out.r[i] = src[i];
    if (spawn_failed)
      t->out.r[S_RET] = (reg_t)-35; /* EAGAIN of Darwin */
  }

  return run != 0;
}

/* The context of the signal: the register block as the loader sees it. */
#if defined(__arm__)
#define UC_REGS(uc) ((reg_t*)((char*)(uc) + 32)) /* uc_mcontext.arm_r0 ... arm_pc, arm_cpsr: 17 words */
#define CTX_REGS 17
#define CTX_FLAGS 16
#define CTX_FP 304 /* the VFP record of uc_regspace, without its header */
#define TFLAG 0x20u

static void from_uc(reg_t* R, void* uc) {
  reg_t* r = UC_REGS(uc);

  for (int i = 0; i < REGS; i++)
    R[i] = r[i];
  R[15] |= (r[16] >> 5) & 1; /* the Thumb bit travels in bit 0 of the pc, as in Unicorn */
}

static void to_uc(reg_t* R, void* uc) {
  reg_t* r = UC_REGS(uc);

  for (int i = 0; i < REGS; i++)
    r[i] = R[i];
  r[15] = R[15] & ~1u;
  r[16] = (r[16] & ~TFLAG) | ((R[15] & 1) << 5);
}

/* The record with the VFP and NEON registers in uc_regspace: its body, and the size of that. */
static char* fp_area(void* uc, u32* size) {
  char* p = (char*)uc + 232;

  for (char* e = p + 512; p + 8 <= e && *(u32*)p;) {
    if (*(u32*)p == 0x56465001u) {
      *size = *(u32*)(p + 4) - 8;
      return p + 8;
    }
    p += *(u32*)(p + 4);
  }

  *size = 0;
  return 0;
}

static reg_t start_flags(reg_t f) {
  return f & ~0xfe0ffc20u; /* N, Z, C, V, Q, GE, IT and T cleared */
}
#elif defined(__aarch64__)
#define UC_REGS(uc) ((reg_t*)((char*)(uc) + 0xb8)) /* x0-x30, sp, pc, pstate */
#define CTX_REGS 34
#define CTX_FLAGS 33
#define CTX_FP 528 /* fpsr, fpcr and v0-v31 of the fpsimd_context, without its header */

static void from_uc(reg_t* R, void* uc) {
  reg_t* r = UC_REGS(uc);

  for (int i = 0; i < REGS; i++)
    R[i] = r[i];
}

static void to_uc(reg_t* R, void* uc) {
  reg_t* r = UC_REGS(uc);

  for (int i = 0; i < REGS; i++)
    r[i] = R[i];
}

static char* fp_area(void* uc, u32* size) {
  char* p = (char*)uc + 0x1d0; /* uc_mcontext.__reserved: records, each with a header of magic and size */

  for (char* e = p + 4096; p + 8 <= e && *(u32*)p;) {
    if (*(u32*)p == 0x46508001u) {
      *size = 512 + 8;
      return p + 8;
    }
    p += *(u32*)(p + 4);
  }

  *size = 0;
  return 0;
}

static reg_t start_flags(reg_t f) {
  return f & ~0xf0000000ul; /* N, Z, C, V cleared */
}
#else
#define UC_REGS(uc) ((reg_t*)((char*)(uc) + 40)) /* uc_mcontext.gregs up to REG_EFL: 18 words */
#define CTX_REGS 18
#define CTX_FLAGS 17
#define CTX_FP 16384 /* the xsave area of the signal frame (with AMX about 11 KB) */

/* gregs of x86_64 (R8 = 0, R9, R10, R11, R12-R15, RDI = 8, RSI, RBP, RBX, RDX, RAX = 13, RCX, RSP, RIP = 16) for the slots */
static const signed char gi[REGS] = {13, 8, 9, 12, 2, 0, 1, 15, 14, 3, 16, -1, 10, -1, -1, -1};

static void from_uc(reg_t* R, void* uc) {
  const reg_t* g = UC_REGS(uc);

  for (int i = 0; i < REGS; i++)
    R[i] = gi[i] < 0 ? 0 : g[(int)gi[i]];
}

static void to_uc(reg_t* R, void* uc) {
  reg_t* g = UC_REGS(uc);

  for (int i = 0; i < REGS; i++)
    if (gi[i] >= 0)
      g[(int)gi[i]] = R[i];
}

/* The xsave area that uc_mcontext.fpregs points to; its software bytes (at offset 464) give the size. */
static char* fp_area(void* uc, u32* size) {
  char* p = *(char**)((char*)uc + 224);

  if (!p) {
    *size = 0;
    return 0;
  }

  *size = *(u32*)(p + 464) == 0x46505853u ? *(u32*)(p + 480) : 512;
  return p;
}

static reg_t start_flags(reg_t f) {
  (void)f;
  return 0x202; /* IF */
}
#endif

/* The contexts: the general registers and flags of the interrupted thread, and its FP state. */
static struct ctx {
  reg_t r[CTX_REGS];
  u32 fpsize;
  u32 pad;
  char fp[CTX_FP] __attribute__((aligned(64)));
} ctxs[NSLOTS] __attribute__((aligned(64)));

static void copy(void* d, const void* s, uptr n) {
  uptr* dw = d;
  const uptr* sw = s;

  for (n /= sizeof(uptr); n; n--)
    *dw++ = *sw++;
}

static void ctx_save(void* uc, u64 slot) {
  struct ctx* c = &ctxs[slot];
  u32 size;
  char* fp = fp_area(uc, &size);

  if (size > CTX_FP)
    die(125);
  copy(c->r, UC_REGS(uc), sizeof c->r);
  c->fpsize = size;
  if (fp)
    copy(c->fp, fp, size);
}

static void ctx_restore(void* uc, u64 slot) {
  struct ctx* c = &ctxs[slot];
  u32 size;
  char* fp = fp_area(uc, &size);

  copy(UC_REGS(uc), c->r, sizeof c->r);
  if (fp && size == c->fpsize)
    copy(fp, c->fp, size);
}

/* The start state of the program (slot 0), for the threads that start later: no general registers, no flags
 * set, the FP state of a new process. */
static void ctx_start(void* uc) {
  struct ctx* c = &ctxs[0];

  ctx_save(uc, 0);
  c->r[CTX_FLAGS] = start_flags(c->r[CTX_FLAGS]);
  for (int i = 0; i < CTX_REGS; i++)
    if (i != CTX_FLAGS)
      c->r[i] = 0;
}

/* The time slice is a one-shot timer. A SIGALRM that fired while the loader worked is still pending (the
 * handlers block it). It belongs to the slice that ended: take it away before the next slice starts. */
static void drop_alarm(void) {
  static const u64 alrm = 1ull << (SIGALRM - 1);
  static const uptr ts[2];

  sc(NR_sigtimedwait, (long)&alrm, 0, (long)ts, 8, 0, 0);
}

static void timer_disarm(void) {
  static const uptr zero[4];

  sc(NR_setitimer, 0, (long)zero, 0, 0, 0, 0);
  drop_alarm();
}

/* The loader's answer is in the registers of the signal context: continue the program, and start a slice. */
static void resume(struct hthr* t, void* uc) {
  to_uc(t->out.r, uc);

  if (slice_us) {
    uptr val[4] = {0, 0, slice_us / 1000000, slice_us % 1000000};

    drop_alarm();
    sc(NR_setitimer, 0, (long)val, 0, 0, 0, 0);
  }
}

/* Real threads: the calls of the runtime that the helper does itself. Returns 1 when REGS holds the result. */
static int local_call(struct hthr* t, reg_t* r) {
  u64 num = r[S_NUM] & wmask;

  if (num == 0x1011) { /* emu_fwait(address, value, microseconds or -1): 0 woken, 1 timeout, 2 value differs. Not the private futex
                          of the process: the kernel wakes the tid word of a thread that ends with a shared one, and the
                          guest memory is a shared mapping. */
    u64 us = r[S_A0 + 2] & wmask;
    uptr ts[2] = {(uptr)(us / 1000000), (uptr)(us % 1000000 * 1000)};
    long k = sc(NR_futex, (long)(r[S_A0] & wmask), 0, (u32)r[S_A0 + 1], us == wmask ? 0 : (long)ts, 0, 0);

    r[S_RET] = k == -110 ? 1 : k == -11 ? 2 : 0; /* ETIMEDOUT, EAGAIN; a signal or a bad address ends the wait */
    return 1;
  }

  if (num == 0x1012) { /* emu_fwake(address, n or -1): the number woken */
    long n = wmask == 0xffffffffull ? (long)(int)r[S_A0 + 1] : (long)r[S_A0 + 1];
    long k = sc(NR_futex, (long)(r[S_A0] & wmask), 1, n < 0 || n > 0x7fffffff ? 0x7fffffff : n, 0, 0, 0);

    r[S_RET] = k < 0 ? 0 : (reg_t)k;
    return 1;
  }

  if (num == 0x1013) { /* emu_tyield */
    sc(NR_sched_yield, 0, 0, 0, 0, 0, 0);
    return 1;
  }

  if (num == 0x1016) { /* emu_clock(kind): nanoseconds of the Linux clock KIND (0 to 3, as the loader). Low word in the
                          result register, the high word of a 32-bit ARM guest in the second argument register. */
    uptr ts[2];
    u64 ns = 0;

    if (sc(NR_clock_gettime, (long)(r[S_A0] & wmask), (long)ts, 0, 0, 0, 0) == 0)
      ns = (u64)ts[0] * 1000000000ull + ts[1];
    r[S_RET] = (reg_t)ns;
    if (sizeof(reg_t) == 4)
      r[S_A0 + 1] = (reg_t)(ns >> 32);
    return 1;
  }

  if (num == 0x1014) { /* emu_texit(tid): the thread ends. The guest does not use its stack any more (the handler
                          runs on the signal stack), so the word *tid can be cleared and its waiters woken now. */
    u64 tid = r[S_A0] & wmask;

    if (tid) {
      __atomic_store_n((volatile u32*)tid, 0, __ATOMIC_RELEASE);
      sc(NR_futex, (long)tid, 1, 0x7fffffff, 0, 0, 0);
    }

    t->out.kind = 2;
    for (int i = 0; i < REGS; i++)
      t->out.r[i] = r[i];
    wr(t, &t->out, sizeof t->out);
    sc(NR_close, t->sock, 0, 0, 0, 0, 0);
    for (;;)
      sc(NR_exit, 0, 0, 0, 0, 0, 0);
  }

  return 0;
}

/* The program is interrupted in UC (by a system call or the end of the slice): tell the loader, and wait for
 * what it wants to be done. */
static void interrupted(struct hthr* t, void* uc, void* info, u64 kind) {
  t->cur_uc = uc;
  from_uc(t->out.r, uc);
#if defined(__x86_64__)
  if (kind == 0)
    t->out.r[0] = *(unsigned int*)((char*)info + 24); /* si_syscall: the kernel has put -ENOSYS into rax */
#else
  (void)info;
#endif
  if (real && kind == 0 && local_call(t, t->out.r)) {
    to_uc(t->out.r, uc);
    return;
  }

  t->out.kind = kind;
  wr(t, &t->out, sizeof t->out);

  while (!getmsg(t))
    ;
  resume(t, uc);
}

static void on_sigsys(int sig, void* info, void* uc) {
  (void)sig;
  interrupted(ME(), uc, info, 0);
}

static void on_alarm(int sig, void* info, void* uc) {
  (void)sig;

  if (capturing) {
    ctx_start(uc);
    capturing = 0;
    return;
  }

  interrupted(ME(), uc, info, 1);
}

struct ksigaction {
  uptr handler;
  uptr flags;
  uptr restorer;
  uptr mask[8 / sizeof(uptr)];
};

struct stack {
  void* sp;
  int flags;
  uptr size;
};

struct sock_filter {
  unsigned short code;
  unsigned char jt, jf;
  u32 k;
};

struct sock_fprog {
  unsigned short len;
  struct sock_filter* filter;
};

#define BPF_LD_W_ABS 0x20
#define BPF_JEQ_K 0x15
#define BPF_JGE_K 0x35
#define BPF_RET_K 0x06

static void seccomp_install(void) {
  static struct sock_filter f[12];
  int n = 0;
  u64 lo = (uptr)__base, hi = (uptr)__end;

  /* seccomp_data: nr at 0, arch at 4, instruction_pointer at 8 (low word) and 12 (high word) */
  f[n++] = (struct sock_filter){BPF_LD_W_ABS, 0, 0, 4};
  int kill = n++;

  if (sizeof(uptr) == 8) {
    f[n++] = (struct sock_filter){BPF_LD_W_ABS, 0, 0, 12};
    f[n++] = (struct sock_filter){BPF_JEQ_K, 0, 0, (u32)(lo >> 32)}; /* jf: trap, fixed below */
  }

  int hiq = n - 1;
  f[n++] = (struct sock_filter){BPF_LD_W_ABS, 0, 0, 8};
  f[n++] = (struct sock_filter){BPF_JGE_K, 0, 0, (u32)lo};    /* jf: trap */
  f[n++] = (struct sock_filter){BPF_JGE_K, 0, 0, (u32)hi};    /* jt: trap, jf: next */
  f[n++] = (struct sock_filter){BPF_RET_K, 0, 0, 0x7fff0000}; /* ALLOW */
  int trap = n;
  f[n++] = (struct sock_filter){BPF_RET_K, 0, 0, 0x00030000}; /* TRAP */
  f[n++] = (struct sock_filter){BPF_RET_K, 0, 0, 0x80000000}; /* KILL_PROCESS */
  int killi = n - 1;
  f[kill] = (struct sock_filter){BPF_JEQ_K, 0, (unsigned char)(killi - kill - 1), AUDIT_ARCH};

  if (sizeof(uptr) == 8)
    f[hiq].jf = (unsigned char)(trap - hiq - 1);
  int ge1 = trap - 3, ge2 = trap - 2;
  f[ge1].jf = (unsigned char)(trap - ge1 - 1);
  f[ge2].jt = (unsigned char)(trap - ge2 - 1);
  struct sock_fprog p = {(unsigned short)n, f};

  if (sc(NR_prctl, 38, 1, 0, 0, 0, 0)) /* PR_SET_NO_NEW_PRIVS */
    die(122);
  if (sc(NR_seccomp, 1, 0, (long)&p, 0, 0, 0)) /* SECCOMP_SET_MODE_FILTER */
    die(123);
}

/* The first code of a new thread, on its own stack: the signal stack, the default FP control state, then the program. */
static void ctx_jump_child(void* arg) {
  struct hthr* t = arg;
  struct stack st = {(char*)t + HDR, 0, POOL - HDR};

  static const u64 none;

  /* The thread inherits the signal mask of the thread that started it, which is inside the handler of SIGSYS. */
  if (sc(NR_sigaltstack, (long)&st, 0, 0, 0, 0, 0) || sc(NR_sigprocmask, 2, (long)&none, 0, 8, 0, 0))
    die(124);
#if defined(__aarch64__)
  __asm__ volatile("msr s3_3_c4_c4_0, xzr\n\tmsr s3_3_c4_c4_1, xzr" ::: "memory");
#elif defined(__arm__)
  __asm__ volatile(".fpu vfpv3\n\tmov r0, #0\n\tvmsr fpscr, r0" ::: "r0", "memory");
#else
  {
    static const unsigned csr = 0x1f80;

    __asm__ volatile("fninit\n\tldmxcsr %0" ::"m"(csr) : "memory");
  }
#endif
  emu_jump(t->out.r);
}

void helper_main(void) {
  struct hthr* t = SLOT(0);
  struct stack st = {(char*)t + HDR, 0, POOL - HDR};
  /* SA_SIGINFO | SA_ONSTACK | SA_RESTORER. The handlers block SIGALRM: the end of a slice must not interrupt a
   * handler that waits for the loader. */
  struct ksigaction sa = {
      (uptr)on_sigsys, 4 | 0x08000000 | 0x04000000, (uptr)emu_restorer, {1ul << (SIGALRM - 1)}};
  struct ksigaction al = {(uptr)on_alarm, 4 | 0x08000000 | 0x04000000, (uptr)emu_restorer, {0}};

  t->sock = FD_SOCK;
  t->claimed = 1;
  if (sc(NR_sigaltstack, (long)&st, 0, 0, 0, 0, 0) ||
      sc(NR_sigaction, SIGSYS, (long)&sa, 0, 8, 0, 0) ||
      sc(NR_sigaction, SIGALRM, (long)&al, 0, 8, 0, 0))
    die(124);
  sc(NR_prctl, 1, 9, 0, 0, 0, 0); /* PR_SET_PDEATHSIG, SIGKILL: no helper without its loader */
  {
    unsigned char set[128];
    long k = sc(NR_sched_getaffinity, 0, sizeof set, (long)set, 0, 0, 0), cpus = 0;

    for (long i = 0; i < k; i++)
      for (int b = 0; b < 8; b++)
        cpus += set[i] >> b & 1;
#if defined(__x86_64__) /* see spinTries in loader/cpu/native/native.cpp */
    spin_tries = cpus > 1 ? 200 : 0;
#endif
    (void)cpus;
  }
  while (!getmsg(t))
    ;
  /* Take the start state of the program (FP registers and so on) the way a signal sees it. */
  capturing = 1;
  sc(NR_kill, sc(NR_getpid, 0, 0, 0, 0, 0, 0), SIGALRM, 0, 0, 0, 0);
  if (capturing)
    die(125);
  seccomp_install();
  emu_jump(t->out.r);
}
