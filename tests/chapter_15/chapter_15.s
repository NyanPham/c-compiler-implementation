	.section .rodata
	.align 8
.Ldbl.114:
	.quad 4

	.section .rodata
	.align 8
.Ldbl.113:
	.quad 3

	.section .rodata
	.align 8
.Ldbl.112:
	.quad 2

	.section .rodata
	.align 8
.Ldbl.111:
	.quad 1

	.section .rodata
	.align 8
.Ldbl.110:
	.quad 0

	.global k
	.bss
	.align 4
k:
	.zero 4

	.bss
	.align 4
count.0:
	.zero 4

	.global j
	.data
	.align 4
j:
	.long 1

	.global i
	.data
	.align 4
i:
	.long 2

	.global get_call_count
get_call_count:
	pushq	%rbp
	movq	%rsp, %rbp
	subq	$0, %rsp
	addl	$1, count.0(%rip)
	movl	count.0(%rip), %eax
	movq	%rbp, %rsp
	popq	%rbp
	ret

	.global main
main:
	pushq	%rbp
	movq	%rsp, %rbp
	subq	$88, %rsp
	pushq	%rbx
	movl	$1, -48(%rbp)
	movl	$2, -44(%rbp)
	movl	$3, -40(%rbp)
	movl	$4, -36(%rbp)
	movl	$5, -32(%rbp)
	movl	$6, -28(%rbp)
	movl	$7, -24(%rbp)
	movl	$8, -20(%rbp)
	movl	$9, -16(%rbp)
	movl	$10, -12(%rbp)
	movl	$11, -8(%rbp)
	movl	$12, -4(%rbp)
	leaq	-48(%rbp), %r8
	movslq 	i(%rip), %r9
	imulq	$16, %r9
	leaq	(%r8, %r9, 1), %r8
	movslq 	j(%rip), %r9
	leaq	(%r8, %r9, 8), %r8
	movslq 	k(%rip), %r9
	leaq	(%r8, %r9, 4), %r9
	movl	(%r9), %ecx
	movl	%ecx, %ebx
	addl	$1, %ebx
	movl	%ebx, (%r9)
	cmpl	$11, %ecx
	movl	$0, %eax
	setne	%al
	cmpl	$0, %eax
	je	.Lif_end.5
	movl	$1, %eax
	popq	%rbx
	movq	%rbp, %rsp
	popq	%rbp
	ret
.Lif_end.5:
	leaq	-48(%rbp), %r8
	movslq 	i(%rip), %r9
	imulq	$16, %r9
	leaq	(%r8, %r9, 1), %r8
	movslq 	j(%rip), %r9
	leaq	(%r8, %r9, 8), %r8
	movslq 	k(%rip), %r9
	leaq	(%r8, %r9, 4), %r9
	movl	(%r9), %eax
	cmpl	$12, %eax
	movl	$0, %eax
	setne	%al
	cmpl	$0, %eax
	je	.Lif_end.16
	movl	$2, %eax
	popq	%rbx
	movq	%rbp, %rsp
	popq	%rbp
	ret
.Lif_end.16:
	leaq	-48(%rbp), %r8
	subl	$1, i(%rip)
	movslq 	i(%rip), %r9
	imulq	$16, %r9
	leaq	(%r8, %r9, 1), %r8
	movl	j(%rip), %eax
	subl	$1, j(%rip)
	movslq 	%eax, %r9
	leaq	(%r8, %r9, 8), %r8
	addl	$1, k(%rip)
	movslq 	k(%rip), %r9
	leaq	(%r8, %r9, 4), %r9
	movl	(%r9), %ebx
	addl	$1, %ebx
	movl	%ebx, (%r9)
	cmpl	$9, %ebx
	movl	$0, %eax
	setne	%al
	cmpl	$0, %eax
	je	.Lif_end.26
	movl	$3, %eax
	popq	%rbx
	movq	%rbp, %rsp
	popq	%rbp
	ret
.Lif_end.26:
	leaq	-48(%rbp), %r9
	leaq	16(%r9), %r9
	leaq	16(%r9), %r9
	leaq	4(%r9), %rdx
	leaq	-48(%rbp), %r9
	leaq	48(%r9), %r9
	leaq	16(%r9), %r9
	leaq	4(%r9), %r9
	movl	(%r9), %ecx
	movq	%rdx, %r9
	movl	(%r9), %ebx
	andl	%ecx, %ebx
	movq	%rdx, %r9
	movl	%ebx, (%r9)
	leaq	-48(%rbp), %r9
	leaq	16(%r9), %r9
	leaq	24(%r9), %r9
	leaq	4(%r9), %rdx
	leaq	-48(%rbp), %r9
	leaq	16(%r9), %r9
	leaq	16(%r9), %r9
	leaq	4(%r9), %r9
	movl	(%r9), %ecx
	movq	%rdx, %r9
	movl	(%r9), %ebx
	orl	%ecx, %ebx
	movq	%rdx, %r9
	movl	%ebx, (%r9)
	leaq	-48(%rbp), %r9
	leaq	32(%r9), %r9
	leaq	8(%r9), %r9
	leaq	12(%r9), %rdx
	leaq	-48(%rbp), %r9
	leaq	16(%r9), %r9
	leaq	16(%r9), %r9
	leaq	4(%r9), %r9
	movl	(%r9), %ecx
	movq	%rdx, %r9
	movl	(%r9), %ebx
	xorl	%ecx, %ebx
	movq	%rdx, %r9
	movl	%ebx, (%r9)
	leaq	-48(%rbp), %r9
	leaq	32(%r9), %r9
	leaq	8(%r9), %r9
	leaq	12(%r9), %r9
	movl	(%r9), %ebx
	sarl	$3, %ebx
	movl	%ebx, (%r9)
	movsd	.Ldbl.110(%rip), %xmm14
	movsd	%xmm14, -88(%rbp)
	movsd	.Ldbl.111(%rip), %xmm14
	movsd	%xmm14, -80(%rbp)
	movsd	.Ldbl.112(%rip), %xmm14
	movsd	%xmm14, -72(%rbp)
	movsd	.Ldbl.113(%rip), %xmm14
	movsd	%xmm14, -64(%rbp)
	movsd	.Ldbl.114(%rip), %xmm14
	movsd	%xmm14, -56(%rbp)
	leaq	-88(%rbp), %rcx
	movq	%rcx, %r9
	movsd	(%r9), %xmm0
	comisd	.Ldbl.111(%rip), %xmm0
	movl	$0, %ebx
	setne	%bl
	movl	$0, %r9d
	setp	%r9b
	orl	%r9d, %ebx
	cmpl	$0, %ebx
	je	.Lif_end.94
	movl	$2, %eax
	popq	%rbx
	movq	%rbp, %rsp
	popq	%rbp
	ret
.Lif_end.94:
	leaq	-88(%rbp), %r9
	leaq	8(%r9), %rax
	cmpq	%rax, %rcx
	movl	$0, %eax
	setne	%al
	cmpl	$0, %eax
	je	.Lif_end.97
	movl	$3, %eax
	popq	%rbx
	movq	%rbp, %rsp
	popq	%rbp
	ret
.Lif_end.97:
	leaq	-88(%rbp), %r9
	leaq	8(%r9), %r9
	leaq	8(%r9), %r9
	movsd	(%r9), %xmm0
	addsd	.Ldbl.113(%rip), %xmm0
	movsd	%xmm0, (%r9)
	movl	$0, %eax
	popq	%rbx
	movq	%rbp, %rsp
	popq	%rbp
	ret

	.section .note.GNU-stack,"",@progbits
