// mach_host_self, host_page_size and host_statistics64 (HOST_VM_INFO64), as the tools of OSXCross use them.
#include <mach/mach.h>
#include <stdio.h>
#include <string.h>
#include <unistd.h>
int main(void) {
  host_t host = mach_host_self();
  vm_size_t page = 0;
  if (host == 0 || host == mach_task_self()) return 1;
  if (host_page_size(host, &page) != KERN_SUCCESS) return 2;
#if defined(__arm64__) || defined(__ARM64_ARCH_8_32__)
  if (page != 16384) return 3;
#else
  if (page != 4096) return 3;
#endif
  if ((int)page != getpagesize()) return 4;
  vm_statistics64_data_t info;
  memset(&info, 0xff, sizeof(info));
  mach_msg_type_number_t count = HOST_VM_INFO64_COUNT;
  if (host_statistics64(host, HOST_VM_INFO64, (host_info64_t)&info, &count) != KERN_SUCCESS) return 5;
  if (count != HOST_VM_INFO64_COUNT) return 6;
  if (info.free_count == 0 || info.free_count == 0xffffffffu) return 7;
  if (info.active_count != 0 || info.purgeable_count != 0) return 8;   // the rest is zeroed
  // free memory in bytes is plausible: more than 1 MiB
  if ((unsigned long long)info.free_count * page < (1ull << 20)) return 9;
  // another flavor, and a count that is too small
  count = HOST_VM_INFO64_COUNT;
  if (host_statistics64(host, 12345, (host_info64_t)&info, &count) != KERN_INVALID_ARGUMENT) return 10;
  count = 2;
  if (host_statistics64(host, HOST_VM_INFO64, (host_info64_t)&info, &count) != KERN_FAILURE) return 11;
  puts("mach-host: ok");
  return 0;
}
