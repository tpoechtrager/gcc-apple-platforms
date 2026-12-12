/* 8-byte atomic operations of 32-bit ARM Darwin.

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

/* The compiler calls these functions for 8-byte atomic operations that it
   does not expand inline: on memory that it does not know to be aligned to
   8 (a long long member after an int, a long long *) and in ARM state.
   Clang expands the operations inline with ldrexd and strexd for 8-aligned
   memory, so these functions use the same instructions for an 8-aligned
   address.  An operation of this file and an inline one on the same object
   are then atomic with each other.  An address that is not a multiple of 8
   (ldrexd traps on it) is accessed under a lock.  An object has one
   address, so it is never accessed in both ways.

   This file has the __sync_*_8 functions, which no libSystem has, and the
   lock.  The __atomic_*_8 functions are in darwin-atomic-8-pre7.c, a
   separate archive that the driver links only for a deployment target
   before iOS 7.0.  libSystem hides them from such a target, and the iOS 4.2
   SDK of armv6 has none.  From iOS 7.0 on, libSystem has them (compiler-rt),
   as it has for Clang, and the linker takes them from there.  The archive
   calls the functions of this file, so that every operation of a program on
   an address that is not aligned uses the same lock.  The exception is
   __atomic_fetch_nand_8, which libSystem lacks: it is in
   darwin-atomic-8-nand.c.

   Every operation is sequentially consistent, whatever the memory order is.
   ldrexd needs ARMv6K, which armv6 (ARM1176) has.  The registers of ldrexd
   and strexd are fixed to r2 and r4, because in ARM state they must be an
   even pair, which an operand of 8 bytes does not guarantee.  */

#ifndef inhibit_libc

typedef unsigned long long u64;

static int lock_word;

static void
lock (void)
{
  while (__atomic_exchange_n (&lock_word, 1, __ATOMIC_ACQUIRE))
    ;
}

static void
unlock (void)
{
  __atomic_store_n (&lock_word, 0, __ATOMIC_RELEASE);
}

#define ALIGNED_8(p) ((((__UINTPTR_TYPE__) (p)) & 7) == 0)

/* Replace the value at P by OPS (the old value in %Q0 and %R0, the operand V
   in %Q4 and %R4, the new value in %Q1 and %R1) and return the old value.  */
#define RMW(OPS)							\
  do {									\
    register u64 old __asm__ ("r2");					\
    register u64 nw __asm__ ("r4");					\
    unsigned int tmp;							\
    __atomic_thread_fence (__ATOMIC_SEQ_CST);				\
    __asm__ __volatile__ ("1:\tldrexd\t%0, %H0, [%3]\n"			\
			  OPS						\
			  "\tstrexd\t%2, %1, %H1, [%3]\n"		\
			  "\tcmp\t%2, #0\n"				\
			  "\tbne\t1b"					\
			  : "=&r" (old), "=&r" (nw), "=&r" (tmp)	\
			  : "r" (p), "r" (v)				\
			  : "cc", "memory");				\
    __atomic_thread_fence (__ATOMIC_SEQ_CST);				\
    return old;								\
  } while (0)

#define OPS_add "\tadds\t%Q1, %Q0, %Q4\n\tadc\t%R1, %R0, %R4\n"
#define OPS_sub "\tsubs\t%Q1, %Q0, %Q4\n\tsbc\t%R1, %R0, %R4\n"
#define OPS_and "\tand\t%Q1, %Q0, %Q4\n\tand\t%R1, %R0, %R4\n"
#define OPS_or "\torr\t%Q1, %Q0, %Q4\n\torr\t%R1, %R0, %R4\n"
#define OPS_xor "\teor\t%Q1, %Q0, %Q4\n\teor\t%R1, %R0, %R4\n"
#define OPS_nand OPS_and "\tmvn\t%Q1, %Q1\n\tmvn\t%R1, %R1\n"
#define OPS_xchg "\tmov\t%Q1, %Q4\n\tmov\t%R1, %R4\n"

#define EXPR_add(old, v) ((old) + (v))
#define EXPR_sub(old, v) ((old) - (v))
#define EXPR_and(old, v) ((old) & (v))
#define EXPR_or(old, v) ((old) | (v))
#define EXPR_xor(old, v) ((old) ^ (v))
#define EXPR_nand(old, v) (~((old) & (v)))
#define EXPR_xchg(old, v) (v)

