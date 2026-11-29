#include <stdio.h>
#include <stdlib.h>
#include <math.h>
#include <windows.h>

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

// current time in milliseconds
double now_ms() {
	LARGE_INTEGER freq, count;
	QueryPerformanceFrequency(&freq);
	QueryPerformanceCounter(&count);
	return (double)count.QuadPart * 1000.0 / (double)freq.QuadPart;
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

	for (int i = 0; i < count; i++) {
		long long n = 1LL << exps[i];

		double sdot_c[RUNS], sdot_asm[RUNS];
		double ms_c[RUNS], ms_asm[RUNS];
		double total_c = 0.0, total_asm = 0.0;
		int all_ok = 1;

		// time the kernels only, results are printed after
		for (int r = 0; r < RUNS; r++) {
			double start = now_ms();
			cdot_product(A, B, n, &sdot_c[r]);
			ms_c[r] = now_ms() - start;

			start = now_ms();
			asmdot_product(A, B, n, &sdot_asm[r]);
			ms_asm[r] = now_ms() - start;

			total_c += ms_c[r];
			total_asm += ms_asm[r];
		}

		printf("n = 2^%d (%lld)\n", exps[i], n);
		printf("%-4s | %-18s | %-10s | %-18s | %-10s | %s\n",
			"Run", "C sdot", "C (ms)", "x86-64 sdot", "ASM (ms)", "check");
		for (int r = 0; r < RUNS; r++) {
			int ok = fabs(sdot_c[r] - sdot_asm[r]) < 1e-6;
			if (!ok) all_ok = 0;
			printf("%-4d | %18.6f | %10.4f | %18.6f | %10.4f | %s\n",
				r + 1, sdot_c[r], ms_c[r], sdot_asm[r], ms_asm[r], ok ? "OK" : "MISMATCH");
		}
		printf("Average: C = %.4f ms, x86-64 = %.4f ms  (correctness: %s)\n\n",
			total_c / RUNS, total_asm / RUNS, all_ok ? "PASS" : "FAIL");
	}

	free(A);
	free(B);
	return 0;
}
