	.global i
	.bss
	.align 4
i:
	.zero 4

	.global print_A
print_A:
	pushq	%rbp
	movq	%rsp, %rbp
	subq	$0, %rsp
	movl	$65, %edi
	call	putchar@PLT
	leaq	i(%rip), %rax
	movq	%rbp, %rsp
	popq	%rbp
	ret

	.global main
main:
	pushq	%rbp
	movq	%rsp, %rbp
	subq	$8, %rsp
	pushq	%rbx
	call	print_A
	movq	%rax, %r9
	movl	(%r9), %ebx
	addl	$5, %ebx
	movq	%rax, %r9
	movl	%ebx, (%r9)
	cmpl	$5, i(%rip)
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
	movl	$0, %eax
	popq	%rbx
	movq	%rbp, %rsp
	popq	%rbp
	ret

	.section .note.GNU-stack,"",@progbits
