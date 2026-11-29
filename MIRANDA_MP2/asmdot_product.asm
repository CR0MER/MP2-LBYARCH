section .text
	bits 64
	default rel

	global asmdot_product

	asmdot_product:
		xorpd xmm0, xmm0              ; sum = 0.0
		xor rax, rax                  ; i = 0

	.loop:							  ; while (i < n)
		cmp rax, r8                   
		jge .done
		movsd xmm1, [rcx + rax*8]     ; xmm1 = A[i]
		mulsd xmm1, [rdx + rax*8]     ; xmm1 = A[i] * B[i]
		addsd xmm0, xmm1              ; sum += A[i] * B[i]
		inc rax
		jmp .loop

	.done:
		movsd [r9], xmm0              


		xor rax, rax
		ret
