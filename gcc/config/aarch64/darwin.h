/* Target definitions for Arm64/Aarch64 running on macOS/iOS.

Copyright The GNU Toolchain Authors.
Contributed by Iain Sandoe.

This file is part of GCC.

GCC is free software; you can redistribute it and/or modify
it under the terms of the GNU General Public License as published by
the Free Software Foundation; either version 3, or (at your option)
any later version.

GCC is distributed in the hope that it will be useful,
but WITHOUT ANY WARRANTY; without even the implied warranty of
MERCHANTABILITY or FITNESS FOR A PARTICULAR PURPOSE.  See the
GNU General Public License for more details.

You should have received a copy of the GNU General Public License
along with GCC; see the file COPYING3.  If not see
<http://www.gnu.org/licenses/>.  */

/* Enable Mach-O bits in generic Aarch64 code.  */
#undef TARGET_MACHO
#define TARGET_MACHO 1

/* The five-pointer builtin jump buffer has room for 32-bit FP, label
   and SP slots followed by an optional 64-bit GCSPR slot.  */
#define BUILTIN_SETJMP_SLOT_MODE ptr_mode

#undef DARWIN_ARM64
#define DARWIN_ARM64 1

/* Use the AArch64 Darwin paths in the shared Mach-O code.  The AArch64
   backend uses TARGET_ILP32 to select the pointer and long widths.  */
#undef TARGET_64BIT
#define TARGET_64BIT 1

/* The arm64_32 ABI lays out nonzero bit-fields without using the
   alignment of their declared type.  */
#undef PCC_BITFIELD_TYPE_MATTERS
#define PCC_BITFIELD_TYPE_MATTERS (!TARGET_ILP32)

/* layout_decl skips ADJUST_FIELD_ALIGN when the field has explicit
   alignment.  Use the field decl in that scope to retain the natural
   alignment of explicitly aligned arm64_32 zero-width bit-fields.  */
#undef EMPTY_FIELD_BOUNDARY
#define EMPTY_FIELD_BOUNDARY \
  (TARGET_ILP32 && DECL_USER_ALIGN (decl) \
   ? MAX (32U, TYPE_ALIGN (TREE_TYPE (decl))) : 32U)

/* libobjc uses ADJUST_FIELD_ALIGN with a type encoding, where the compiler
   passes a tree, and cannot call the function.  The function changes only
   zero-width bit-fields on arm64_32; libobjc keeps the natural alignment.  */
#ifndef IN_TARGET_LIBS
#define ADJUST_FIELD_ALIGN(FIELD, TYPE, ALIGN) \
  aarch64_darwin_adjust_field_align (FIELD, TYPE, ALIGN)
#endif

#undef TARGET_ORDINARY_BIT_FIELD_P
#define TARGET_ORDINARY_BIT_FIELD_P aarch64_darwin_ordinary_bit_field_p

#ifdef DARWIN_ARM64_32
#undef AARCH64_ABI_DEFAULT
#define AARCH64_ABI_DEFAULT AARCH64_ABI_ILP32
#define DARWIN_ARM64_32_ABI_SPEC \
  "%{mabi=lp64:%earm64_32 requires '-mabi=ilp32'} "
#else
#define DARWIN_ARM64_32_ABI_SPEC ""
#endif

/* ld64 rejects the unwind tables that GCC writes itself in shared libraries
   of arm64_32.  darwin_driver_init leaves one -mabi=.  */
#define DARWIN_ARM64_ABI_SPEC \
  DARWIN_ARM64_32_ABI_SPEC \
  "%{mabi=ilp32:%{!fno-dwarf2-cfi-asm:-fdwarf2-cfi-asm}} "

#undef  PTRDIFF_TYPE
#define PTRDIFF_TYPE "long int"

#undef TARGET_PROMOTE_FUNCTION_MODE
#define TARGET_PROMOTE_FUNCTION_MODE aarch64_darwin_promote_fn_mode

#undef TARGET_PROMOTE_FUNCTION_MODE_CA
#define TARGET_PROMOTE_FUNCTION_MODE_CA aarch64_darwin_promote_function_mode_ca

#define TARGET_OS_CPP_BUILTINS()		\
  do {						\
    builtin_define ("__LITTLE_ENDIAN__");	\
    builtin_define ("__arm64");			\
    builtin_define ("__arm64__");		\
    darwin_cpp_builtins (pfile);		\
  } while (0)

/* The size in bits up to which Clang pads an _Atomic type to a power of
   two.  */
