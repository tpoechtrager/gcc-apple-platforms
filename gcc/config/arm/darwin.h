/* Target definitions for 32-bit ARM running on iOS.

Copyright The GNU Toolchain Authors.
Based on aarch64/darwin.h, contributed by Iain Sandoe.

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

/* Enable Mach-O bits in generic ARM code.  */
#undef TARGET_MACHO
#define TARGET_MACHO 1

#undef DARWIN_ARM
#define DARWIN_ARM 1

/* This is used in generic code in darwin.cc.  */
#undef TARGET_64BIT
#define TARGET_64BIT 0

/* The thread-local variables of Darwin, as Clang uses them.  Clang has them
   for iOS from 9.0 on, where the table of the platforms says 8.0 for the
   64-bit code.  */
#undef DARWIN_NATIVE_TLS_P
#define DARWIN_NATIVE_TLS_P() true
#undef DARWIN_TLS_MIN_VERSION
#define DARWIN_TLS_MIN_VERSION(OS, MIN) \
  (strcmp ((OS), "ios") == 0 ? "9.0" : (MIN))

#define TARGET_OS_CPP_BUILTINS()		\
  do {						\
    builtin_define ("__LITTLE_ENDIAN__");	\
    /* Clang says 4 as well, whatever the alignment of the vectors, and 8 on \
       armv7k.  */						\
    cpp_undef (pfile, "__BIGGEST_ALIGNMENT__");		\
    builtin_define (TARGET_AAPCS16			\
		    ? "__BIGGEST_ALIGNMENT__=8"		\
		    : "__BIGGEST_ALIGNMENT__=4");	\
    darwin_cpp_builtins (pfile);		\
  } while (0)

/* The constant CFString objects of @"..." need the type and the hash table
   that darwin_init_cfstring_builtins creates.  */
#undef  SUBTARGET_INIT_BUILTINS
#define SUBTARGET_INIT_BUILTINS						\
  arm_builtin_decls[ARM_BUILTIN_CFSTRING]				\
    = darwin_init_cfstring_builtins ((ARM_BUILTIN_CFSTRING		\
				      << ARM_BUILTIN_SHIFT)		\
				     | ARM_BUILTIN_GENERAL)

/* There is no macOS on ARM with this port.  The platform is iOS, and, like
   Clang's, its default deployment target is iOS 6.0: the unwinder for SJLJ
   exceptions is hidden in libSystem for iOS before 5.0, and the linker wants a
   crt1.o that the SDK of iOS 11 does not have for iOS before 6.0.  For armv6,
   config.gcc sets the last version that runs on it.  */
#ifndef DARWIN_DEFAULT_PLATFORM_OS
#define DARWIN_DEFAULT_PLATFORM_OS "ios"
#endif
#ifndef DARWIN_DEFAULT_PLATFORM_VERSION
#define DARWIN_DEFAULT_PLATFORM_VERSION "6.0"
#endif

/* r7 is the frame pointer in ARM mode as well as in Thumb mode: the buffer
   of __builtin_setjmp holds it and the SJLJ unwinder of libSystem restores
   r7 from there.  */
#undef HARD_FRAME_POINTER_REGNUM
#define HARD_FRAME_POINTER_REGNUM THUMB_HARD_FRAME_POINTER_REGNUM

/* Every function that calls others has a frame record for backtraces, which
   no option disables, as in Clang.  */
#undef ARM_FRAME_RECORD
#define ARM_FRAME_RECORD 1

/* r9 is a scratch register since iOS 3: a function does not save it.  */
#undef SUBTARGET_CONDITIONAL_REGISTER_USAGE
#define SUBTARGET_CONDITIONAL_REGISTER_USAGE call_used_regs[9] = 1;

/* The aligned attribute without a value is 16 bytes, as in Clang.  */
#undef ATTRIBUTE_ALIGNED_VALUE
#define ATTRIBUTE_ALIGNED_VALUE 128

/* A bit-field is not an ordinary field, whatever its width.  */
#undef ARM_ORDINARY_BIT_FIELDS
#define ARM_ORDINARY_BIT_FIELDS 0

/* The vectors of the ABI have their natural alignment, up to 16 bytes, but
   the scalar types of 8 bytes only the alignment of a word (see
   ARM_ALIGN_8BYTE_MODES).  The stack stays aligned to a word, and a
   vector in memory is not assumed to be aligned to more than that of its
   location.  */
#undef BIGGEST_ALIGNMENT
#define BIGGEST_ALIGNMENT 128