/* rmw_NAME (p, v) stores EXPR_NAME (old, v) at P and returns old.  */
#define DEFINE_RMW(NAME)						\
  static u64								\
  rmw_##NAME (volatile u64 *p, u64 v)					\
  {									\
    if (ALIGNED_8 (p))							\
      RMW (OPS_##NAME);							\
    lock ();								\
    u64 old = *p;							\
    *p = EXPR_##NAME (old, v);						\
    unlock ();								\
    return old;								\
  }

DEFINE_RMW (add)
DEFINE_RMW (sub)
DEFINE_RMW (and)
DEFINE_RMW (or)
DEFINE_RMW (xor)
DEFINE_RMW (nand)
DEFINE_RMW (xchg)

/* Store DESIRED at P if it holds EXPECTED, and return the old value.  */
static u64
cas (volatile u64 *p, u64 expected, u64 desired)
{
  if (ALIGNED_8 (p))
    {
      register u64 old __asm__ ("r2");
      register u64 nw __asm__ ("r4");
      unsigned int tmp, tmp2;
      __atomic_thread_fence (__ATOMIC_SEQ_CST);
      __asm__ __volatile__ ("1:\tldrexd\t%0, %H0, [%4]\n"
			    "\teor\t%2, %Q0, %Q5\n"
			    "\teor\t%3, %R0, %R5\n"
			    "\torrs\t%2, %2, %3\n"
			    "\tbne\t2f\n"
			    "\tmov\t%Q1, %Q6\n"
			    "\tmov\t%R1, %R6\n"
			    "\tstrexd\t%2, %1, %H1, [%4]\n"
			    "\tcmp\t%2, #0\n"
			    "\tbne\t1b\n"
			    "2:\tclrex"
			    : "=&r" (old), "=&r" (nw), "=&r" (tmp),
			      "=&r" (tmp2)
			    : "r" (p), "r" (expected), "r" (desired)
			    : "cc", "memory");
      __atomic_thread_fence (__ATOMIC_SEQ_CST);
      return old;
    }
  lock ();
  u64 old = *p;
  if (old == expected)
    *p = desired;
  unlock ();
  return old;
}

/* The load of __atomic_load_8 in darwin-atomic-8-pre7.c.  It does not store,
   so it works on read-only memory.  */
u64
__darwin_atomic_load_8 (volatile void *ptr)
{
  volatile u64 *p = ptr;
  if (ALIGNED_8 (p))
    {
      register u64 v __asm__ ("r2");
      __atomic_thread_fence (__ATOMIC_SEQ_CST);
      __asm__ __volatile__ ("ldrexd\t%0, %H0, [%1]\n\tclrex"
			    : "=&r" (v) : "r" (p) : "memory");
      __atomic_thread_fence (__ATOMIC_SEQ_CST);
      return v;
    }
  lock ();
  u64 v = *p;
  unlock ();
  return v;
}

#define DEFINE_OPS(NAME)						\
  u64									\
  __sync_fetch_and_##NAME##_8 (volatile void *ptr, u64 v)		\
  {									\
    return rmw_##NAME (ptr, v);						\
  }									\
  u64									\
  __sync_##NAME##_and_fetch_8 (volatile void *ptr, u64 v)		\
  {									\
    return EXPR_##NAME (rmw_##NAME (ptr, v), v);			\
  }

DEFINE_OPS (add)
DEFINE_OPS (sub)
DEFINE_OPS (and)
DEFINE_OPS (or)
DEFINE_OPS (xor)
DEFINE_OPS (nand)

u64
__sync_val_compare_and_swap_8 (volatile void *ptr, u64 expected, u64 desired)
{
  return cas (ptr, expected, desired);
}

_Bool
__sync_bool_compare_and_swap_8 (volatile void *ptr, u64 expected, u64 desired)
{
  return cas (ptr, expected, desired) == expected;
}

u64
__sync_lock_test_and_set_8 (volatile void *ptr, u64 v)
{
  return rmw_xchg (ptr, v);
}

void
__sync_lock_release_8 (volatile void *ptr)
{
  rmw_xchg (ptr, 0);
}

#endif /* inhibit_libc */
