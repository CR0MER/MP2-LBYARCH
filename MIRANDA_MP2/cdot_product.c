#include <stdio.h>
#include <stdlib.h>
#include <math.h>
#include <time.h>

#define RUNS 20

// X86-64 kernel
extern void asmdot_product(double* A, double* B, long long n, double* sdot);

// C kernel & answer key
void cdot_product(double* A, double* B, long long n, double* sdot) {
	double total = 0.0;
	for (long long i = 0; i < n; i++) {
		total += A[i] * B[i];
	}
	*sdot = total;
}

// fill arr with random doubles between lo and hi
void fill_random(double* arr, long long n, double lo, double hi) {
	for (long long i = 0; i < n; i++) {
		arr[i] = lo + (hi - lo) * ((double)rand() / RAND_MAX);
	}
}

int main() {
	// vector lengths 2^20, 2^24, 2^28 (2^30 does not fit in my laptop's memory)
	const int exps[] = { 20, 24, 28 };
	const int count = sizeof(exps) / sizeof(exps[0]);
	const long long max_n = 1LL << exps[count - 1];

	// allocate once at the biggest size, smaller tests just use the first n entries
	double* A = (double*)malloc(max_n * sizeof(double));
	double* B = (double*)malloc(max_n * sizeof(double));
	if (A == NULL || B == NULL) {
		printf("could not allocate %lld doubles per vector\n", max_n);
		return 1;
	}

	srand(2026);
	fill_random(A, max_n, -1.0, 1.0);
	fill_random(B, max_n, -1.0, 1.0);

	printf("%-6s | %-18s | %-18s | %-10s | %-10s | %s\n",
		"n", "C sdot", "x86-64 sdot", "C (ms)", "ASM (ms)", "check");

	for (int i = 0; i < count; i++) {
		long long n = 1LL << exps[i];
		double sdot_c, sdot_asm;

		clock_t start = clock();
		for (int r = 0; r < RUNS; r++) {
			cdot_product(A, B, n, &sdot_c);
		}
		double ms_c = (double)(clock() - start) * 1000.0 / CLOCKS_PER_SEC / RUNS;

		start = clock();
		for (int r = 0; r < RUNS; r++) {
			asmdot_product(A, B, n, &sdot_asm);
		}
		double ms_asm = (double)(clock() - start) * 1000.0 / CLOCKS_PER_SEC / RUNS;

		const char* check = (fabs(sdot_c - sdot_asm) < 1e-6) ? "OK" : "MISMATCH";
		printf("2^%-4d | %18.6f | %18.6f | %10.4f | %10.4f | %s\n",
			exps[i], sdot_c, sdot_asm, ms_c, ms_asm, check);
	}

	free(A);
	free(B);
	return 0;
}
