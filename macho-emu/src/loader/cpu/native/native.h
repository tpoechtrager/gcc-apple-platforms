#pragma once
#include "affinity.h"
#include "cpu/cpu.h"
#include <condition_variable>
#include <exception>
#include <map>
#include <mutex>

namespace native {
// The address range of the helper (native-runner/build-helpers.sh).
struct Area {
  uint64_t lo, hi;
};

struct Slots { // slots of the register block per role
  int nregs;   // words in the block
  int wsize;   // bytes per word
  int pc, lr, sp, fp, num, a[6], ret;
};

// Each operation occupies four words in the message read by native-runner/helper.c.
// MapShared and MapPrivate also consume one descriptor in the ancillary data.
// CtxSave and CtxRestore (address = slot) and SetSlice (address = microseconds) take no descriptor.
// With real threads: Spawn (address = pc, size = sp) takes the descriptor
// of the new thread's channel, SpawnArgs follows it (address and size = the two arguments), RealThreads
// (address = size of a guest word) switches the helper to this mode.
enum MappingOp : uint64_t {
  MapShared = 0,
  Protect = 1,
  Unmap = 2,
  MapPrivate = 3,
  CtxSave = 4,
  CtxRestore = 5,
  SetSlice = 6,
  Spawn = 7,
  SpawnArgs = 8,
  RealThreads = 9,
  SetName = 10 // address, size, prot hold the 24 bytes of the name
};

// The kind of a message of the helper after the register block.
enum TrapKind : uint64_t { TrapSyscall = 0, TrapSliceEnd = 1, TrapThreadExit = 2 };

// With real threads every guest thread has a thread of the helper, a channel to it (a socket) and a thread of the
// loader that serves the channel. The loader state is protected by one lock, which a thread holds while it
// handles a call and releases while it waits for the helper or in a call that blocks.
class NativeCpu : public Cpu {
public:
  NativeCpu(ArchKind arch, const std::vector<std::string>& argv, CpuHandler* h, bool real);

  ~NativeCpu() override;

  // ---- Memory ----
  bool map(uint64_t addr, uint64_t size, int prot) override;

  bool protect(uint64_t addr, uint64_t size, int prot) override;

  bool unmap(uint64_t addr, uint64_t size) override;

  // A segment from a file: the helper maps the pages of the file privately, and so does this
  // process (the host block); a page that is written becomes a memfd page in both (promote). The
  // rest of the range is a memfd.
  bool mapFile(uint64_t addr, uint64_t size, int prot, const Bytes& d, uint64_t off,
               uint64_t filesize, bool guest_writes) override;

  uint8_t* hostPtr(uint64_t addr, size_t n, bool write) override;
  bool mapInit(uint64_t addr, uint64_t size, int prot, const uint8_t* init, uint64_t initlen);
  bool discard(uint64_t addr, uint64_t size) override;

  bool read(uint64_t addr, void* buf, size_t n) override;

  bool write(uint64_t addr, const void* buf, size_t n) override;

  // ---- Cpu ----
  uint64_t regVal(int slot) const;

  uint64_t reg(Reg r) override;

  void setReg(Reg r, uint64_t v) override;

  void initState() override {} // the host CPU starts the program with FP and SIMD enabled

  void stop() override;

  bool realThreads() const override {
    return real;
  }

  int runThreads(uint64_t start, uint64_t timeout_us) override;

  int spawnThread(uint64_t pc, uint64_t sp, uint64_t a0, uint64_t a1, uint64_t id) override;

  uint64_t threadId() const override;

  void hostWait(bool begin) override;

  void shutdown() override;

  // COUNT is the time slice in microseconds for the threads (0: no preemption); run() returns
  // when it ends, like Unicorn when it has executed COUNT instructions.
  bool run(uint64_t start, uint64_t, uint64_t timeout_us, uint64_t count, Fault&) override;

  // A thread's context: the register block (here) and the rest of the registers, the flags and
  // the FP and SIMD registers, which the helper keeps in a slot.
  Context contextSave() override;

