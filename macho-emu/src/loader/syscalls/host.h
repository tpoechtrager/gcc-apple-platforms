#pragma once
#include <fcntl.h>
#include <cerrno>
#include <cstdint>

// File operations preserve zero. Process calls need an errno even if
// the host did not set one, and translate two additional Linux errors.
namespace darwin {
enum Error {
  BadDescriptor = 9,
  PermissionDenied = 13,
  InvalidArgument = 22,
  TryAgain = 35,
  TooManyLinks = 62,
  NameTooLong = 63,
  NotSupported = 45,
  NotEmpty = 66,
  Overflow = 84
};

enum OpenFlag { Append = 0x8, Create = 0x200, Truncate = 0x400, Exclusive = 0x800 };
}

inline int fileError(int error) {
#ifndef __APPLE__
  switch (error) {
    case ENAMETOOLONG:
      return darwin::NameTooLong;
    case ELOOP:
      return darwin::TooManyLinks;
    case EOVERFLOW:
      return darwin::Overflow;
    case ENOTEMPTY:
      return darwin::NotEmpty;
  }
#endif
  return error;
}

inline int processError(int error) {
#ifndef __APPLE__
  if (error == EAGAIN) {
    return darwin::TryAgain;
  }

  if (error == EOPNOTSUPP) {
    return darwin::NotSupported;
  }
#endif
  return error ? fileError(error) : darwin::InvalidArgument;
}

inline int hostOpenFlags(uint64_t f) {
  int hf = (int)(f & 3); // O_RDONLY, O_WRONLY, O_RDWR

  if (f & darwin::Append) {
    hf |= O_APPEND;
  }

  if (f & darwin::Create) {
    hf |= O_CREAT;
  }

  if (f & darwin::Truncate) {
    hf |= O_TRUNC;
  }

  if (f & darwin::Exclusive) {
    hf |= O_EXCL;
  }

  return hf;
}
