/* Included (-include) into every C file of the C library of the emulator. The functions go into a section of
   their own, which the loader never preempts a thread in (src/loader/core/scheduler.h): the C library needs
   no locks. */
#pragma clang section text = "__TEXT,__emulibc"
