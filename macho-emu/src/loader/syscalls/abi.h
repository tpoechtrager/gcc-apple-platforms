#pragma once
#include <cstdint>

// Keep these numbers in sync with macho-runtime/syscalls/*.S. The low
// numbers follow Darwin. Calls from 0x1000 on are private to the runtime.
// Use 64 bits so an unknown register value cannot alias a valid request.
namespace guest {
enum Call : uint64_t {
  Exit = 1,
  Read = 3,
  Write = 4,
  Open = 5,
  Close = 6,
  Unlink = 10,
  GetPid = 20,
  GetPpid = 39,
  Munmap = 73,
  Madvise = 75,
  Mmap = 197,
  Seek = 199,
  Abort = 0x1000,
  VmAllocate = 0x1001,
  VmDeallocate = 0x1002,
  VmRemap = 0x1003,
  FileInfo = 0x1004,
  FileOp = 0x1005,
  OpenWithErrno = 0x1006,
  Spawn = 0x1007,
  Wait = 0x1008,
  Fork = 0x1009,
  Execve = 0x100a,
  LegacySpawn = 0x100b,
  Execv = 0x100c,
  Dup2 = 0x100d,
  Arc4Random = 0x100e,
  Pipe = 0x100f,
  ThreadCreate = 0x1010,
  FutexWait = 0x1011,
  FutexWake = 0x1012,
  ThreadYield = 0x1013,
  ThreadExit = 0x1014,
  MmapLow = 0x1015,
  Clock = 0x1016,
  HostInfo = 0x1017,
  TerminalInfo = 0x1018,
};

} // namespace guest
