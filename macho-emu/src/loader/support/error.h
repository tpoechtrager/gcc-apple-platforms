#pragma once
#include <stdexcept>
#include <string>

// Reserved exit codes. A program that exits with one of these itself cannot be told apart.
enum ExitCode {
  EXIT_UNDEFINED = 111,
  EXIT_READ_FAULT = 112,
  EXIT_WRITE_FAULT = 113,
  EXIT_FETCH_FAULT = 114,
  EXIT_PROT_FAULT = 115,
  EXIT_ALIGN_FAULT = 116,
  EXIT_TIMEOUT = 117,
  EXIT_BAD_IMAGE = 118,
  EXIT_INTERNAL = 119,
  EXIT_BAD_SYSCALL = 120,
  EXIT_OTHER_EXCEPTION = 121,
  EXIT_DEADLOCK = 122,
  EXIT_ABORT = 134
};

// A failure of the program or of the loader: main() prints "emu-run: <message>" and exits with
// CODE.
struct Fail : std::runtime_error {
  int code;

  Fail(int c, const std::string& m) : std::runtime_error(m), code(c) {}
};

std::string fmt(const char* f, ...) __attribute__((format(printf, 1, 2)));
