#include "core/machine.h"
#include "host.h"
#include <cerrno>
#include <cstring>
#include <dirent.h>
#include <vector>
#include <climits>
#include <cmath>
#include <cstdio>
#include <ctime>
#include <fcntl.h>
#include <sys/stat.h>
#include <system_error>
#include <unistd.h>
#ifdef __APPLE__
#define ST_ATIME(st) (st).st_atimespec.tv_sec
#define ST_MTIME(st) (st).st_mtimespec.tv_sec
#define ST_CTIME(st) (st).st_ctimespec.tv_sec
#else
#define ST_ATIME(st) (st).st_atim.tv_sec
#define ST_MTIME(st) (st).st_mtim.tv_sec
#define ST_CTIME(st) (st).st_ctim.tv_sec
#endif

// macho-runtime/libc/file-info.c: stat, access, realpath, getcwd, math functions, gmtime, pread.
// Returns a Darwin errno.
// Operation selectors passed by the runtime in the request block or third argument.
namespace {
enum class FileInfo : uint64_t {
  Stat = 0,
  Lstat = 1,
  Fstat = 2,
  Access = 3,
  Realpath = 4,
  GetCwd = 5,
  Pread = 6,
  ExecutablePath = 7,
  DescriptorPath = 8,
  Math = 9,
  Gmtime = 10,
};

enum class MathOp : uint64_t {
  Acos = 0,
  Asin = 1,
  Atan = 2,
  Cos = 3,
  Cosh = 4,
  Erf = 5,
  Log1p = 6,
  Sinh = 7,
  Tan = 8,
  Tanh = 9,
};

enum class FileOp : uint64_t {
  Pread = 0,
  Pwrite = 1,
  Ftruncate = 2,
  Rename = 3,
  Chmod = 4,
  Fchmod = 5,
  Truncate = 6,
  Utimensat = 7,
  Rmdir = 8,
  Mkdir = 9,
  MemAvailable = 10,
  Chdir = 11,
  ListDir = 12,
  Symlink = 13,
  Readlink = 14,
  Link = 15,
};

} // namespace

// MemAvailable of the host (it counts the page cache that can be freed). Where there is no /proc/meminfo, the
// pages that sysconf reports as free, or half of the physical memory.
static int64_t availableMemory() {
#ifdef __linux__
  FILE* f = fopen("/proc/meminfo", "r");

  if (f) {
    char line[128];
    unsigned long long kb;

    while (fgets(line, sizeof line, f)) {
      if (sscanf(line, "MemAvailable: %llu kB", &kb) == 1) {
        fclose(f);
        return (int64_t)(kb * 1024);
      }
    }

    fclose(f);
  }
#endif
  long page = sysconf(_SC_PAGESIZE);

  if (page <= 0) {
    page = 4096;
  }

#ifdef _SC_AVPHYS_PAGES
  long pages = sysconf(_SC_AVPHYS_PAGES);

  if (pages > 0) {
    return (int64_t)pages * page;
  }
#endif
#ifdef _SC_PHYS_PAGES
  long phys = sysconf(_SC_PHYS_PAGES);

  if (phys > 0) {
    return (int64_t)phys / 2 * page;
  }
#endif
  return 1ll << 30;
}

