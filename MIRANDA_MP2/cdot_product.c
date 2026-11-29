#include <stdio.h>
#include <stdlib.h>
#include <math.h>
#include <windows.h>

#define NUM_RUNS 20

extern void asmdot_product(double* A, double* B, long long n, double* sdot);

void cdot_product(double* A, double* B, long long n, double* sdot) {
	double sum = 0.0;
	for (long long i = 0; i < n; i++) {
		sum += A[i] * B[i];
	}
	*sdot = sum;
}

double* generate_random_array(long long n) {
	double* arr = (double*)malloc(n * sizeof(double));
	if (arr == NULL) {
		return NULL;
	}
	for (long long i = 0; i < n; i++) {
		arr[i] = (double)rand() / RAND_MAX;
	}
	return arr;
}

// current time in milliseconds
double now_ms() {
	LARGE_INTEGER freq, count;
	QueryPerformanceFrequency(&freq);
	QueryPerformanceCounter(&count);
	return (double)count.QuadPart * 1000.0 / (double)freq.QuadPart;
}

int main() {
	srand(1);

	// n = 2^20, 2^24, 2^28 (my laptop can't handle 2^30)
	int vec_size_exp[] = { 20, 24, 28 };

	for (int i = 0; i < 3; i++) {
		long long n = 1LL << vec_size_exp[i];

		double* A = generate_random_array(n);
		double* B = generate_random_array(n);
		if (A == NULL || B == NULL) {
			printf("memory allocation failed for n = %lld\n", n);
			return 1;
		}

		double sdot_c = 0.0, sdot_asm = 0.0;
		double total_c = 0.0, total_asm = 0.0;
		double start;

		for (int j = 0; j < NUM_RUNS; j++) {
			start = now_ms();
			cdot_product(A, B, n, &sdot_c);
			total_c += now_ms() - start;

			start = now_ms();
			asmdot_product(A, B, n, &sdot_asm);
			total_asm += now_ms() - start;

			// the C result is the answer key
			if (fabs(sdot_c - sdot_asm) > 1e-6) {
				printf("c and asm results do not match for n = %lld\n", n);
				return 1;
			}
		}

		printf("n = 2^%d (%lld)\n", vec_size_exp[i], n);
		printf("C      sdot = %.6f\n", sdot_c);
		printf("x86-64 sdot = %.6f\n", sdot_asm);
		printf("Correctness check: PASS\n");
		printf("C      avg time: %.4f ms\n", total_c / NUM_RUNS);
		printf("x86-64 avg time: %.4f ms\n\n", total_asm / NUM_RUNS);

		free(A);
		free(B);
	}

	return 0;
}
