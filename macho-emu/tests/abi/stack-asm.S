@ call_misaligned (fn): calls fn with a stack that is 4 byte aligned and not 8 byte aligned.
	.syntax unified
	.arm
	.text
	.globl _call_misaligned
_call_misaligned:
	push	{r4, r7, lr}
	add	r7, sp, #4
	mov	r4, sp
	tst	sp, #4
	subeq	sp, sp, #4
	blx	r0
	mov	sp, r4
	pop	{r4, r7, pc}