#define DARWIN_ATOMIC_PROMOTE_WIDTH 128

/* In Darwin's Arm64 ABI, chars are signed.  */

#undef DEFAULT_SIGNED_CHAR
#define DEFAULT_SIGNED_CHAR 1

/* Disable custom function descriptors on Darwin (we use heap-based
   trampolines).  */
#undef AARCH64_CUSTOM_FUNCTION_TEST
#define AARCH64_CUSTOM_FUNCTION_TEST 0

/* The thread-local variables of Darwin, as Clang uses them, also for
   arm64_32 where the descriptor has 32-bit words.  */
#undef DARWIN_NATIVE_TLS_P
#define DARWIN_NATIVE_TLS_P() true

/* Non-PIE executables are forbidden by the Arm64-darwin security model;
   remove the option from link-lines since they just produce a warning from
   ld64 and are then ignored anyway.  */
#undef DARWIN_NOPIE_SPEC
#define DARWIN_NOPIE_SPEC \
" %<no-pie %<fno-pie %<fno-PIE "

/* The default CPU depends on the platform, and for iOS on the minimum
   version, as in Clang.  Newer versions of iOS drop the older CPUs: iOS 18
   does not run on the A7, iOS 26 does not run on the A10.  The devices of
   tvOS gets the A7, LP64 watchOS gets the S9, and visionOS gets the A12.
   ARM64_32 watchOS 26 requires the S6, and earlier versions use the S4.
   The simulators, which run on a Mac, get the M1.
   macOS and Mac Catalyst keep the CPU of the Mac, which is the M1.  */
#define DARWIN_IOS_CPU_PLATFORM \
  "mios-version-min=*:" \
  "%:version-compare(>= 26.0 mios-version-min= -mcpu=apple-a12)" \
  "%:version-compare(>< 18.0 26.0 mios-version-min= -mcpu=apple-a10)" \
  "%:version-compare(< 18.0 mios-version-min= -mcpu=apple-a7);"
#define DARWIN_SIMULATOR_CPU_PLATFORMS \
  "mios-simulator-version-min=*|mtvos-simulator-version-min=*|" \
  "mwatchos-simulator-version-min=*|mxros-simulator-version-min=*"

/* The CPU of arm64_32.  In the arm64 compiler, %(VALUE) is that of arm64.  */
#ifdef DARWIN_ARM64_32
#define DARWIN_ARM64_32_CPU "%(VALUE)"
#else
#define DARWIN_ARM64_32_CPU "apple-s4"
#endif

#define DARWIN_WATCHOS_CPU \
  "%{mabi=ilp32:" \
  "%:version-compare(>= 26.0 mwatchos-version-min= -mcpu=apple-s6)" \
  "%:version-compare(< 26.0 mwatchos-version-min= -mcpu=" \
  DARWIN_ARM64_32_CPU ");:-mcpu=apple-s9}"

#undef OPTION_DEFAULT_SPECS
#define OPTION_DEFAULT_SPECS						\
  {"arch", "%{!march=*:%{!mcpu=*:-march=%(VALUE)}}" },			\
  {"cpu",  "%{!march=*:%{!mcpu=*:"					\
	   "%{" DARWIN_IOS_CPU_PLATFORM					\
	   "mtvos-version-min=*:-mcpu=apple-a7;"			\
	   "mwatchos-version-min=*:" DARWIN_WATCHOS_CPU ";"		\
	   DARWIN_SIMULATOR_CPU_PLATFORMS ":-mcpu=apple-m1;"		\
	   "mxros-version-min=*:-mcpu=apple-a12;"			\
	   "mabi=ilp32:-mcpu=" DARWIN_ARM64_32_CPU ";"			\
	   ":-mcpu=%(VALUE)}}}" },					\
  CONFIG_TUNE_SPEC

/* Force the default endianness and ABI flags onto the command line
   in order to make the other specs easier to write.  Match clang in
   silently ignoring mdynamic-no-pic */
#undef DRIVER_SELF_SPECS
#define DRIVER_SELF_SPECS \
"%{mbig-endian:%eDarwin platforms do not support big-endian arm64}" \
"%{!mlittle-endian:-mlittle-endian} " \
  DARWIN_ARM64_ABI_SPEC \
" %<mdynamic-no-pic* " \
  MCPU_MTUNE_NATIVE_SPECS \
  SUBTARGET_DRIVER_SELF_SPECS

