	.global main
main:
	pushq	%rbp
	movq	%rsp, %rbp
	subq	$8, %rsp
	pushq	%rbx
	movl	$0, %ecx
	movl	$0, %ebx
	movl	$0, %eax
.Lfor_start.10:
	cmpl	$10, %eax
	movl	$0, %edx
	setl	%dl
	cmpl	$0, %edx
	je	.Lbreak.for.3
	movl	$0, %r11d
	cmpl	%eax, %r11d
	movl	$0, %edx
	sete	%dl
	cmpl	$0, %edx
	jne	.Lcase.5
	movl	$1, %r11d
	cmpl	%eax, %r11d
	movl	$0, %edx
	sete	%dl
	cmpl	$0, %edx
	jne	.Lcase.6
	movl	$2, %r11d
	cmpl	%eax, %r11d
	movl	$0, %edx
	sete	%dl
	cmpl	$0, %edx
	jne	.Lcase.7
	movl	$3, %r11d
	cmpl	%eax, %r11d
	movl	$0, %edx
	sete	%dl
	cmpl	$0, %edx
	jne	.Lcase.8
	jmp	.Ldefault.9
.Lcase.5:
	movl	$2, %ecx
	jmp	.Lbreak.switch.4
.Lcase.6:
	imull	$3, %ecx
	jmp	.Lbreak.switch.4
.Lcase.7:
	imull	$4, %ecx
	jmp	.Lbreak.switch.4
.Lcase.8:
	jmp	.Lcontinue.for.3
.Ldefault.9:
	addl	$1, %ecx
.Lbreak.switch.4:
	addl	$1, %ebx
.Lcontinue.for.3:
	addl	$1, %eax
	jmp	.Lfor_start.10
.Lbreak.for.3:
	cmpl	$10, %ebx
	movl	$0, %eax
	sete	%al
	cmpl	$0, %eax
	je	.Land_false.20
	cmpl	$31, %ecx
	movl	$0, %eax
	sete	%al
	cmpl	$0, %eax
	je	.Land_false.20
	movl	$1, %eax
	jmp	.Land_end.21
.Land_false.20:
	movl	$0, %eax
.Land_end.21:
	popq	%rbx
	movq	%rbp, %rsp
	popq	%rbp
	ret

	.section .note.GNU-stack,"",@progbits
