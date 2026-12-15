#include "support/path.h"
#include <csignal>
#include <cstdlib>
#include <unistd.h>
#include "core/machine.h"

int main(int argc, char** argv) {
  signal(SIGPIPE, SIG_IGN); // a write to a closed pipe is an error of the call

  Options o = parseOptions(argc, argv);
  g_stack_size = (uint64_t)o.stackMb * 0x100000;

  std::string self = selfExePath();

  // The loader is build/loader/emu-run of macho-emu.
  g_emu_dir = !self.empty() ? dirnameOf(dirnameOf(dirnameOf(self))) : std::string(".");
  g_rt_dir = g_emu_dir + "/build/macho-runtime";

  try {
    Machine machine(o);
    int rc = machine.run();

    fflush(NULL);

    // Each run owns a process. Let the OS reclaim guest mappings on success.
    // After fork(), running host exit handlers here would run them twice.
    _exit(rc);
  } catch (Fail& e) {
    fprintf(stderr, "emu-run: %s\n", e.what());
    return e.code;
  } catch (std::exception& e) { // loader bug: never mistake it for a program result
    fprintf(stderr, "emu-run: internal error: %s\n", e.what());
    return EXIT_INTERNAL;
  }
}