/* The callee of a structure passed by reference on armv7k relies on the
   alignment of its type, as with Clang.  Give stack temporaries that
   alignment also when their mode needs less.  */
#define STACK_SLOT_ALIGNMENT(TYPE, MODE, ALIGN)				\
  (!(TYPE) ? (unsigned int) (ALIGN)					\
   : MAX ((unsigned int) LOCAL_ALIGNMENT ((TYPE), (ALIGN)),		\
	  TARGET_AAPCS16 && AGGREGATE_TYPE_P (TYPE)			\
	  ? MIN (TYPE_ALIGN (TYPE), MAX_SUPPORTED_STACK_ALIGNMENT) : 0))

/* Clang also prefers the alignment 8 for these types in __alignof__ (not
   alignof or _Alignof), and libstdc++ builds layouts with it
   (__aligned_buffer).  */
#define ALIGNOF_PREFERRED_ALIGNMENT(TYPE, ALIGN) \
  arm_darwin_preferred_alignment ((TYPE), (ALIGN))

/* Clang aligns the variables of the types of 8 bytes, long long and double,
   to 8 although the ABI aligns them to 4.  The 8-byte atomic operations rely
   on it: they are expanded inline only for an object that is known to be
   aligned to 8.  This does not change the layout of types.  */
#undef DATA_ALIGNMENT
#define DATA_ALIGNMENT(EXP, ALIGN)					\
  (((TREE_CODE (EXP) == INTEGER_TYPE || TREE_CODE (EXP) == REAL_TYPE)	\
    && TYPE_PRECISION (EXP) == 64 && (ALIGN) < DOUBLEWORD_ALIGNMENT)	\
   ? DOUBLEWORD_ALIGNMENT						\
   : ARM_EXPAND_ALIGNMENT (!optimize_size, EXP, ALIGN))

/* Apple documents 16 bytes for malloc, 8 are safe on every iOS.  */
#undef MALLOC_ABI_ALIGNMENT
#define MALLOC_ABI_ALIGNMENT 64

/* The size in bits up to which Clang pads an _Atomic type to a power of
   two.  */
#define DARWIN_ATOMIC_PROMOTE_WIDTH 64

/* Clang's __STDCPP_DEFAULT_NEW_ALIGNMENT__ is 16 bytes on Darwin.  */
#define DARWIN_NEW_ALIGNMENT 128

/* The structures and unions that are returned in r0 are those that Clang
   considers integer like, which includes no enumeration and no
   bit-field of a type of more than a word.  */
#undef ARM_APCS_INTEGER_LIKE_AS_CLANG
#define ARM_APCS_INTEGER_LIKE_AS_CLANG 1

/* iOS uses the ARM variant of the C++ ABI, although it is not AAPCS.  */
#undef TARGET_ARM_CXX_ABI
#define TARGET_ARM_CXX_ABI 1

/* Little-endian only.  */
#undef TARGET_ENDIAN_DEFAULT
#define TARGET_ENDIAN_DEFAULT 0

#undef TARGET_DEFAULT
#define TARGET_DEFAULT (TARGET_ENDIAN_DEFAULT)

/* The system tools call the architecture "armv7", "armv7s" for -march=armv7s
   and "armv6" for all variants of ARMv6.  ARCH_CANONICAL_SPECS makes -march=
   for -mcpu= too.  The CPU swift has the architecture armv7s.  */
#define DARWIN_ARCH_SPEC \
  "%{mabi=aapcs16:armv7k;march=armv7s*|mcpu=swift:armv7s;" \
  "march=armv6*:armv6;:armv7}"

/* ARMv6 has only 16-bit Thumb, which is not supported.  The code for armv7k
   is Thumb-2 by default, as Clang's.  */
#define DARWIN_MODE_SPECS						\
  "%{!marm:%{!mthumb:							\
     %{march=armv6*|mcpu=arm11*|mcpu=mpcore*:-marm;			\
       mabi=aapcs16:-mthumb}}}"

#undef SUBTARGET_EXTRA_SPECS
#define SUBTARGET_EXTRA_SPECS					\
  DARWIN_EXTRA_SPECS						\
  { "darwin_arch", DARWIN_ARCH_SPEC },				\
  { "darwin_crt2", "" },					\
  { "darwin_subarch", DARWIN_ARCH_SPEC },

#undef ASM_SPEC
#define ASM_SPEC "-arch %(darwin_arch) %{static} " ASM_MMACOSX_VERSION_MIN_SPEC

#undef CC1_SPEC
#define CC1_SPEC "%{!mkernel:%{!static:-fPIC}} " DARWIN_CC1_SPEC

