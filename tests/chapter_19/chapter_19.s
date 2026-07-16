	.section .rodata
	.align 16
.Lstring.15:
	.asciz "This\040will\040never\040be\040printed\056\012"

	.global compute
compute:
	pushq	%rbp
	movq	%rsp, %rbp
	subq	$0, %rsp
	movl	$5, %eax
	addl	%edi, %eax
	imull	$2, %eax
	movq	%rbp, %rsp
	popq	%rbp
	ret

	.global main
main:
	pushq	%rbp
	movq	%rsp, %rbp
	subq	$0, %rsp
	movl	$10, %edi
	call	compute
	movq	%rbp, %rsp
	popq	%rbp
	ret

	.section .note.GNU-stack,"",@progbits
