#pragma once
#include <cstdint>
#include <string>
#include <vector>

struct Options {
  std::string cpu;
  std::string arch; // --arch: the slice of a universal binary
  bool cpuGiven = false;
  double timeout = 10.0; // seconds, 0 for none
  uint64_t maxInsns = 0; // 0 for no limit
  std::vector<std::string> env;

  bool checkAlign = false;
  int stackMb = 4;
  std::vector<std::string> libDir;
  int slice = 20000; // threads: instructions after which the next thread runs
  int sliceUs = 1000; // --native: microseconds after which the next thread runs
  bool trace = false;
  std::string traceFile; // --trace=FILE: the log goes to this file instead of stderr
  bool native = false;
  bool fixedClock = false; // the clocks stand still: gettimeofday and time are 0, clock_gettime counts calls
  bool greenThreads = false; // --native: threads take turns on one CPU (otherwise each runs on a host thread)
  std::string program;
  std::string argv0; // argv[0] of the guest: the program, or the name that a binfmt_misc start was given
  int execFd = -1;   // binfmt_misc flag O: the kernel has opened the program (it may not be readable by path)
  std::vector<std::string> args;
};

Options parseOptions(int argc, char** argv);