#undef ENDFILE_SPEC
#define ENDFILE_SPEC " " TM_DESTRUCTOR

/* The start files of iOS.  From iOS 6 on, programs need none, and neither do
   those of watchOS, which has no version of iOS.  */
#undef DARWIN_CRT1_SPEC
#define DARWIN_CRT1_SPEC						\
  "%{!mabi=aapcs16:							\
     %:version-compare(< 3.1 mios-version-min= -lcrt1.o)		\
     %:version-compare(>< 3.1 6.0 mios-version-min= -lcrt1.3.1.o)}	\
   %{fgnu-tm: -lcrttms.o}"

#undef DARWIN_CRT3_SPEC
#define DARWIN_CRT3_SPEC ""

#undef DARWIN_DYLIB1_SPEC
#define DARWIN_DYLIB1_SPEC						\
  "%{!mabi=aapcs16:%:version-compare(< 3.1 mios-version-min= -ldylib1.o)}"

#undef DARWIN_BUNDLE1_SPEC
#define DARWIN_BUNDLE1_SPEC						\
  "%{!static:%{!mabi=aapcs16:						\
	       %:version-compare(< 3.1 mios-version-min= -lbundle1.o)}	\
	     %{fgnu-tm: -lcrttms.o}}"

/* The compact unwind information of Clang's objects is needed to unwind
   through their frames, so armv7k does not pass -no_compact_unwind, which
   darwin.h does for the targets that have GCC's unwind tables only.  ld64
   makes the compact unwind information of the DWARF tables of GCC.  */
#undef DARWIN_NOCOMPACT_UNWIND
#define DARWIN_NOCOMPACT_UNWIND						\
  "%{!mcompact-unwind:%{!mabi=aapcs16:%{!fuse-ld=lld:			\
     %:version-compare(>= 10.6 mmacosx-version-min= -no_compact_unwind)}}}"

/* Before iOS 5, the unwinder for SJLJ exceptions is in libgcc_s.1.dylib of the
   system.  Before iOS 7.0, libSystem has no __atomic_*_8 functions, and
   libatomic8_pre7.a of libgcc provides them (armv7k has none, and its
   libSystem has them for every deployment target).  From iOS 7.0 on, the
   linker takes them from libSystem.  */
#undef LIB_SPEC
#define LIB_SPEC							\
  "%{!static:-lSystem %{!mabi=aapcs16:					\
     %:version-compare(< 5.0 mios-version-min= -lgcc_s.1)}}		\
   %{!mabi=aapcs16:							\
     %:version-compare(< 7.0 mios-version-min= -latomic8_pre7)}"

/* Darwin binds locally for PIC code (the default).  */
#undef TARGET_BINDS_LOCAL_P
#define TARGET_BINDS_LOCAL_P darwin_binds_local_p

/* The assembler's comment character.  A semicolon separates statements.  */
#undef ASM_COMMENT_START
#define ASM_COMMENT_START "@"

#define LPREFIX "L"

#undef ASM_BYTE
#define ASM_BYTE "\t.byte\t"
#define ASM_SHORT "\t.short\t"
#define ASM_LONG "\t.long\t"

/* Mach-O has no aliases.  */
#undef SET_ASM_OP
#undef ASM_OUTPUT_DEF
#undef ASM_OUTPUT_DEF_FROM_DECLS

#undef ASM_DECLARE_FUNCTION_NAME
#define ASM_DECLARE_FUNCTION_NAME(STR, NAME, DECL)	\
  arm_darwin_declare_function_name (STR, NAME, DECL)

#undef TARGET_ASM_OUTPUT_IDENT
#define TARGET_ASM_OUTPUT_IDENT default_asm_output_ident_directive

/* There is no mcount in the libSystem of iOS.  */
#undef FUNCTION_PROFILER
#define FUNCTION_PROFILER(FILE, LABELNO) \
  sorry ("profiling is not supported on this target")

/* iOS on ARM uses SJLJ exceptions, not DWARF unwind tables, but armv7k
   does (arm_except_unwind_info).  */
#undef DWARF2_UNWIND_INFO
#define DWARF2_UNWIND_INFO 0

/* Structures are not padded to a multiple of 4 bytes.  */
#undef DEFAULT_STRUCTURE_SIZE_BOUNDARY
#define DEFAULT_STRUCTURE_SIZE_BOUNDARY 8

#undef DEFAULT_SIGNED_CHAR
#define DEFAULT_SIGNED_CHAR 1