void Syscalls::sysStat(uint64_t r0, uint64_t r1, uint64_t r2) {
  Memory& m = machine.mem();
  auto fail = [&](int e) { machine.setRet(fileError(e)); };
  const auto query = static_cast<FileInfo>(r2);

  switch (query) {
    case FileInfo::Stat:
    case FileInfo::Lstat:
    case FileInfo::Fstat: {
      struct stat st;
      int rc;

      if (query == FileInfo::Fstat) {
        if (!files.count((int)r0) && r0 > 2) {
          machine.setRet(darwin::BadDescriptor);
          return;
        }

        rc = fstat((int)r0, &st);
      } else {
        rc = (query == FileInfo::Stat ? stat : lstat)(m.cstring(r0).c_str(), &st);
      }

      if (rc < 0) {
        fail(errno);
        return;
      }

      int64_t v[10] = {(int64_t)st.st_dev,   (int64_t)st.st_ino,    (int64_t)st.st_mode,
                       (int64_t)st.st_nlink, (int64_t)st.st_uid,    (int64_t)st.st_gid,
                       (int64_t)st.st_size,  (int64_t)ST_ATIME(st), (int64_t)ST_MTIME(st),
                       (int64_t)ST_CTIME(st)};
      m.mustWrite(r1, v, sizeof v);
      break;
    }

    case FileInfo::Access: {
      std::string path = m.cstring(r0);
      struct stat st;

      if (stat(path.c_str(), &st) < 0) {
        fail(errno);
        return;
      }

      if (access(path.c_str(), (int)(r1 & 7)) < 0) {
        machine.setRet(darwin::PermissionDenied);
        return;
      }

      break;
    }

    case FileInfo::Realpath:
    case FileInfo::GetCwd:
    case FileInfo::ExecutablePath:
    case FileInfo::DescriptorPath: {
      std::string path;

      if (query == FileInfo::DescriptorPath) {
        if (!files.count((int)r0)) {
          machine.setRet(darwin::BadDescriptor);
          return;
        }
#ifdef __APPLE__
        char buf[PATH_MAX];

        if (fcntl((int)r0, F_GETPATH, buf) < 0) {
          fail(errno);
          return;
        }

        path = buf;
#else
        char buf[4096];
        ssize_t n = readlink(fmt("/proc/self/fd/%d", (int)r0).c_str(), buf, sizeof buf - 1);

        if (n < 0) {
          fail(errno);
          return;
        }

        path.assign(buf, n);
#endif
      } else if (query == FileInfo::GetCwd) {
        char buf[4096];

        if (!getcwd(buf, sizeof buf)) {
          fail(errno);
          return;
        }

        path = buf;
      } else {
        char buf[4096];

        if (!realpath(query == FileInfo::ExecutablePath ? machine.options().program.c_str()
                                                        : m.cstring(r0).c_str(),
                      buf)) {
          fail(errno);
          return;
        }

        path = buf;
      }

      if (path.size() + 1 > 1024) {
        machine.setRet(darwin::NameTooLong);
        return;
      }

      m.mustWrite(r1, path.c_str(), path.size() + 1);
      break;
    }

    case FileInfo::Math: { // math functions in macho-runtime/clang/clang-time-math.c
      double xy[2];
      m.mustRead(r1, xy, 16);

      if (r0 >= 11) {
        machine.setRet(darwin::InvalidArgument);
        return;
      }

      double x = xy[0], y = xy[1], res = 0;

      switch (static_cast<MathOp>(r0)) {
        case MathOp::Acos:
          res = acos(x);
          break;

        case MathOp::Asin:
          res = asin(x);
          break;

        case MathOp::Atan:
          res = atan(x);
          break;

        case MathOp::Cos:
          res = cos(x);
          break;

        case MathOp::Cosh:
          res = cosh(x);
          break;

        case MathOp::Erf:
          res = erf(x);
          break;

        case MathOp::Log1p:
          res = log1p(x);
          break;

        case MathOp::Sinh:
          res = sinh(x);
          break;

        case MathOp::Tan:
          res = tan(x);
          break;

        case MathOp::Tanh:
          res = tanh(x);
          break;

        default:
          res = atan2(x, y);
          break;
      }

      m.mustWrite(r1, &res, 8);
      break;
    }

    case FileInfo::Gmtime: { // UTC, independent of host timezone
      int64_t stamp = (int64_t)m.readWord(r0, 8);
      time_t t = (time_t)stamp;
      struct tm tmv;

      if (!gmtime_r(&t, &tmv)) {
        machine.setRet(darwin::Overflow);
        return;
      }

      int32_t v[8] = {tmv.tm_sec, tmv.tm_min,  tmv.tm_hour, tmv.tm_mday,
                      tmv.tm_mon, tmv.tm_year, tmv.tm_wday, tmv.tm_yday};
      m.mustWrite(r1, v, sizeof v);
      break;
    }

    case FileInfo::Pread: {
      int64_t a[3];
      m.mustRead(r0, a, 24);

      if (!files.count((int)a[0])) {
        machine.setRet(darwin::BadDescriptor);
        return;
      }

      if (a[2] < 0 || a[2] > (1ll << 31)) {
        machine.setRet(darwin::InvalidArgument);
        return;
      }

      Bytes data(a[2]);
      ssize_t n = pread((int)a[0], data.mutableData(), data.size(), a[1]);

      if (n < 0) {
        fail(errno);
        return;
      }

      if (n) {
        m.mustWrite(r1, data.data(), n);
      }

      break;
    }

    default:
      machine.setRet(darwin::InvalidArgument);
      return;
  }

  machine.setRet(0);
}

