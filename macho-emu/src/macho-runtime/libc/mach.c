
#include <mach/host_info.h>
#include <mach/vm_statistics.h>
#include <string.h>
/* The Mach virtual memory functions that the trampolines of libgcc use (vm_allocate, vm_deallocate and
   vm_remap). The emulator has one address space and no kernel: vm_remap makes a copy of the pages. */
/* vm_address_t and vm_size_t are 32 or 64 bit, as the architecture. mach_port_t is always 32 bit. */
typedef unsigned long u32;
typedef unsigned int port_t;

int __armv7run_vm_allocate(u32* addr, u32 size);
int __armv7run_vm_deallocate(u32 addr, u32 size);
int __armv7run_vm_remap(u32* block);

port_t mach_task_self_ = 1;

port_t mach_task_self(void) {
  return mach_task_self_;
}

/* The host port of mach_host_self: a fixed value, like the task port. */
port_t mach_host_self(void) {
  return 2;
}

int getpagesize(void) {
#if defined(__x86_64__)
  return 4096;
#elif defined(__LP64__) || defined(__ARM64_ARCH_8_32__)
  return 16384;
#else
  return 4096;
#endif
}

int vm_allocate(port_t task, u32* addr, u32 size, int flags) {
  (void)task;
  (void)flags;
  return __armv7run_vm_allocate(addr, size);
}

int vm_deallocate(port_t task, u32 addr, u32 size) {
  (void)task;
  return __armv7run_vm_deallocate(addr, size);
}

int vm_remap(port_t task, u32* target, u32 size, u32 mask, int flags, port_t src_task, u32 src,
             int copy, int* cur, int* max, int inherit) {
  u32 block[6] = {*target, size, src, (u32)flags, 0, 0};
  int r;
  (void)task;
  (void)mask;
  (void)src_task;
  (void)copy;
  (void)inherit;
  r = __armv7run_vm_remap(block);

  if (r == 0) {
    *cur = (int)block[4];
    *max = (int)block[5];
  }

  return r;
}

/* host_page_size is the page size of the target, as getpagesize. */
int host_page_size(port_t host, u32* size) {
  (void)host;
  *size = (u32)getpagesize();
  return 0; /* KERN_SUCCESS */
}

extern long long emu_mem_available(void);

/* Only HOST_VM_INFO64, and in it only free_count (the memory that the host has available, in pages). */
int host_statistics64(port_t host, int flavor, int* info, unsigned int* count) {
  vm_statistics64_data_t* v = (vm_statistics64_data_t*)info;
  long long bytes;
  (void)host;

  if (flavor != HOST_VM_INFO64)
    return 4; /* KERN_INVALID_ARGUMENT */
  if (*count < HOST_VM_INFO64_COUNT)
    return 5; /* KERN_FAILURE */

  bytes = emu_mem_available();
  memset(v, 0, sizeof(*v));
  v->free_count = (unsigned int)(bytes < 0 ? 0 : bytes / getpagesize());
  *count = HOST_VM_INFO64_COUNT;
  return 0;
}

extern int emu_cpu_count(void);

/* Only HOST_BASIC_INFO, and in it only the CPU counts and the memory size of the host (the CPU type is not known). */
int host_info(port_t host, int flavor, int* info, unsigned int* count) {
  host_basic_info_data_t* h = (host_basic_info_data_t*)info;
  int cpus = emu_cpu_count();
  (void)host;

  if (flavor != HOST_BASIC_INFO)
    return 4; /* KERN_INVALID_ARGUMENT */
  if (*count < HOST_BASIC_INFO_COUNT)
    return 5; /* KERN_FAILURE */

  memset(h, 0, sizeof(*h));
  h->max_cpus = h->avail_cpus = h->physical_cpu = h->physical_cpu_max = h->logical_cpu = h->logical_cpu_max = cpus;
  *count = HOST_BASIC_INFO_COUNT;
  return 0;
}
