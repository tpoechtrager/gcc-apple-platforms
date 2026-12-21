#include "options.h"
#include "macho/macho.h"
#include <cstdlib>
#include <fcntl.h>
#include <cstring>
#ifdef __linux__
#include <sys/auxv.h>
#endif

extern char** environ;

static const char* const VALUE_OPTS[] = {"--cpu",      "--timeout", "--max-insns", "--env",
                                         "--stack-mb", "--lib-dir", "--slice",  "--slice-us", "--arch"};

static const char* USAGE =
    "usage: emu-run [-h] [--arch ARCH] [--cpu CPU] [--timeout TIMEOUT] [--max-insns MAX_INSNS] [--env ENV] [--host-env] "
    "[--check-align]\n"
    "                   [--stack-mb STACK_MB] [--lib-dir DIR] [--slice N] [--slice-us US] [--trace[=FILE]] [--fixed-clock] [--unicorn | --native [--green-threads]]\n"
    "                   program ...\n";

[[noreturn]] static void usageError(const std::string& msg) {
  fputs(USAGE, stderr);
  fprintf(stderr, "emu-run: error: %s\n", msg.c_str());
  exit(2);
}

static double toDouble(const std::string& opt, const std::string& v) {
  char* e;
  double x = strtod(v.c_str(), &e);

  if (v.empty() || *e) {
    usageError("argument " + opt + ": invalid float value: '" + v + "'");
  }

  return x;
}

static long long toInt(const std::string& opt, const std::string& v) {
  char* e;
  long long x = strtoll(v.c_str(), &e, 10);

  if (v.empty() || *e) {
    usageError("argument " + opt + ": invalid int value: '" + v + "'");
  }

  return x;
}

// The kernel starts the interpreter of a binfmt_misc entry with the flags P and O (tools/binfmt.sh) as
//   emu-binfmt PATH ARGV0 ARG...
// and, with O, the opened program as the descriptor AT_EXECFD of the auxiliary vector. The program
// runs like a native one: the environment of the process, no time limit, and --native if the file has a
// slice for the host (EMU_BINFMT_UNICORN=1 selects Unicorn anyway).
static Options parseBinfmtOptions(int argc, char** argv) {
#ifdef __linux__
  Options o;

  if (argc < 3) {
    usageError("emu-binfmt: started by the kernel as: emu-binfmt PATH ARGV0 ARG... (see tools/binfmt.sh)");
  }

  o.program = argv[1];
  o.argv0 = argv[2];
  o.timeout = 0;

  for (int i = 3; i < argc; i++) {
    o.args.push_back(argv[i]);
  }

  for (char** e = environ; *e; e++) {
    o.env.push_back(*e);
  }

  unsigned long fd = getauxval(AT_EXECFD);

  if (fd > 0) {
    o.execFd = (int)fd;
    fcntl(o.execFd, F_SETFD, FD_CLOEXEC); // the guest and the programs it starts do not inherit it
    useOpenedProgram(o.program, o.execFd);
  }

  const char* uni = getenv("EMU_BINFMT_UNICORN");
  o.native = !(uni && !strcmp(uni, "1")) && hasHostSlice(o.program);
  o.cpu = defaultCpu(o.program, o.native);
  return o;
#else
  (void)argc;
  (void)argv;
  usageError("emu-binfmt: not supported on macOS (binfmt_misc is a Linux feature)");
#endif
}

