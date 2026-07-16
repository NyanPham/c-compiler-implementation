	.global glob
	.data
	.align 4
glob:
	.long 5

	.global flag
	.bss
	.align 4
flag:
	.zero 4

	.global target
target:
	pushq	%rbp
	movq	%rsp, %rbp
	subq	$0, %rsp
	cmpl	$0, flag(%rip)
	je	.Lif_else.27
	movl	%edi, %esi
	movl	%edi, %edx
	movl	%edi, %ecx
	movl	%edi, %r8d
	movl	%edi, %r9d
	movl	%edi, %eax
	jmp	.Lif_end.28
.Lif_else.27:
	movl	glob(%rip), %edi
	imull	$2, %edi
	movl	%edi, %esi
	movl	%edi, %edx
	movl	%edi, %ecx
	movl	%edi, %r8d
	movl	%edi, %r9d
	movl	%edi, %eax
.Lif_end.28:
	subq	$8, %rsp
	pushq	%rax
	movl	%edi, %eax
	pushq	%rax
	movl	%edi, %eax
	pushq	%rax
	movl	%edi, %eax
	pushq	%rax
	movl	%edi, %eax
	pushq	%rax
	movl	%edi, %eax
	pushq	%rax
	movl	%edi, %eax
	pushq	%rax
	call	validate@PLT
	addq	$64, %rsp
	movq	%rbp, %rsp
	popq	%rbp
	ret

	.section .note.GNU-stack,"",@progbits
