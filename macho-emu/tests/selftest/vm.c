/* vm_allocate, vm_remap (a copy of a page that is executable) and vm_deallocate, used by the
   trampolines of libgcc. Exit status 0 when everything works, 1 to 7 for the step that failed. */
typedef unsigned int u32;
int vm_allocate(u32 task, u32 *addr, u32 size, int flags);
int vm_deallocate(u32 task, u32 addr, u32 size);
int vm_remap(u32 task, u32 *target, u32 size, u32 mask, int flags, u32 src_task, u32 src, int copy,
             int *cur, int *max, int inherit);
extern u32 mach_task_self_;

/* Two instructions of a function, 8 bytes and 8 byte aligned: "mov r0, #42; bx lr" */
__asm__ (".text\n.p2align 14\n.globl _page_src\n_page_src:\n.arm\nmov r0, #42\nbx lr\n.space 16376\n");
extern char page_src[];

int main(void)
{
  u32 t = mach_task_self_, base = 0, target;
  int cur = 0, max = 0, i;
  int (*f)(void);
  if (vm_allocate(t, &base, 0x8000, 1) || !base || (base & 0xfff))
    return 1;
  ((int *) base)[0] = 7;                             /* the first page is writable */
  target = base + 0x4000;
  vm_deallocate(t, target, 0x4000);
  if (vm_remap(t, &target, 0x4000, 0, 0, t, (u32) page_src, 0, &cur, &max, 1) || target != base + 0x4000)
    return 2;
  if (!(cur & 4))
    return 3;
  f = (int (*)(void)) target;
  if (f() != 42)
    return 4;
  if (vm_remap(t, &target, 0x4000, 0, 0, t, (u32) page_src, 0, &cur, &max, 1) == 0)
    return 5;                                        /* the target is mapped: no overwrite */
  vm_deallocate(t, base, 0x8000);
  for (i = 0; i < 100; i++)                          /* the space is reused */
    {
      u32 a = 0;
      if (vm_allocate(t, &a, 0x100000, 1))
        return 6;
      vm_deallocate(t, a, 0x100000);
    }
  if (vm_allocate(t, &base, 0x1000, 1) || ((int *) base)[0] != 0)
    return 7;
  return 0;
}
