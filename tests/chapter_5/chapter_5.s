	.global main
main:
	pushq	%rbp
	movq	%rsp, %rbp
	subq	$0, %rsp
	movl	$12, %eax
	movq	%rbp, %rsp
	popq	%rbp
	ret

	.section .note.GNU-stack,"",@progbits
