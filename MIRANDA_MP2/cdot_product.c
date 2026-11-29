#include <stdio.h>
#include <stdlib.h>
#include <math.h>
#include <windows.h>

#define RUNS 20

typedef void (*kernel_t)(double* A, double* B, long long n, double* sdot);

// x86-64 kernel, see asmdot_product.asm
extern void asmdot_product(double* A, double* B, long long n, double* sdot);

// C kernel, also serves as the answer key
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

// runs a kernel RUNS times, returns the average time (ms) of the kernel call only
// the result of the last run is stored in *sdot
double time_kernel(kernel_t kernel, double* A, double* B, long long n, double* sdot) {
	LARGE_INTEGER freq, t_start, t_end;
	double sum_ms = 0.0;

	QueryPerformanceFrequency(&freq);
	for (int r = 0; r < RUNS; r++) {
		QueryPerformanceCounter(&t_start);
		kernel(A, B, n, sdot);
		QueryPerformanceCounter(&t_end);
		sum_ms += (double)(t_end.QuadPart - t_start.QuadPart) * 1000.0 / freq.QuadPart;
	}
	return sum_ms / RUNS;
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

		double ms_c = time_kernel(cdot_product, A, B, n, &sdot_c);
		double ms_asm = time_kernel(asmdot_product, A, B, n, &sdot_asm);

		const char* check = (fabs(sdot_c - sdot_asm) < 1e-6) ? "OK" : "MISMATCH";
		printf("2^%-4d | %18.6f | %18.6f | %10.4f | %10.4f | %s\n",
			exps[i], sdot_c, sdot_asm, ms_c, ms_asm, check);
	}

	free(A);
	free(B);
	return 0;
}