Options parseOptions(int argc, char** argv) {
  Options o;
  bool unicorn = false;
  bool hostEnv = false;
  int i = 1;
  const char* name = strrchr(argv[0], '/');

  if (strcmp(name ? name + 1 : argv[0], "emu-binfmt") == 0) {
    return parseBinfmtOptions(argc, argv);
  }

  // emu-run-native, a symlink to the loader that make creates, is emu-run --native.
  if (strcmp(name ? name + 1 : argv[0], "emu-run-native") == 0) {
#ifdef __APPLE__
    usageError("emu-run-native: not supported on macOS (the native mode needs a Linux host)");
#endif
    o.native = true;
    hostEnv = true;
  }

  const char* fixed = getenv("EMU_FIXED_CLOCK");

  if (fixed && !strcmp(fixed, "1")) {
    o.fixedClock = true;
  }

  for (; i < argc; i++) {
    std::string a = argv[i];

    if (a == "--") {
      i++;
      break;
    }

    if (a.empty() || a[0] != '-' || a == "-") {
      break;
    }

    if (a == "-h" || a == "--help") {
      fputs(USAGE, stdout);
      exit(0);
    }

    std::string val;
    bool has_val = false;
    size_t eq = a.find('=');

    if (a.compare(0, 2, "--") == 0 && eq != std::string::npos) {
      val = a.substr(eq + 1);
      a = a.substr(0, eq);
      has_val = true;
    }

    bool takes = false;

    for (const char* v : VALUE_OPTS) {
      if (a == v) {
        takes = true;
      }
    }

    if (takes && !has_val) {
      if (i + 1 >= argc) {
        usageError("argument " + a + ": expected one argument");
      }

      val = argv[++i];
    }

    if (a == "--arch") {
      if (!archCpuModel(val)) {
        usageError("argument --arch: invalid choice: '" + val +
                   "' (armv6, armv7, armv7s, armv7k, arm64, arm64_32, x86_64, x86_64h)");
      }

      o.arch = val;
    } else if (a == "--cpu") {
      bool ok = findCpuModel(val) != nullptr;

      if (!ok) {
        usageError("argument --cpu: invalid choice: '" + val + "'");
      }

      o.cpu = val;
      o.cpuGiven = true;
    } else if (a == "--timeout") {
      o.timeout = toDouble(a, val);
    } else if (a == "--max-insns") {
      o.maxInsns = (uint64_t)toInt(a, val);
    } else if (a == "--env") {
      o.env.push_back(val);
    } else if (a == "--host-env") {
      if (has_val) {
        usageError("argument --host-env: expected no value");
      }

      hostEnv = true;
    } else if (a == "--stack-mb") {
      o.stackMb = (int)toInt(a, val);
    } else if (a == "--lib-dir") {
      o.libDir.push_back(val);
    } else if (a == "--slice") {
      o.slice = (int)toInt(a, val);
    } else if (a == "--slice-us") {
      o.sliceUs = (int)toInt(a, val);
    } else if (a == "--check-align") {
      o.checkAlign = true;
    } else if (a == "--trace") {
      if (has_val && val.empty()) {
        usageError("argument --trace: expected a file name");
      }

      o.trace = true;
      o.traceFile = val;
    } else if (a == "--unicorn") {
      if (has_val) {
        usageError("argument --unicorn: expected no value");
      }

      unicorn = true;
    } else if (a == "--fixed-clock") {
      if (has_val) {
        usageError("argument --fixed-clock: expected no value");
      }

      o.fixedClock = true;
    } else if (a == "--green-threads") {
      if (has_val) {
        usageError("argument --green-threads: expected no value");
      }

      o.greenThreads = true;
    } else if (a == "--native") {
#ifdef __APPLE__
      usageError("argument --native: not supported on macOS (the native mode needs a Linux host)");
#endif
      o.native = true;
    } else {
      usageError("unrecognized arguments: " + a);
    }
  }

  if (unicorn && o.native) {
    usageError("--unicorn and --native are mutually exclusive");
  }

  if (i >= argc) {
    usageError("the following arguments are required: program");
  }

  o.program = argv[i++];
  o.argv0 = o.program;

  for (; i < argc; i++) {
    o.args.push_back(argv[i]);
  }

  if (hostEnv) {
    // A variable that --env sets replaces the one of the process.
    std::vector<std::string> merged;

    for (char** e = environ; *e; e++) {
      std::string name(*e, strcspn(*e, "="));
      bool replaced = false;

      for (const std::string& v : o.env) {
        replaced = replaced || (v.size() > name.size() && v.compare(0, name.size(), name) == 0 && v[name.size()] == '=');
      }

      if (!replaced) {
        merged.push_back(*e);
      }
    }

    merged.insert(merged.end(), o.env.begin(), o.env.end());
    o.env = merged;
  }

  if (o.cpu.empty()) {
    o.cpu = o.arch.empty() ? defaultCpu(o.program, o.native) : archCpuModel(o.arch);
  }

  return o;
}
