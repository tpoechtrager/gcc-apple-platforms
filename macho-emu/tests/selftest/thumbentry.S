	.syntax unified
	.thumb
	.text
	.globl start
	.thumb_func
start:
	movs r0, #42
	movw r12, #1
	svc #0x80