/* We want -fPIC by default, unless we're using -static to compile for
   the kernel or some such.  */

#undef CC1_SPEC
#define CC1_SPEC \
"%{!mkernel:%{!static:-fPIC}} " DARWIN_CC1_SPEC

#undef ASM_SPEC
#define ASM_SPEC "-arch %(darwin_arch) %{march*} %{mtune*} "\
  ASM_OPTIONS " %{static} " ASM_MMACOSX_VERSION_MIN_SPEC

#undef ENDFILE_SPEC
#define ENDFILE_SPEC \
  " " TM_DESTRUCTOR

/* Use the architecture names recognized by the system tools.  */
#define DARWIN_ARCH_SPEC "%{mabi=ilp32:arm64_32;:arm64}"

#undef SUBTARGET_EXTRA_SPECS
#define SUBTARGET_EXTRA_SPECS					\
  DARWIN_EXTRA_SPECS						\
  { "darwin_arch", DARWIN_ARCH_SPEC },				\
  { "darwin_crt2", "" },					\
  { "darwin_subarch", DARWIN_ARCH_SPEC },

#undef TARGET_ASM_FILE_END
#define TARGET_ASM_FILE_END darwin_file_end

/* Darwin binds locally for PIC code (the default) without which
   we lose many in-lineing opportunities.  */
#undef TARGET_BINDS_LOCAL_P
#define TARGET_BINDS_LOCAL_P darwin_binds_local_p

/* Define the syntax of pseudo-ops, labels and comments.  */

#ifdef HAVE_GAS_MAX_SKIP_P2ALIGN
/* Support for -falign-* switches.  Use .p2align to ensure that code
   sections are padded with NOP instructions, rather than zeros.  */
#define ASM_OUTPUT_MAX_SKIP_ALIGN(FILE, LOG, MAX_SKIP)		\
  do								\
    {								\
      if ((LOG) != 0)						\
	{							\
	  if ((MAX_SKIP) == 0)					\
	    fprintf ((FILE), "\t.p2align %d\n", (int) (LOG));	\
	  else							\
	    fprintf ((FILE), "\t.p2align %d,,%d\n",		\
		     (int) (LOG), (int) (MAX_SKIP));		\
	}							\
    } while (0)

#endif /* HAVE_GAS_MAX_SKIP_P2ALIGN */

/* String containing the assembler's comment-starter.  */

#define ASM_COMMENT_START ";"

/* Define the syntax of pseudo-ops, labels and comments.  */

#define LPREFIX "L"

/* Assembler pseudos to introduce constants of various size.  */

#define ASM_BYTE "\t.byte\t"
#define ASM_SHORT "\t.short\t"
#define ASM_LONG "\t.long\t"
#define ASM_QUAD "\t.quad\t"

/* darwinpcs reserves X18.  */
#undef FIXED_X18
#define FIXED_X18 1
#undef CALL_USED_X18
#define CALL_USED_X18 0

/* Assign a static chain regnum.  At the moment using R16 (IP0) is
   available.  */
#undef STATIC_CHAIN_REGNUM
#define STATIC_CHAIN_REGNUM	R16_REGNUM

/* Heap trampoline support in a CRT.  */
#undef DARWIN_HEAP_T_LIB
#define DARWIN_HEAP_T_LIB " -lheapt_w "

#define SUBTARGET_ENCODE_SECTION_INFO  darwin_encode_section_info

#undef ASM_MAYBE_OUTPUT_ENCODED_ADDR_RTX
#define ASM_MAYBE_OUTPUT_ENCODED_ADDR_RTX(FILE, ENCODING, SIZE, ADDR, DONE) \
  if (TARGET_64BIT)							\
    {									\
      /* On arm64_32 only indirect pointers (personality routines) go	\
	 through the GOT.  Other pointers, such as the start of a	\
	 function in an FDE, are PC-relative differences.  With the	\
	 GOT, ld64 fails with "sectionForAddress" when the object file	\
	 has more than a few dozen functions.  */			\
      if ((SIZE) == 4 && ((ENCODING) & 0x70) == DW_EH_PE_pcrel		\
	  && (!TARGET_ILP32 || ((ENCODING) & DW_EH_PE_indirect)))	\
	{								\
	  static unsigned got_pcr_count = 0;				\
	  fprintf (FILE, "L_got_pcr%d:\n" ASM_LONG, got_pcr_count);	\
	  assemble_name (FILE, XSTR (ADDR, 0));				\
	  fprintf (FILE, "@GOT-L_got_pcr%d", got_pcr_count++);		\
	  goto DONE;							\
	}								\
    }									\
  else									\
    {									\
      if (ENCODING == ASM_PREFERRED_EH_DATA_FORMAT (2, 1))		\
	{								\
	  gcc_unreachable (); /* no 32b support yet.*/			\
	  goto DONE;							\
	}								\
    }