/* Clang's ptrdiff_t is long on armv7k.  */
#undef PTRDIFF_TYPE
#define PTRDIFF_TYPE (TARGET_AAPCS16 ? "long int" : "int")

/* Heap trampolines are a table of finished trampolines in libheapt_w.a.  */
#undef DARWIN_HEAP_T_LIB
#define DARWIN_HEAP_T_LIB " -lheapt_w "

/* The specs of arm.h and those of Darwin.  Clang ignores -mdynamic-no-pic when
   it does not apply, so do we.  */
#undef DRIVER_SELF_SPECS
#define DRIVER_SELF_SPECS			\
  ARCH_CPU_CLEANUP_SPECS,			\
  MCPU_MTUNE_NATIVE_SPECS,			\
  DARWIN_MODE_SPECS,				\
  TARGET_MODE_SPECS,				\
  MULTILIB_ARCH_CANONICAL_SPECS,		\
  ARCH_CANONICAL_SPECS,				\
  "%<mdynamic-no-pic*",				\
  SUBTARGET_DRIVER_SELF_SPECS

#undef SUBTARGET_OVERRIDE_OPTIONS
#define SUBTARGET_OVERRIDE_OPTIONS					\
  do {									\
    target_flags &= ~MASK_MACHO_DYNAMIC_NO_PIC;				\
    if (!global_options_set.x_flag_section_anchors)			\
      flag_section_anchors = 0;						\
    SUBSUBTARGET_OVERRIDE_OPTIONS;					\
  } while (0)

/* The stack is aligned to 4 bytes on iOS, but Clang and NEON instructions
   rely on the alignment of the type in the memory for a return value.  */
#undef TARGET_OVERALIGN_STACK_TEMPS
#define TARGET_OVERALIGN_STACK_TEMPS true

/* Darwin has no anchors unless the port supports them, see
   DARWIN_SECTION_ANCHORS.  The anchors would also be used after the
   optimize attribute enables -fsection-anchors for a function, as the ARM
   optimization table does.  */
#undef TARGET_USE_ANCHORS_FOR_SYMBOL_P
#define TARGET_USE_ANCHORS_FOR_SYMBOL_P darwin_use_anchors_for_symbol_p

/* __clear_cache of libgcc.  libSystem has the function that does the
   system call.  */
#undef CLEAR_INSN_CACHE
#define CLEAR_INSN_CACHE(beg, end)				\
  extern void sys_icache_invalidate (void *start, size_t len);	\
  sys_icache_invalidate ((beg), (size_t)((end) - (beg)))

/* The constant pool holds the distance from a label to a symbol as their
   difference.  */
#undef GOT_PCREL
#define GOT_PCREL 0

/* ld64 drops the Thumb bit that the assembler adds to the address of a label
   in a table of addresses.  */
#undef THUMB2_CASESI_PIC
#define THUMB2_CASESI_PIC 1

/* ld64 inserts the branch islands that Thumb code of more than 16 MB needs
   only within a section, so all the code is in __text (the sections for
   static initializers and the coalesced code are renamed to it).  */
#undef DARWIN_SPLIT_TEXT_SECTIONS
#define DARWIN_SPLIT_TEXT_SECTIONS 0

#undef SUBTARGET_ENCODE_SECTION_INFO
#define SUBTARGET_ENCODE_SECTION_INFO darwin_encode_section_info

#define C_COMMON_OVERRIDE_OPTIONS				\
  do {								\
    SUBTARGET_C_COMMON_OVERRIDE_OPTIONS;			\
  } while (0)

#undef REGISTER_SUBTARGET_PRAGMAS
#define REGISTER_SUBTARGET_PRAGMAS() DARWIN_REGISTER_TARGET_PRAGMAS()

#undef TARGET_SET_DEFAULT_TYPE_ATTRIBUTES
#define TARGET_SET_DEFAULT_TYPE_ATTRIBUTES darwin_set_default_type_attributes

#undef PREFERRED_DEBUGGING_TYPE
#define PREFERRED_DEBUGGING_TYPE DWARF2_DEBUG

/* First available SYMBOL flag bit for use by subtargets.  */
#define SYMBOL_FLAG_SUBT_DEP (SYMBOL_FLAG_MACH_DEP)

/* ld64 segfaults on the categories of Objective-C objects that GCC emits
   with -fnext-runtime, unless it does not merge them.  Clang's objects
   link without this option.  */
#undef LINK_SPEC
#define LINK_SPEC DARWIN_LINK_SPEC " -no_objc_category_merging"
