#include "core/machine.h"
#include <cerrno>
#include <cstring>
#include <fcntl.h>
#include <unistd.h>

void Machine::setupArch(ArchKind k) {
  ai = &archInfo(k);
  CpuOptions co;
  co.model = args.cpu;
  co.checkAlign = args.checkAlign;

  if (args.native) {
    std::vector<std::string> argv = {args.argv0};

    argv.insert(argv.end(), args.args.begin(), args.args.end());
    cpu_ = makeNativeCpu(k, argv, this, !args.greenThreads);
    return;
  }
#if HAVE_UNICORN
  cpu_ = makeUnicornCpu(k, co, this);
#else
  (void)co;
  throw Fail(EXIT_BAD_IMAGE, "this build has no Unicorn: use --native");
#endif
}

std::string Machine::where() {
  std::string s;

  if (ai->x86) {
    s = fmt("pc=0x%llx sp=0x%llx", (unsigned long long)reg(R_PC), (unsigned long long)reg(R_SP));
  } else {
    s = fmt("pc=0x%08llx lr=0x%08llx",
            (unsigned long long)(reg(R_PC) & (ai->kind == ARCH_ARM32 ? ~1ull : ~0ull)),
            (unsigned long long)reg(R_LR)); // R_PC of ARM32 carries the Thumb bit
  }

  return s + sched.whereSuffix();
}

ArchKind Machine::selectArchitecture(const Bytes& d, const CpuModel& model) {
  const Options& a = args;
  const bool arm64 = model.kind == ARCH_ARM64;
  const bool want_x86 = model.kind == ARCH_X86_64;

  // Universal binaries can select a fallback slice. Only infer a new CPU
  // when the user left the model unspecified.
  const bool x86 = imageIsX86(d);
  const bool a64 = imageIs64(d) || imageIsA32(d);

  if (x86 && !want_x86) {
    if (a.cpuGiven) {
      throw Fail(EXIT_BAD_IMAGE,
                 a.program + ": x86_64 image, --cpu " + a.cpu + " is not an x86 processor");
    }

    args.cpu = "haswell";
  }

  // Unicorn 2.1 has no AVX: FMA faults, and some VEX instructions run but give wrong results.
  if (x86 && !a.native && (get<uint32_t>(d, 8) & 0xffffff) == CPU_SUBTYPE_X86_64_H) {
    throw Fail(EXIT_BAD_IMAGE,
               a.program + ": x86_64h image (AVX2), Unicorn has no AVX: use --native");
  }

  if (want_x86 && !x86) {
    throw Fail(EXIT_BAD_IMAGE, a.program + ": --cpu " + a.cpu + " needs an x86_64 image");
  }

  if (a64 && !arm64 && !x86) {
    if (a.cpuGiven) {
      throw Fail(EXIT_BAD_IMAGE,
                 a.program + ": arm64 image, --cpu " + a.cpu + " is not an arm64 processor");
    }

    args.cpu = "max";
  }

  if (arm64 && !a64) {
    throw Fail(EXIT_BAD_IMAGE, a.program + ": --cpu " + a.cpu + " needs an arm64 image");
  }

  ArchKind kind = ARCH_ARM32;
  if (x86) {
    kind = ARCH_X86_64;
  } else if (imageIsA32(d)) {
    kind = ARCH_ARM64_32;
  } else if (a64) {
    kind = ARCH_ARM64;
  }

  return kind;
}

void Machine::openTrace() {
  if (!args.trace) {
    return;
  }

  if (args.traceFile.empty()) {
    traceOut = stderr;
    return;
  }

  int fd = open(args.traceFile.c_str(), O_WRONLY | O_CREAT | O_TRUNC | O_CLOEXEC, 0666);

  if (fd < 0) {
    throw Fail(2, "--trace: cannot open " + args.traceFile + ": " + strerror(errno));
  }

  // Descriptors the guest names itself (dup2, spawn actions) are small numbers: move the log away.
  int high = fcntl(fd, F_DUPFD_CLOEXEC, 512);

  if (high >= 0) {
    close(fd);
    fd = high;
  }

  traceOut = fdopen(fd, "w");

  if (!traceOut) {
    throw Fail(2, "--trace: cannot open " + args.traceFile + ": " + strerror(errno));
  }
}

int Machine::run() {
  openTrace();
  const auto* model = findCpuModel(args.cpu);

  if (!model) {
    throw Fail(EXIT_BAD_IMAGE, "unknown CPU model: " + args.cpu);
  }

  const Bytes image =
      !args.arch.empty()
          ? readArchImage(args.program, args.arch)
          : readImage(args.program, model->subtype, model->kind == ARCH_ARM64,
                      model->kind == ARCH_X86_64);

  if (image.empty()) {
    const std::string what = args.cpuGiven ? "for --cpu " + args.cpu
                             : args.native ? "for this host"
                                           : "that the emulator runs";
    throw Fail(EXIT_BAD_IMAGE,
               args.program + ": no slice " + what + " (has " + imageArchs(args.program) + ")");
  }

  // The kernel's descriptor of a binfmt_misc start has served its purpose.
  if (args.execFd >= 0) {
    useOpenedProgram(args.program, -1);
    close(args.execFd);
  }

  setupArch(selectArchitecture(image, *model));
  const uint64_t entry = prepareProgram(image, *model);

  return execute(entry);
}
