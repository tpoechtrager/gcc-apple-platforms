@ Results with garbage in the upper bits, and functions that return their argument unchanged
@ (the caller extends, or does not).
	.syntax unified
	.arm
	.text
	.globl _rs_garbage, _ru_garbage, _rh_garbage, _rb_garbage, _echo_s, _echo_u, _echo_h, _echo_b
_rs_garbage:
	ldr	r0, =0x12345680
	bx	lr
_ru_garbage:
	ldr	r0, =0x123456a5
	bx	lr
_rh_garbage:
	ldr	r0, =0x1234ff80
	bx	lr
_rb_garbage:
	ldr	r0, =0x12345601
	bx	lr
_echo_s:
_echo_u:
_echo_h:
_echo_b:
	bx	lr
	.ltorg
