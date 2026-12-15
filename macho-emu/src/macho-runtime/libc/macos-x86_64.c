// macOS x86_64: the headers of the SDK give these functions another name ($INODE64: the struct stat
// and struct dirent with 64-bit inode numbers). stat, lstat, fstat and fstatat get it from the headers
// where the C library defines them; these are the functions that it defines without the headers.
// The names are those of the SDK headers (grep '__DARWIN_INODE64' sys/cdefs.h dirent.h sys/mount.h).
__asm__(".globl _opendir$INODE64\n.set _opendir$INODE64, _opendir\n"
        ".globl _fdopendir$INODE64\n.set _fdopendir$INODE64, _fdopendir\n"
        ".globl _readdir$INODE64\n.set _readdir$INODE64, _readdir\n"
        ".globl _statfs$INODE64\n.set _statfs$INODE64, _statfs\n");
