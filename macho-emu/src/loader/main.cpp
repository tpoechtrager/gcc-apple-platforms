#include "support/path.h"
#include <csignal>
#include <cstdlib>
#include <unistd.h>
#include "core/machine.h"

// End the helper (it must not outlive the loader) and leave without running destructors.
[[noreturn]] static void finish(Machine* machine, int code) {
  if (machine) {
    machine->shutdown();
  }

  fflush(NULL);
  _exit(code);
}

int main(int argc, char** argv) {
  signal(SIGPIPE, SIG_IGN); // a write to a closed pipe is an error of the call

  Options o = parseOptions(argc, argv);
  g_stack_size = (uint64_t)o.stackMb * 0x100000;

  std::string self = selfExePath();

  // The loader is build/loader/emu-run of macho-emu.
  g_emu_dir = !self.empty() ? dirnameOf(dirnameOf(dirnameOf(self))) : std::string(".");
  g_rt_dir = g_emu_dir + "/build/macho-runtime";

  // Not deleted: with real threads other threads of the loader may still use it when this one ends the run.
  Machine* machine = nullptr;

  try {
    machine = new Machine(o);
    int rc = machine->run();

    fflush(NULL);

    // Each run owns a process. Let the OS reclaim guest mappings on success.
    // After fork(), running host exit handlers here would run them twice.
    _exit(rc);
  } catch (Fail& e) {
    fprintf(stderr, "emu-run: %s\n", e.what());
    finish(machine, e.code);
  } catch (std::exception& e) { // loader bug: never mistake it for a program result
    fprintf(stderr, "emu-run: internal error: %s\n", e.what());
    finish(machine, EXIT_INTERNAL);
  }
}
