#include "machine.h"

// Unicorn reports x86 vector numbers and ARM exception indices separately.
enum ArmException { UndefinedInstruction = 1, SupervisorCall = 2, DataAbort = 4, Breakpoint = 7 };

enum X86Vector {
  DivideError = 0,
  DebugBreak = 3,
  Overflow = 4,
  Bounds = 5,
  InvalidOpcode = 6,
  ProtectionFault = 13,
  PageFault = 14
};

void Machine::interrupt(int intno) {
  if (ai->x86) { // the vector number is INTNO

    static const struct {
      int n;
      const char* t;
    } names[] = {{DivideError, "divide error"},
                 {DebugBreak, "breakpoint instruction"},
                 {Overflow, "overflow"},
                 {Bounds, "bound range exceeded"},
                 {InvalidOpcode, "undefined instruction"},
                 {ProtectionFault, "general protection fault"},
                 {PageFault, "page fault"}};

    std::string what = fmt("exception %d", intno);

    for (auto& x : names) {
      if (x.n == intno) {
        what = x.t;
      }
    }

    throw Fail(intno == InvalidOpcode ? EXIT_UNDEFINED : EXIT_OTHER_EXCEPTION,
               what + ", " + where());
  }

  if (intno == Breakpoint) {
    throw Fail(EXIT_OTHER_EXCEPTION, "breakpoint instruction, " + where());
  }

  if (intno == UndefinedInstruction && ai->a64) {
    throw Fail(EXIT_UNDEFINED, "undefined instruction, " + where());
  }

  if (intno == DataAbort) {
    throw Fail(EXIT_ALIGN_FAULT,
               std::string("data abort (alignment fault of ") +
                   (ai->a64 ? "an exclusive or ordered access" : "ldrexd or strexd") + "), " +
                   where());
  }

  if (intno != SupervisorCall) {
    throw Fail(EXIT_OTHER_EXCEPTION, fmt("unexpected exception %d, %s", intno, where().c_str()));
  }

  calls.dispatch();
}
