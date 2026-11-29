#include <stdio.h>
#include <stdlib.h>
#include <math.h>

/* x86-64 kernel (asmdot_product.asm) */
extern void asmdot_product(const double* A, const double* B, long long n, double* sdot);

/* C kernel: sdot = sum of A[i] * B[i] for i = 0..n-1 */
void cdot_product(const double* A, const double* B, long long n, double* sdot) {
	double sum = 0.0;
	for (long long i = 0; i < n; i++)
		sum += A[i] * B[i];
	*sdot = sum;
}

/* C result is the answer key; the x86-64 result must match it. */
static int is_correct(double c_result, double asm_result) {
	double diff = fabs(c_result - asm_result);
	double scale = fmax(fabs(c_result), fabs(asm_result));
	return diff <= 1e-9 * (scale > 1.0 ? scale : 1.0);
}

int main() {
	double A[] = { 1.0, 2.0, 3.0, 4.0, 5.0 };
	double B[] = { 5.0, 4.0, 3.0, 2.0, 1.0 };
	long long n = 5;
	double c_sdot = 0.0, asm_sdot = 0.0;

	cdot_product(A, B, n, &c_sdot);
	asmdot_product(A, B, n, &asm_sdot);

	printf("C      sdot = %.6f\n", c_sdot);
	printf("x86-64 sdot = %.6f\n", asm_sdot);
	printf("Correctness check: %s\n", is_correct(c_sdot, asm_sdot) ? "PASS" : "FAIL");
	return 0;
}
