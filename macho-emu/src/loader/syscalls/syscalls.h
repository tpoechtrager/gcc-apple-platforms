#pragma once
#include <set>
#include <string>
#include <vector>
#include <cstdint>
#include "syscalls/ranges.h"

class Machine;

class Syscalls {
public:
  explicit Syscalls(Machine& machine) : machine(machine) {}

  void dispatch();

private:
  Machine& machine;
  std::set<uint64_t> vmPages; // page numbers of vm_allocate and vm_remap
  AddrRanges lowMap, highMap; // mmap below 4 GB, and for 64-bit guests above it (memory.cpp)
  bool mapsReady = false;
  std::set<int> files;        // host descriptors the program opened

  enum class Action : uint32_t { Dup2 = 1, Open = 2, Close = 3 };

  struct SpawnAction {
    Action kind;
    int fd;
    int arg;
    int mode;
    std::string path;
  };

  void dispatchCall();
  void dispatchTraced();
  void memoryCall(uint64_t num, uint64_t r0, uint64_t r1, uint64_t r2);
  std::vector<std::string> pointerVector(uint64_t addr);
  std::vector<std::string> processEnv(uint64_t addr);
  int startProcess(bool exec, std::string path, std::vector<std::string> argv,
                   std::vector<std::string> env, const std::vector<SpawnAction>* actions);
  void sysStat(uint64_t r0, uint64_t r1, uint64_t r2);
  void sysFileops(uint64_t r0);
  void sysSpawn(uint64_t r0);
  void sysSpawnLegacy(uint64_t r0, uint64_t r1, uint64_t r2);
  void sysClock(uint64_t kind);
  void sysHostInfo(uint64_t what);
  void sysTerminalInfo(uint64_t fd);
};