// pread, pwrite, ftruncate, rename, chmod, fchmod, truncate, utimensat, rmdir, mkdir, memory available, chdir
void Syscalls::sysFileops(uint64_t r0) {
  Memory& m = machine.mem();
  int64_t b[6];
  m.mustRead(r0, b, 48);
  int64_t op = b[0], fd = b[1], buf = b[2], count = b[3], off = b[4];
  const auto operation = static_cast<FileOp>(op);

  if ((operation == FileOp::Pread || operation == FileOp::Pwrite ||
       operation == FileOp::Ftruncate || operation == FileOp::Fchmod || operation == FileOp::ListDir) &&
      !files.count((int)fd)) {
    machine.setRet(darwin::BadDescriptor);
    return;
  }

  int64_t result = 0;
  bool ok = true;

  switch (operation) {
    case FileOp::Pread: {
      if (count < 0 || count > (1ll << 31)) {
        machine.setRet(darwin::InvalidArgument);
        return;
      }

      Bytes data(count);
      ssize_t n = pread((int)fd, data.mutableData(), count, off);

      if (n < 0) {
        ok = false;
        break;
      }

      if (n) {
        m.mustWrite(buf, data.data(), n);
      }

      result = n;
      break;
    }

    case FileOp::Pwrite: {
      Bytes data(count);
      m.mustRead(buf, data.mutableData(), count);
      ssize_t n = pwrite((int)fd, data.data(), count, off);

      if (n < 0) {
        ok = false;
      } else {
        result = n;
      }

      break;
    }

    case FileOp::Ftruncate:
      ok = ftruncate((int)fd, off) == 0;
      break;

    case FileOp::Rename:
      ok = rename(m.cstring(buf).c_str(), m.cstring(count).c_str()) == 0;
      break;

    case FileOp::Chmod:
      ok = chmod(m.cstring(buf).c_str(), (mode_t)(off & 07777)) == 0;
      break;

    case FileOp::Fchmod:
      ok = fchmod((int)fd, (mode_t)(off & 07777)) == 0;
      break;

    case FileOp::Truncate:
      ok = truncate(m.cstring(buf).c_str(), off) == 0;
      break;

    case FileOp::Utimensat: { // utimensat: access and modification time in ns, -1 now, -2 unchanged
      std::string path = m.cstring(buf);
      struct timespec ts[2];
      int64_t v[2] = {count, off};

      for (int i = 0; i < 2; i++) {
        if (v[i] == -1) {
          ts[i].tv_sec = 0;
          ts[i].tv_nsec = UTIME_NOW;
        } else if (v[i] == -2) {
          ts[i].tv_sec = 0;
          ts[i].tv_nsec = UTIME_OMIT;
        } else {
          ts[i].tv_sec = v[i] / 1000000000;
          ts[i].tv_nsec = v[i] % 1000000000;
        }
      }

      struct stat st;
      ok = stat(path.c_str(), &st) == 0 && utimensat(AT_FDCWD, path.c_str(), ts, 0) == 0;
      break;
    }

    case FileOp::Rmdir:
      ok = rmdir(m.cstring(buf).c_str()) == 0;
      break;

    case FileOp::Mkdir:
      ok = mkdir(m.cstring(buf).c_str(), (mode_t)(off & 07777)) == 0;
      break;

    case FileOp::Chdir:
      ok = chdir(m.cstring(buf).c_str()) == 0;
      break;

    case FileOp::ListDir: { // every entry of the directory FD, packed (macho-runtime/libc/file-extra.c); the result is the size
      int d = dup((int)fd);
      DIR* dir = d < 0 ? nullptr : fdopendir(d);

      if (!dir) {
        if (d >= 0) {
          close(d);
        }

        ok = false;
        break;
      }

      rewinddir(dir);
      std::vector<uint8_t> packed;

      while (struct dirent* e = readdir(dir)) {
        unsigned type = e->d_type;
        size_t namlen = strlen(e->d_name);

        if (type == DT_UNKNOWN) { // the file system does not say: ask
          struct stat st;

          if (fstatat(dirfd(dir), e->d_name, &st, AT_SYMLINK_NOFOLLOW) == 0) {
            type = (st.st_mode & S_IFMT) >> 12; // the DT_ values are the S_IFMT bits shifted
          }
        }

        size_t reclen = 16 + ((namlen + 1 + 7) & ~(size_t)7);
        uint8_t rec[16] = {0};
        uint64_t ino = e->d_ino;
        uint32_t rl = (uint32_t)reclen;
        uint16_t nl = (uint16_t)namlen;
        memcpy(rec, &ino, 8);
        memcpy(rec + 8, &rl, 4);
        memcpy(rec + 12, &nl, 2);
        rec[14] = (uint8_t)type;
        size_t at = packed.size();
        packed.resize(at + reclen, 0);
        memcpy(packed.data() + at, rec, 16);
        memcpy(packed.data() + at + 16, e->d_name, namlen);
      }

      closedir(dir);
      result = (int64_t)packed.size();

      if (count >= result && result) {
        m.mustWrite(buf, packed.data(), (size_t)result);
      }

      break;
    }

    case FileOp::Symlink: // symlink(target, linkpath)
      ok = symlink(m.cstring(buf).c_str(), m.cstring(count).c_str()) == 0;
      break;

    case FileOp::Link: // link(existing, new)
      ok = link(m.cstring(buf).c_str(), m.cstring(count).c_str()) == 0;
      break;

    case FileOp::Readlink: { // readlink(path, out at COUNT, size OFF); no NUL
      if (off < 0 || off > (1 << 20)) {
        machine.setRet(darwin::InvalidArgument);
        return;
      }

      std::vector<char> out((size_t)off + 1);
      ssize_t n = readlink(m.cstring(buf).c_str(), out.data(), (size_t)off);

      if (n < 0) {
        ok = false;
        break;
      }

      if (n) {
        m.mustWrite(count, out.data(), (size_t)n);
      }

      result = n;
      break;
    }

    case FileOp::MemAvailable: // bytes of memory that a program can use, for host_statistics64
      result = availableMemory();
      break;

    default:
      machine.setRet(darwin::InvalidArgument);
      return;
  }

  if (!ok) {
    machine.setRet(fileError(errno));
    return;
  }

  m.mustWrite(r0 + 40, &result, 8);
  machine.setRet(0);
}
