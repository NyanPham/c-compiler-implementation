	.bss
	.align 8
global_var:
	.zero 8

	.data
	.align 8
shiftcount.3:
	.quad 5

	.global switch_on_uint
switch_on_uint:
	pushq	%rbp
	movq	%rsp, %rbp
	subq	$0, %rsp
	movl	$5, %r11d
	cmpl	%edi, %r11d
	movl	$0, %eax
	sete	%al
	cmpl	$0, %eax
	jne	.Lcase.5
	movl	$10, %r11d
	cmpl	%edi, %r11d
	movl	$0, %eax
	sete	%al
	cmpl	$0, %eax
	jne	.Lcase.7
	movl	$4294967286, %r11d
	cmpl	%edi, %r11d
	movl	$0, %eax
	sete	%al
	cmpl	$0, %eax
	jne	.Lcase.6
	jmp	.Ldefault.8
.Lcase.5:
	movl	$0, %eax
	movq	%rbp, %rsp
	popq	%rbp
	ret
.Lcase.6:
	movl	$1, %eax
	movq	%rbp, %rsp
	popq	%rbp
	ret
.Lcase.7:
	movl	$2, %eax
	movq	%rbp, %rsp
	popq	%rbp
	ret
.Ldefault.8:
	movl	$3, %eax
	movq	%rbp, %rsp
	popq	%rbp
	ret

	.global main
main:
	pushq	%rbp
	movq	%rsp, %rbp
	subq	$0, %rsp
	movl	$1, %r9d
	movb	shiftcount.3(%rip), %cl
	sarl	%cl, %r9d
	movl	$5, %edi
	call	switch_on_uint
	cmpl	$0, %eax
	movl	$0, %eax
	setne	%al
	cmpl	$0, %eax
	je	.Lif_end.12
	imull	$12, %r9d
	movl	%r9d, %eax
	movq	%rbp, %rsp
	popq	%rbp
	ret
.Lif_end.12:
	movl	$4294967286, %edi
	call	switch_on_uint
	cmpl	$1, %eax
	movl	$0, %eax
	setne	%al
	cmpl	$0, %eax
	je	.Lif_end.17
	movslq 	%r9d, %rax
	addq	$2, %rax
	movq	%rbp, %rsp
	popq	%rbp
	ret
.Lif_end.17:
	movl	$10, %edi
	call	switch_on_uint
	cmpl	$2, %eax
	movl	$0, %eax
	setne	%al
	cmpl	$0, %eax
	je	.Lif_end.24
	movslq 	%r9d, %rax
	subq	$3, %rax
	movq	%rbp, %rsp
	popq	%rbp
	ret
.Lif_end.24:
	movl	global_var(%rip), %eax
	movq	%rbp, %rsp
	popq	%rbp
	ret

	.section .note.GNU-stack,"",@progbits
