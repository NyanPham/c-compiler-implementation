	.section .rodata
	.align 8
.Ldbl.45:
	.quad -40

	.section .rodata
	.align 8
.Ldbl.44:
	.quad -30

	.section .rodata
	.align 8
.Ldbl.43:
	.quad -20

	.global main
main:
	pushq	%rbp
	movq	%rsp, %rbp
	subq	$56, %rsp
	pushq	%rbx
	movl	$1, -24(%rbp)
	movl	$2, -20(%rbp)
	movl	$0, -48(%rbp)
	movl	$0, -44(%rbp)
	movl	-24(%rbp), %eax
	cmpl	$1, %eax
	movl	$0, %eax
	setne	%al
	cmpl	$0, %eax
	je	.Lif_end.4
	movl	$1, %eax
	popq	%rbx
	movq	%rbp, %rsp
	popq	%rbp
	ret
.Lif_end.4:
	movl	-20(%rbp), %eax
	cmpl	$2, %eax
	movl	$0, %eax
	setne	%al
	cmpl	$0, %eax
	je	.Lif_end.7
	movl	$2, %eax
	popq	%rbx
	movq	%rbp, %rsp
	popq	%rbp
	ret
.Lif_end.7:
	leaq	-24(%rbp), %r9
	leaq	(%r9), %r9
	movsd	.Ldbl.43(%rip), %xmm14
	movsd	%xmm14, (%r9)
	leaq	-24(%rbp), %r9
	leaq	8(%r9), %r9
	movsd	.Ldbl.44(%rip), %xmm14
	movsd	%xmm14, (%r9)
	leaq	-24(%rbp), %r9
	leaq	16(%r9), %r9
	movsd	.Ldbl.45(%rip), %xmm14
	movsd	%xmm14, (%r9)
	movq	-24(%rbp), %r10
	movq	%r10, -48(%rbp)
	movq	-16(%rbp), %r10
	movq	%r10, -40(%rbp)
	movq	-8(%rbp), %r10
	movq	%r10, -32(%rbp)
	leaq	-48(%rbp), %r9
	leaq	(%r9), %r9
	movsd	(%r9), %xmm0
	comisd	.Ldbl.43(%rip), %xmm0
	movl	$0, %ebx
	setne	%bl
	movl	$0, %r9d
	setp	%r9b
	orl	%r9d, %ebx
	cmpl	$0, %ebx
	je	.Lif_end.22
	movl	$3, %eax
	popq	%rbx
	movq	%rbp, %rsp
	popq	%rbp
	ret
.Lif_end.22:
	leaq	-48(%rbp), %r9
	leaq	8(%r9), %r9
	movsd	(%r9), %xmm0
	comisd	.Ldbl.44(%rip), %xmm0
	movl	$0, %ebx
	setne	%bl
	movl	$0, %r9d
	setp	%r9b
	orl	%r9d, %ebx
	cmpl	$0, %ebx
	je	.Lif_end.29
	movl	$4, %eax
	popq	%rbx
	movq	%rbp, %rsp
	popq	%rbp
	ret
.Lif_end.29:
	leaq	-48(%rbp), %r9
	leaq	16(%r9), %r9
	movsd	(%r9), %xmm0
	comisd	.Ldbl.45(%rip), %xmm0
	movl	$0, %ebx
	setne	%bl
	movl	$0, %r9d
	setp	%r9b
	orl	%r9d, %ebx
	cmpl	$0, %ebx
	je	.Lif_end.36
	movl	$5, %eax
	popq	%rbx
	movq	%rbp, %rsp
	popq	%rbp
	ret
.Lif_end.36:
	movl	$0, %eax
	popq	%rbx
	movq	%rbp, %rsp
	popq	%rbp
	ret

	.section .note.GNU-stack,"",@progbits
