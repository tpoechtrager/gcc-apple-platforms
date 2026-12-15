@ destroy: clobbers every register that a function may change: r0-r3, r9, r12, d0-d7, d16-d31.
@ magic_call (fn): sets r4-r8, r10, r11, d8-d15 to known values, calls fn, and returns the
@ number of those registers that fn changed.
	.syntax unified
	.arm
	.text
	.globl _destroy, _magic_call
_destroy:
	ldr	r0, =0xdeadbeef
	mov	r1, r0
	mov	r2, r0
	mov	r3, r0
	mov	r9, r0
	mov	r12, r0
	vmov	d0, r0, r1
	vmov	d1, r0, r1
	vmov	d2, r0, r1
	vmov	d3, r0, r1
	vmov	d4, r0, r1
	vmov	d5, r0, r1
	vmov	d6, r0, r1
	vmov	d7, r0, r1
#ifdef __ARM_NEON__
	vmov	d16, r0, r1
	vmov	d17, r0, r1
	vmov	d18, r0, r1
	vmov	d19, r0, r1
	vmov	d20, r0, r1
	vmov	d21, r0, r1
	vmov	d22, r0, r1
	vmov	d23, r0, r1
	vmov	d24, r0, r1
	vmov	d25, r0, r1
	vmov	d26, r0, r1
	vmov	d27, r0, r1
	vmov	d28, r0, r1
	vmov	d29, r0, r1
	vmov	d30, r0, r1
	vmov	d31, r0, r1
#endif
	bx	lr
	.ltorg

_magic_call:
	push	{r4-r8, r10, r11, lr}
	vpush	{d8-d15}
	mov	r12, r0
	mov	r4, #0x44
	mov	r5, #0x55
	mov	r6, #0x66
	mov	r8, #0x88
	mov	r10, #0xaa
	mov	r11, #0xbb
	ldr	r0, =0x70000000
	vmov	d8, r0, r4
	vmov	d9, r0, r5
	vmov	d10, r0, r6
	vmov	d11, r0, r8
	vmov	d12, r0, r10
	vmov	d13, r0, r11
	vmov	d14, r0, r12
	vmov	d15, r0, r0
	mov	r0, #0
	mov	r1, r12
	mov	r12, #0
	mov	r7, #0x77
	push	{r7}
	blx	r1
	pop	{r7}
	mov	r0, #0
	cmp	r4, #0x44
	addne	r0, r0, #1
	cmp	r5, #0x55
	addne	r0, r0, #1
	cmp	r6, #0x66
	addne	r0, r0, #1
	cmp	r8, #0x88
	addne	r0, r0, #1
	cmp	r10, #0xaa
	addne	r0, r0, #1
	cmp	r11, #0xbb
	addne	r0, r0, #1
	cmp	r7, #0x77
	addne	r0, r0, #1
	ldr	r1, =0x70000000
	vmov	r2, r3, d8
	cmp	r2, r1
	addne	r0, r0, #1
	cmp	r3, #0x44
	addne	r0, r0, #1
	vmov	r2, r3, d9
	cmp	r3, #0x55
	addne	r0, r0, #1
	vmov	r2, r3, d10
	cmp	r3, #0x66
	addne	r0, r0, #1
	vmov	r2, r3, d11
	cmp	r3, #0x88
	addne	r0, r0, #1
	vmov	r2, r3, d12
	cmp	r3, #0xaa
	addne	r0, r0, #1
	vmov	r2, r3, d13
	cmp	r3, #0xbb
	addne	r0, r0, #1
	vmov	r2, r3, d15
	cmp	r3, r1
	addne	r0, r0, #1
	vpop	{d8-d15}
	pop	{r4-r8, r10, r11, pc}
	.ltorg
