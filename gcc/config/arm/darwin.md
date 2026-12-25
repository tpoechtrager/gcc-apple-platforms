;; Machine description patterns for ARM Darwin (Mach-O).
;;
;; This file is part of GCC.
;;
;; GCC is free software; you can redistribute it and/or modify it
;; under the terms of the GNU General Public License as published by
;; the Free Software Foundation; either version 3, or (at your option)
;; any later version.
;;
;; GCC is distributed in the hope that it will be useful, but
;; WITHOUT ANY WARRANTY; without even the implied warranty of
;; MERCHANTABILITY or FITNESS FOR A PARTICULAR PURPOSE.  See the GNU
;; General Public License for more details.
;;
;; You should have received a copy of the GNU General Public License
;; along with GCC; see the file COPYING3.  If not see
;; <http://www.gnu.org/licenses/>.

;; Load the address of a symbol or label that is at a fixed distance from the
;; code.  This is one insn up to the end of reload, without the label that the
;; distance is relative to, so that it can be duplicated, rematerialized and
;; CSEd.
(define_insn_and_split "machopic_load_pcrel"
  [(set (match_operand:SI 0 "s_register_operand" "=r")
	(unspec:SI [(match_operand:SI 1 "" "X")] UNSPEC_MACHOPIC_PCREL))]
  "TARGET_MACHO && TARGET_32BIT"
  "#"
  "&& reload_completed"
  [(const_int 0)]
{
  arm_split_machopic_load_pcrel (operands);
  DONE;
}
  [(set_attr "type" "multiple")
   (set_attr "length" "12")]
)

(define_insn "machopic_movw"
  [(set (match_operand:SI 0 "s_register_operand" "=r")
	(unspec:SI [(match_operand:SI 1 "" "X")
		    (match_operand 2 "const_int_operand")
		    (match_operand 3 "const_int_operand")]
		   UNSPEC_MACHOPIC_LO))]
  "TARGET_MACHO && TARGET_HAVE_MOVT"
  "movw%?\t%0, #:lower16:(%cc1-(LPIC%c2+%c3))"
  [(set_attr "predicable" "yes")
   (set_attr "type" "mov_imm")]
)

(define_insn "machopic_movt"
  [(set (match_operand:SI 0 "s_register_operand" "=r")
	(unspec:SI [(match_operand:SI 1 "s_register_operand" "0")
		    (match_operand:SI 2 "" "X")
		    (match_operand 3 "const_int_operand")
		    (match_operand 4 "const_int_operand")]
		   UNSPEC_MACHOPIC_HI))]
  "TARGET_MACHO && TARGET_HAVE_MOVT"
  "movt%?\t%0, #:upper16:(%cc2-(LPIC%c3+%c4))"
  [(set_attr "predicable" "yes")
   (set_attr "type" "alu_sreg")]
)

;; The thread-local variables of Darwin.  R0 holds the address of the
;; descriptor of the variable, which has the address of a function that
;; returns the address of the variable in R0.  Like the function of dyld,
;; the call keeps all registers except R0, R9, R12 and LR, and the flags.
;; It is no call insn, so the register allocator does not look at the
;; registers that a call changes: the insn clobbers them itself.  R9 is
;; allocatable on Darwin, and dyld's function may change it, as Clang's
;; CSR_iOS_TLSCall allows.  The code loads the function into IP.
(define_insn "tlv_small"
  [(set (reg:SI R0_REGNUM)
	(unspec:SI [(reg:SI R0_REGNUM)] UNSPEC_TLV))
   (clobber (reg:SI IP_REGNUM))
   (clobber (reg:SI LR_REGNUM))
   (clobber (reg:SI 9))
   (clobber (reg:CC CC_REGNUM))]
  "TARGET_MACHO && TARGET_32BIT"
  "ldr\\t%|ip, [r0]\;blx\\t%|ip"
  [(set_attr "type" "call")
   (set_attr "length" "8")]
)

;; The jump buffer holds the address of the receiver, and code that was not
;; compiled by GCC jumps there: the unwinder for SJLJ exceptions and Clang's
;; __builtin_longjmp.  The lowest bit has to select Thumb mode.
(define_expand "builtin_setjmp_setup"
  [(match_operand 0 "general_operand")]
  "TARGET_MACHO && TARGET_THUMB2"
{
  rtx addr = plus_constant (Pmode, force_reg (Pmode, operands[0]),
			    GET_MODE_SIZE (Pmode));
  rtx mem = gen_rtx_MEM (Pmode, addr);
  rtx reg = force_reg (Pmode, mem);
  emit_move_insn (mem, expand_simple_binop (Pmode, IOR, reg, const1_rtx,
					    NULL_RTX, 1, OPTAB_DIRECT));
  DONE;
})

;; The generic __builtin_longjmp uses indirect_jump, which sets the lowest bit
;; of the address in Thumb mode.  The receiver of a jump buffer carries its
;; own mode (see builtin_setjmp_setup), and may be an ARM function.
(define_expand "builtin_longjmp"
  [(use (match_operand 0 "register_operand"))]
  "TARGET_MACHO"
{
  rtx buf = operands[0];
  rtx fp = gen_rtx_MEM (Pmode, buf);
  rtx lab = gen_rtx_MEM (Pmode, plus_constant (Pmode, buf,
					       GET_MODE_SIZE (Pmode)));
  rtx stack = gen_rtx_MEM (Pmode, plus_constant (Pmode, buf,
						 2 * GET_MODE_SIZE (Pmode)));

  emit_clobber (gen_rtx_MEM (BLKmode, gen_rtx_SCRATCH (VOIDmode)));
  emit_clobber (gen_rtx_MEM (BLKmode, hard_frame_pointer_rtx));
  lab = copy_to_reg (lab);
  fp = copy_to_reg (fp);
  emit_stack_restore (SAVE_NONLOCAL, stack);
  emit_insn (gen_blockage ());
  emit_clobber (hard_frame_pointer_rtx);
  emit_clobber (frame_pointer_rtx);
  emit_move_insn (hard_frame_pointer_rtx, fp);
  emit_use (hard_frame_pointer_rtx);
  emit_use (stack_pointer_rtx);
  emit_jump_insn (gen_rtx_SET (pc_rtx, lab));
  emit_barrier ();
  DONE;
})