  void contextRestore(Context c) override;

  void contextFree(Context c) override;

private:
#ifdef __linux__
  std::unique_ptr<RunnerAffinity> affinity; // not with real threads: they must run on several CPUs
#endif

  struct Region {
    uint64_t start = 0, end = 0;
    int prot = 0;
    uint8_t* local = nullptr; // address of the first page in this process
    std::shared_ptr<uint64_t>
        view; // bytes of the mapping that are still mapped (shared by split pieces)
  };

  struct Op {
    MappingOp kind;
    uint64_t addr, size, prot;
    int fd;
    bool owned;
  }; // owned: the descriptor is ours to close

  CpuHandler* handler;
  bool x86;
  const Slots* slots;
  const char* helper;
  Area area;

  uint64_t wmask;

  // The channel of a thread of the program: the socket to its thread of the helper and its registers.
  struct Chan {
    int sock = -1;
    std::vector<uint64_t> regs;
    uint64_t id = 1;       // the number of the guest thread
    bool started = false;  // the helper thread has sent a message
  };

  Chan mainChan; // the first thread; with the green threads the only channel
  std::vector<std::unique_ptr<Chan>> workers;
  static thread_local Chan* tc;                       // the channel that this thread of the loader serves
  static thread_local std::unique_lock<std::mutex>* tlk; // its hold of the lock
  bool real;
  std::vector<std::string> guestArgv; // the program and its arguments
  std::mutex lock;                // real threads: the lock of the loader state
  std::condition_variable endCv;  // the program ended, or a thread ended
  int live = 1;                   // threads of the program that have not ended
  bool ended = false;
  bool exited = false;            // by exit or abort
  bool timedOut = false;
  std::exception_ptr error;       // what ended the program
  uint64_t opSeq = 0;             // numbers of the messages with operations

  Chan& C() {
    return tc ? *tc : mainChan;
  }

  std::map<uint64_t, Region> regions;
  std::vector<Op> ops;
  std::map<uint64_t, uint64_t> fileback; // ranges that are still the file (start, end; whole pages)

  pid_t pid = -1;
  bool stopped = false;
  bool started = false;
  uint64_t sliceUs = 0;
  std::vector<bool> slotUsed; // contexts of the helper; slot 0 holds the start state of the program
  int status = 0;

  int slotOf(Reg r) const;

  struct Ctx {
    std::vector<uint64_t> regs;
    int slot;
  };

  static void flush(uint8_t* p, size_t n) {
#if defined(__x86_64__)
    (void)p;
    (void)n; // the instruction cache of x86 is coherent
#else
    __builtin___clear_cache((char*)p, (char*)p + n);
#endif
  }

  Region* find(uint64_t addr);

  bool covered(uint64_t addr, uint64_t size);

  void split(uint64_t at);

  void release(Region& r);

  void forgetFileback(uint64_t a, uint64_t e);

  // Make the file pages in ADDR..ADDR+N memfd pages (a copy of their contents), in this process and
  // in the helper.
  void promote(uint64_t addr, uint64_t n);

  void launch();
  void pushName();

  // The pending mapping changes, then the registers: the helper continues the program.
  void sendBlock(Chan& c);

  enum RecvResult { Received, TimedOut, Eof };

  // KIND is how the program stopped. Eof: the helper ended (see helperFailure).
  RecvResult recvBlock(Chan& c, double deadline, uint64_t& kind);

  Fail helperFailure();
  [[noreturn]] void helperEnded();
  // WAIT=false: the loader is about to exit and does not need the status. The helper then dies in parallel with the
  // loader instead of before it, and a mapping of a few hundred MB takes a few ms to tear down.
  void killHelper(bool wait = true);

  // Real threads: serve the channel of a thread until the thread or the program ends. L holds the lock
  // except while the loader waits for the helper.
  void serve(Chan& c, double deadline, std::unique_lock<std::mutex>& l);
  void endProgram(std::exception_ptr e);
};
} // namespace native