#undef ASM_DECLARE_FUNCTION_NAME
#define ASM_DECLARE_FUNCTION_NAME(STR, NAME, DECL)	\
  aarch64_darwin_declare_function_name (STR, NAME, DECL)

/* Darwin assemblers support the .ident directive.  */

#undef TARGET_ASM_OUTPUT_IDENT
#define TARGET_ASM_OUTPUT_IDENT default_asm_output_ident_directive

/* Darwin has experimental support for section anchors on aarch64*; it is
   not enabled by default (the -fsection-anchors is required), see below.  */

#undef TARGET_ASM_OUTPUT_ANCHOR
#define TARGET_ASM_OUTPUT_ANCHOR darwin_asm_output_anchor

#undef TARGET_USE_ANCHORS_FOR_SYMBOL_P
#define TARGET_USE_ANCHORS_FOR_SYMBOL_P darwin_use_anchors_for_symbol_p

#undef DARWIN_SECTION_ANCHORS
#define DARWIN_SECTION_ANCHORS 1

/* Executable stack is prohibited by the system security policy.  */
#undef HAVE_ENABLE_EXECUTE_STACK

/* Pull in the stuff common to all Darwin-based platforms.  */
#define C_COMMON_OVERRIDE_OPTIONS				\
  do {								\
    SUBTARGET_C_COMMON_OVERRIDE_OPTIONS;			\
  } while (0)

/* We do not have a definition for a tiny code model.
   Section anchors are (probably) not useful with ld64 atom model so
   default them off - this can be overridden by the user at present.
   mdynamic-no-pic is silently ignored by clang (and not applicable
   to this port).  */
#undef SUBTARGET_OVERRIDE_OPTIONS
#define SUBTARGET_OVERRIDE_OPTIONS					\
  do {									\
    if (global_options.x_aarch64_cmodel_var == AARCH64_CMODEL_TINY)	\
      sorry ("code model %qs is not supported on Darwin platforms",	\
	     "tiny");							\
    if (!global_options_set.x_flag_section_anchors)			\
      flag_section_anchors = 0;						\
    target_flags &= ~MASK_MACHO_DYNAMIC_NO_PIC;				\
  } while (0); 								\
  SUBSUBTARGET_OVERRIDE_OPTIONS

#undef  SUBTARGET_INIT_BUILTINS
#define SUBTARGET_INIT_BUILTINS						\
  do {									\
    aarch64_builtin_decls[AARCH64_BUILTIN_CFSTRING]			\
      = darwin_init_cfstring_builtins ((AARCH64_BUILTIN_CFSTRING << AARCH64_BUILTIN_SHIFT) | AARCH64_BUILTIN_GENERAL); \
  } while(0)

/* Darwin on Arm64 uses dwarf-2.  */
#ifndef DARWIN_PREFER_DWARF
# undef PREFERRED_DEBUGGING_TYPE
# define PREFERRED_DEBUGGING_TYPE DWARF2_DEBUG
#endif

#undef REGISTER_SUBTARGET_PRAGMAS
#define REGISTER_SUBTARGET_PRAGMAS() DARWIN_REGISTER_TARGET_PRAGMAS()

#undef TARGET_SET_DEFAULT_TYPE_ATTRIBUTES
#define TARGET_SET_DEFAULT_TYPE_ATTRIBUTES darwin_set_default_type_attributes

/* FIXME:  CHECK Define the shadow offset for asan.  */
#undef SUBTARGET_SHADOW_OFFSET
#define SUBTARGET_SHADOW_OFFSET (HOST_WIDE_INT_1 << 44)

/* First available SYMBOL flag bit for use by subtargets.  */
#define SYMBOL_FLAG_SUBT_DEP (SYMBOL_FLAG_MACH_DEP)

#undef ASM_OUTPUT_DEF_FROM_DECLS

#undef CLEAR_INSN_CACHE
#define CLEAR_INSN_CACHE(beg, end)				\
  extern void sys_icache_invalidate(void *start, size_t len);	\
  sys_icache_invalidate ((beg), (size_t)((end)-(beg)))
