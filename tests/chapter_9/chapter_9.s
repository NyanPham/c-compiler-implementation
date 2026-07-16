	.global foo
foo:
	pushq	%rbp
	movq	%rsp, %rbp
	subq	$8, %rsp
	pushq	%r12
	movl	%edi, %r9d
	movl	16(%rbp), %r12d
	movl	24(%rbp), %edi
	call	putchar@PLT
	addl	%r12d, %r9d
	movl	%r9d, %eax
	popq	%r12
	movq	%rbp, %rsp
	popq	%rbp
	ret

	.global main
main:
	pushq	%rbp
	movq	%rsp, %rbp
	subq	$0, %rsp
	movl	$1, %edi
	movl	$2, %esi
	movl	$3, %edx
	movl	$4, %ecx
	movl	$5, %r8d
	movl	$6, %r9d
	pushq	$65
	pushq	$7
	call	foo
	addq	$16, %rsp
	movq	%rbp, %rsp
	popq	%rbp
	ret

	.section .note.GNU-stack,"",@progbits
