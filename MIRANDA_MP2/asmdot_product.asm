section .text
	bits 64
	default rel

	global asmdot_product

	; void asmdot_product(const double* A, const double* B, long long n, double* sdot)
	; Windows x64 calling convention:
	;   rcx = A, rdx = B, r8 = n, r9 = &sdot
	; Uses scalar SIMD registers (xmm) and scalar double-precision instructions.
	asmdot_product:
		xorpd xmm0, xmm0              ; sum = 0.0
		xor rax, rax                  ; i = 0

	.loop:
		cmp rax, r8                   ; while (i < n)
		jge .done
		movsd xmm1, [rcx + rax*8]     ; xmm1 = A[i]
		mulsd xmm1, [rdx + rax*8]     ; xmm1 = A[i] * B[i]
		addsd xmm0, xmm1              ; sum += A[i] * B[i]
		inc rax
		jmp .loop

	.done:
		movsd [r9], xmm0              ; *sdot = sum
		ret
