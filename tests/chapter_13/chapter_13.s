	.section .rodata
	.align 16
.Ldbl.70:
	.quad -0

	.section .rodata
	.align 8
.Ldbl.69:
	.quad 2200

	.section .rodata
	.align 8
.Ldbl.68:
	.quad 4

	.section .rodata
	.align 8
.Ldbl.67:
	.quad 1

	.section .rodata
	.align 8
.Ldbl.66:
	.quad 0

	.data
	.align 8
zero.1:
	.quad 0

	.global main
main:
	pushq	%rbp
	movq	%rsp, %rbp
	subq	$8, %rsp
	pushq	%rbx
	movsd	.Ldbl.66(%rip), %xmm14
	movsd	%xmm14, -8(%rbp)
	movsd	-8(%rbp), %xmm15
	divsd	zero.1(%rip), %xmm15
	movsd	%xmm15, -8(%rbp)
	movsd	.Ldbl.66(%rip), %xmm15
	comisd	-8(%rbp), %xmm15
	movl	$0, %eax
	seta	%al
	cmpl	$0, %eax
	jne	.Lor_true.7
	movsd	-8(%rbp), %xmm15
	comisd	.Ldbl.66(%rip), %xmm15
	movl	$0, %ebx
	sete	%bl
	movl	$0, %r9d
	setnp	%r9b
	andl	%r9d, %ebx
	cmpl	$0, %ebx
	jne	.Lor_true.7
	movl	$0, %eax
	jmp	.Lor_end.8
.Lor_true.7:
	movl	$1, %eax
.Lor_end.8:
	cmpl	$0, %eax
	jne	.Lor_true.11
	movsd	-8(%rbp), %xmm15
	comisd	.Ldbl.66(%rip), %xmm15
	movl	$0, %eax
	seta	%al
	cmpl	$0, %eax
	jne	.Lor_true.11
	movl	$0, %eax
	jmp	.Lor_end.12
.Lor_true.11:
	movl	$1, %eax
.Lor_end.12:
	cmpl	$0, %eax
	jne	.Lor_true.15
	movsd	.Ldbl.66(%rip), %xmm15
	comisd	-8(%rbp), %xmm15
	movl	$0, %eax
	setae	%al
	cmpl	$0, %eax
	jne	.Lor_true.15
	movl	$0, %eax
	jmp	.Lor_end.16
.Lor_true.15:
	movl	$1, %eax
.Lor_end.16:
	cmpl	$0, %eax
	jne	.Lor_true.19
	movsd	-8(%rbp), %xmm15
	comisd	.Ldbl.66(%rip), %xmm15
	movl	$0, %eax
	setae	%al
	cmpl	$0, %eax
	jne	.Lor_true.19
	movl	$0, %eax
	jmp	.Lor_end.20
.Lor_true.19:
	movl	$1, %eax
.Lor_end.20:
	cmpl	$0, %eax
	je	.Lif_end.4
	movl	$1, %eax
	popq	%rbx
	movq	%rbp, %rsp
	popq	%rbp
	ret
.Lif_end.4:
	movsd	.Ldbl.67(%rip), %xmm15
	comisd	-8(%rbp), %xmm15
	movl	$0, %eax
	seta	%al
	cmpl	$0, %eax
	jne	.Lor_true.27
	movsd	.Ldbl.67(%rip), %xmm15
	comisd	-8(%rbp), %xmm15
	movl	$0, %ebx
	sete	%bl
	movl	$0, %r9d
	setnp	%r9b
	andl	%r9d, %ebx
	cmpl	$0, %ebx
	jne	.Lor_true.27
	movl	$0, %eax
	jmp	.Lor_end.28
.Lor_true.27:
	movl	$1, %eax
.Lor_end.28:
	cmpl	$0, %eax
	jne	.Lor_true.32
	movsd	.Ldbl.67(%rip), %xmm15
	comisd	-8(%rbp), %xmm15
	movl	$0, %eax
	seta	%al
	cmpl	$0, %eax
	jne	.Lor_true.32
	movl	$0, %eax
	jmp	.Lor_end.33
