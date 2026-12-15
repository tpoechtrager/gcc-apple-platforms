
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
