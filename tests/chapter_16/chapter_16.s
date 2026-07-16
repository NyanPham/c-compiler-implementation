	.global static_array
	.data
	.align 1
static_array:
	.byte 97
	.byte 98
	.byte 99
	.byte 100
	.ascii "efgh"
	.asciz "ijk"

	.section .rodata
	.align 1
.Lstring.23:
	.asciz "abcdefghijk"

	.global main
main:
	pushq	%rbp
	movq	%rsp, %rbp
	subq	$16, %rsp
	movb	$108, -6(%rbp)
	movb	$109, -5(%rbp)
	movb	$110, -4(%rbp)
	movb	$111, -3(%rbp)
	movb	$112, -2(%rbp)
	movb	$0, -1(%rbp)
	movl	$0, %ecx
.Lfor_start.13:
	cmpl	$3, %ecx
	movl	$0, %eax
	setl	%al
	cmpl	$0, %eax
	je	.Lbreak.for.6
	movl	$0, %edx
.Lfor_start.14:
	cmpl	$4, %edx
	movl	$0, %eax
	setl	%al
	cmpl	$0, %eax
	je	.Lbreak.for.7
	leaq	static_array(%rip), %r8
	movslq 	%ecx, %r9
	leaq	(%r8, %r9, 4), %r8
	movslq 	%edx, %r9
	leaq	(%r8, %r9, 1), %r9
	movb	(%r9), %al
	movsbl 	%al, %edi
	leaq	.Lstring.23(%rip), %r8
	movl	%ecx, %eax
	imull	$4, %eax
	addl	%edx, %eax
	movslq 	%eax, %r9
	leaq	(%r8, %r9, 1), %r9
	movb	(%r9), %al
	movsbl 	%al, %eax
	cmpl	%eax, %edi
	movl	$0, %eax
	setne	%al
	cmpl	$0, %eax
	je	.Lif_end.15
	movl	$1, %eax
	movq	%rbp, %rsp
	popq	%rbp
	ret
.Lif_end.15:
	addl	$1, %edx
	jmp	.Lfor_start.14
.Lbreak.for.7:
	addl	$1, %ecx
	jmp	.Lfor_start.13
.Lbreak.for.6:
	movl	$4, %eax
	movq	%rbp, %rsp
	popq	%rbp
	ret

	.section .note.GNU-stack,"",@progbits
