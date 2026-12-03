.cpu cortex-m33
.syntax unified
.thumb

.global _start
.balign 4
_start:
	movs    r2, #0	                // counter
	adr     r1, my_str	        // str
	.Ldetlen:
		ldrb    r3, [r1, r2]
		adds	r2, #1
		cmp	r3, #0
		bne	.Ldetlen

	subs    r2, #1
	movs	r0, #1		        // stdout
	svc	#4		        // write

        //adds    r2, r3, #52

.balign 4
my_str: .asciz "Hello World!" // comment
