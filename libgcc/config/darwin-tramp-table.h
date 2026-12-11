/* Trampolines for nested functions without code generated at run time.
   Copyright The GNU Toolchain Authors.

This file is part of GCC.

GCC is free software; you can redistribute it and/or modify it under
the terms of the GNU General Public License as published by the Free
Software Foundation; either version 3, or (at your option) any later
version.

GCC is distributed in the hope that it will be useful, but WITHOUT ANY
WARRANTY; without even the implied warranty of MERCHANTABILITY or
FITNESS FOR A PARTICULAR PURPOSE.  See the GNU General Public License
for more details.

Under Section 7 of GPL version 3, you are granted additional
permissions described in the GCC Runtime Library Exception, version
3.1, as published by the Free Software Foundation.

You should have received a copy of the GNU General Public License and
a copy of the GCC Runtime Library Exception along with this program;
see the files COPYING3 and COPYING.RUNTIME respectively.  If not, see
<http://www.gnu.org/licenses/>.  */

/* iOS and the other Darwin platforms do not run code that is made at run
   time.  Instead the library has a table of finished trampolines in its
   __TEXT segment (TRAMP_PAGE bytes, all slots identical, see the includer).
   For each group of trampolines, a region of two pages is allocated and the
   table is mapped over the second page with vm_remap, which keeps the code
   signature.  The first page stays writable and holds one entry
   { static chain, function } per slot.  A slot reads its entry at a distance
   of exactly one page from itself.

   The includer defines:
     TRAMP_SLOTS	number of usable slots in the table
     TRAMP_SLOT_SIZE	size of a slot in the table in bytes
     TRAMP_FIRST	offset of the entry of slot 0 in the data page
   and has the table with the label __gcc_tramp_table.  */

#include <stdint.h>
#include <stdlib.h>
#include <unistd.h>
#include <pthread.h>
#include <mach/mach.h>
#include <mach/vm_map.h>

/* The table is aligned to this size and has this size, whatever the page
   size of the system is (4 KB or 16 KB).  */
#define TRAMP_PAGE 0x4000

#ifndef HEAP_T_ATTR
# define HEAP_T_ATTR
#endif

extern const char __gcc_tramp_table[] __attribute__ ((visibility ("hidden")));

void __gcc_nested_func_ptr_created (void *chain, void *func, void *dst);
void __gcc_nested_func_ptr_deleted (void);

struct tramp_ctrl_data
{
  struct tramp_ctrl_data *prev;
  int free_trampolines;
  /* The data page.  The code page follows it.  */
  char *region;
};

static pthread_key_t tramp_key;
static pthread_once_t tramp_key_once = PTHREAD_ONCE_INIT;

static void
free_tramp_ctrl (struct tramp_ctrl_data *p)
{
  vm_deallocate (mach_task_self (), (vm_address_t) p->region, 2 * TRAMP_PAGE);
  free (p);
}

/* Called when a thread ends: nothing of it is left.  */

static void
tramp_thread_exit (void *data)
{
  struct tramp_ctrl_data *p = (struct tramp_ctrl_data *) data;

  while (p)
    {
      struct tramp_ctrl_data *prev = p->prev;
      free_tramp_ctrl (p);
      p = prev;
    }
}

static void
tramp_make_key (void)
{
  if (pthread_key_create (&tramp_key, tramp_thread_exit) != 0)
    abort ();
}

/* Return a region of two TRAMP_PAGE pages with the table mapped over the
   second one, or NULL.  */

static char *
tramp_map_region (void)
{
  mach_port_t self = mach_task_self ();
  int attempt;

  /* Old kernels (iOS 4.2) have a boolean "anywhere" where newer ones have
     flags in this argument of vm_remap, so only 0 (fixed address) is
     portable.  There is no overwrite.  That makes it necessary to free the
     second page first, and another thread can map something into the gap
     before vm_remap does: try again with another region.  */
  for (attempt = 0; attempt < 8; attempt++)
    {
      vm_address_t base = 0;
      vm_address_t region, target;
      vm_prot_t cur, max;
      kern_return_t kr;

      if (vm_allocate (self, &base, 3 * TRAMP_PAGE, VM_FLAGS_ANYWHERE)
	  != KERN_SUCCESS)
	return NULL;

      region = (base + TRAMP_PAGE - 1) & ~(vm_address_t) (TRAMP_PAGE - 1);
      target = region + TRAMP_PAGE;

      /* Keep the first page and free the rest.  */
      if (region > base)
	vm_deallocate (self, base, region - base);
      vm_deallocate (self, target, base + 3 * TRAMP_PAGE - target);

      /* The table is aligned to TRAMP_PAGE in the image, but dyld can slide
	 the image by the page size of the process only.  */
      if (((uintptr_t) __gcc_tramp_table & (getpagesize () - 1)) != 0)
	abort ();

      cur = max = 0;
      kr = vm_remap (self, &target, TRAMP_PAGE, 0, 0, self,
		     (vm_address_t) __gcc_tramp_table, 0, &cur, &max,
		     VM_INHERIT_SHARE);
      if (kr == KERN_SUCCESS && target == region + TRAMP_PAGE
	  && (cur & VM_PROT_EXECUTE))
	return (char *) region;

      if (kr == KERN_SUCCESS)
	vm_deallocate (self, target, TRAMP_PAGE);
      vm_deallocate (self, region, TRAMP_PAGE);
    }

  return NULL;
}

static struct tramp_ctrl_data *
allocate_tramp_ctrl (struct tramp_ctrl_data *parent)
{
  struct tramp_ctrl_data *p = malloc (sizeof (struct tramp_ctrl_data));

  if (p == NULL)
    return NULL;

  p->region = tramp_map_region ();
  if (p->region == NULL)
    {
      free (p);
      return NULL;
    }

  p->prev = parent;
  p->free_trampolines = TRAMP_SLOTS;
  return p;
}

HEAP_T_ATTR
void
__gcc_nested_func_ptr_created (void *chain, void *func, void *dst)
{
  struct tramp_ctrl_data *curr;
  void **entry;
  int slot;

  pthread_once (&tramp_key_once, tramp_make_key);
  curr = (struct tramp_ctrl_data *) pthread_getspecific (tramp_key);

  if (curr == NULL || curr->free_trampolines == 0)
    {
      curr = allocate_tramp_ctrl (curr);
      if (curr == NULL)
	abort ();
      if (pthread_setspecific (tramp_key, curr) != 0)
	abort ();
    }

  slot = TRAMP_SLOTS - curr->free_trampolines;
  entry = (void **) (curr->region + TRAMP_FIRST
		     + (size_t) slot * TRAMP_SLOT_SIZE);
  entry[0] = chain;
  entry[1] = func;
  curr->free_trampolines -= 1;

  *(void **) dst = curr->region + TRAMP_PAGE + (size_t) slot * TRAMP_SLOT_SIZE;
}

HEAP_T_ATTR
void
__gcc_nested_func_ptr_deleted (void)
{
  struct tramp_ctrl_data *curr;

  pthread_once (&tramp_key_once, tramp_make_key);
  curr = (struct tramp_ctrl_data *) pthread_getspecific (tramp_key);
  if (curr == NULL)
    abort ();

  curr->free_trampolines += 1;

  if (curr->free_trampolines == TRAMP_SLOTS && curr->prev != NULL)
    {
      struct tramp_ctrl_data *prev = curr->prev;

      free_tramp_ctrl (curr);
      if (pthread_setspecific (tramp_key, prev) != 0)
	abort ();
    }
}
