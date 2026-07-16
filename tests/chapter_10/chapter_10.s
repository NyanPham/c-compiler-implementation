	.global inc
	.data
	.align 4
inc:
	.long 3

	.bss
	.align 4
foo:
	.zero 4

	.global main
main:
	pushq	%rbp
	movq	%rsp, %rbp
	subq	$8, %rsp
	pushq	%rbx
	movl	$0, %ebx
.Lfor_start.2:
	cmpl	$10, %ebx
	movl	$0, %eax
	setl	%al
	cmpl	$0, %eax
	je	.Lbreak.for.1
	movl	inc(%rip), %r10d
	addl	%r10d, foo(%rip)
	cmpl	$10, foo(%rip)
	movl	$0, %eax
	setg	%al
	cmpl	$0, %eax
	je	.Lif_end.3
	jmp	.Lbreak.for.1
.Lif_end.3:
	cmpl	$5, foo(%rip)
	movl	$0, %eax
	sete	%al
	cmpl	$0, %eax
	je	.Lif_end.5
	jmp	.Lcontinue.for.1
.Lif_end.5:
.Lcontinue.for.1:
	addl	$1, %ebx
	jmp	.Lfor_start.2
.Lbreak.for.1:
	movl	foo(%rip), %eax
	popq	%rbx
	movq	%rbp, %rsp
	popq	%rbp
	ret

	.section .note.GNU-stack,"",@progbits