.Lor_true.32:
	movl	$1, %eax
.Lor_end.33:
	cmpl	$0, %eax
	jne	.Lor_true.37
	movsd	-8(%rbp), %xmm15
	comisd	.Ldbl.67(%rip), %xmm15
	movl	$0, %eax
	setae	%al
	cmpl	$0, %eax
	jne	.Lor_true.37
	movl	$0, %eax
	jmp	.Lor_end.38
.Lor_true.37:
	movl	$1, %eax
.Lor_end.38:
	cmpl	$0, %eax
	jne	.Lor_true.42
	movsd	.Ldbl.67(%rip), %xmm15
	comisd	-8(%rbp), %xmm15
	movl	$0, %eax
	setae	%al
	cmpl	$0, %eax
	jne	.Lor_true.42
	movl	$0, %eax
	jmp	.Lor_end.43
.Lor_true.42:
	movl	$1, %eax
.Lor_end.43:
	cmpl	$0, %eax
	je	.Lif_end.22
	movl	$2, %eax
	popq	%rbx
	movq	%rbp, %rsp
	popq	%rbp
	ret
.Lif_end.22:
	movsd	-8(%rbp), %xmm15
	comisd	-8(%rbp), %xmm15
	movl	$0, %ebx
	sete	%bl
	movl	$0, %r9d
	setnp	%r9b
	andl	%r9d, %ebx
	cmpl	$0, %ebx
	je	.Lif_end.45
	movl	$3, %eax
	popq	%rbx
	movq	%rbp, %rsp
	popq	%rbp
	ret
.Lif_end.45:
	movsd	-8(%rbp), %xmm15
	comisd	-8(%rbp), %xmm15
	movl	$0, %ebx
	setne	%bl
	movl	$0, %r9d
	setp	%r9b
	orl	%r9d, %ebx
	cmpl	$0, %ebx
	movl	$0, %eax
	sete	%al
	cmpl	$0, %eax
	je	.Lif_end.47
	movl	$4, %eax
	popq	%rbx
	movq	%rbp, %rsp
	popq	%rbp
	ret
.Lif_end.47:
	movsd	-8(%rbp), %xmm0
	call	double_isnan@PLT
	cmpl	$0, %eax
	movl	$0, %eax
	sete	%al
	cmpl	$0, %eax
	je	.Lif_end.50
	movl	$5, %eax
	popq	%rbx
	movq	%rbp, %rsp
	popq	%rbp
	ret
.Lif_end.50:
	movsd	.Ldbl.68(%rip), %xmm0
	mulsd	-8(%rbp), %xmm0
	call	double_isnan@PLT
	cmpl	$0, %eax
	movl	$0, %eax
	sete	%al
	cmpl	$0, %eax
	je	.Lif_end.53
	movl	$6, %eax
	popq	%rbx
	movq	%rbp, %rsp
	popq	%rbp
	ret
.Lif_end.53:
	movsd	.Ldbl.69(%rip), %xmm0
	divsd	-8(%rbp), %xmm0
	call	double_isnan@PLT
	cmpl	$0, %eax
	movl	$0, %eax
	sete	%al
	cmpl	$0, %eax
	je	.Lif_end.58
	movl	$7, %eax
	popq	%rbx
	movq	%rbp, %rsp
	popq	%rbp
	ret
.Lif_end.58:
	movsd	-8(%rbp), %xmm0
	xorpd	.Ldbl.70(%rip), %xmm0
	call	double_isnan@PLT
	cmpl	$0, %eax
	movl	$0, %eax
	sete	%al
	cmpl	$0, %eax
	je	.Lif_end.62
	movl	$8, %eax
	popq	%rbx
	movq	%rbp, %rsp
	popq	%rbp
	ret
.Lif_end.62:
	movl	$0, %eax
	popq	%rbx
	movq	%rbp, %rsp
	popq	%rbp
	ret

	.section .note.GNU-stack,"",@progbits
