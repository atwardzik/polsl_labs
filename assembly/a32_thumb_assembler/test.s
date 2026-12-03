.cpu cortex-m33
.syntax unified
.thumb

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

// test various instructions:
        //adds    r2, r3, #52

	bl	foo
	bl	_start
	mov	ip, r2
	mov	r2, ip
	mov	ip, sp
	b	.Ldetlen
	beq	.Ldetlen
	bge	.Ldetlen
	blt	.Ldetlen
	cmp	r0, r1
	cmp	r0, sp
	cmp	sp, r0
	cmp	ip, fp
	ldrb	r0, [r1, r2]
	ldrb	r1, [r2, #5]
	// lsls	r1, r2, #31
	// lsrs	r1, r2, #31
	// asrs	r1, r2, #31

.balign 4
foo:
	cmp	r0, r0
	bx	lr
	blx	r1

.balign 4
my_str: .asciz "Hello World!" // comment
