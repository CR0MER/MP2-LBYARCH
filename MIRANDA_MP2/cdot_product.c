#include <stdio.h>
#include <stdlib.h>
#include <math.h>
#include <windows.h>

/* x86-64 kernel (asmdot_product.asm) */
extern void asmdot_product(const double* A, const double* B, long long n, double* sdot);

/* C kernel: sdot = sum of A[i] * B[i] for i = 0..n-1 */
void cdot_product(const double* A, const double* B, long long n, double* sdot) {
	double sum = 0.0;
	for (long long i = 0; i < n; i++)
		sum += A[i] * B[i];
	*sdot = sum;
}

#define NUM_RUNS  20
#define NUM_SIZES 3

/* Vector sizes n = 2^20, 2^24 and 2^28.
 * 2^30 needs 16 GB for A and B (8 GB each), which this machine can't support,
 * so the largest size is reduced to 2^28 (2 GB per vector). */
static const int SIZE_EXPONENTS[NUM_SIZES] = { 20, 24, 28 };

/* xorshift64 random generator: fast, and seeded so runs are repeatable. */
static unsigned long long rng_state;

static double next_random(void) {
	rng_state ^= rng_state << 13;
	rng_state ^= rng_state >> 7;
	rng_state ^= rng_state << 17;
	return (double)(rng_state >> 11) / 9007199254740992.0;  /* [0, 1) */
}

/* C result is the answer key; the x86-64 result must match it. */
static int is_correct(double c_result, double asm_result) {
	double diff = fabs(c_result - asm_result);
	double scale = fmax(fabs(c_result), fabs(asm_result));
	return diff <= 1e-9 * (scale > 1.0 ? scale : 1.0);
}

static double elapsed_ms(LARGE_INTEGER start, LARGE_INTEGER end, LARGE_INTEGER freq) {
	return (double)(end.QuadPart - start.QuadPart) * 1000.0 / (double)freq.QuadPart;
}

int main() {
	LARGE_INTEGER freq, t0, t1;
	QueryPerformanceFrequency(&freq);

	long long max_n = 1LL << SIZE_EXPONENTS[NUM_SIZES - 1];

	/* Allocate once at the largest size; smaller tests use the first n elements. */
	double* A = (double*)malloc((size_t)max_n * sizeof(double));
	double* B = (double*)malloc((size_t)max_n * sizeof(double));
	if (A == NULL || B == NULL) {
		printf("Memory allocation failed for n = 2^%d\n", SIZE_EXPONENTS[NUM_SIZES - 1]);
		free(A);
		free(B);
		return 1;
	}

	/* Different random values for A and B. */
	rng_state = 88172645463325252ULL;
	for (long long i = 0; i < max_n; i++) A[i] = next_random();
	for (long long i = 0; i < max_n; i++) B[i] = next_random();

#ifdef _DEBUG
	printf("Build mode: Debug\n");
#else
	printf("Build mode: Release\n");
#endif
	printf("Runs per kernel: %d\n\n", NUM_RUNS);

	double avg_c[NUM_SIZES], avg_asm[NUM_SIZES];
	int all_pass = 1;

	for (int s = 0; s < NUM_SIZES; s++) {
		long long n = 1LL << SIZE_EXPONENTS[s];
		double total_c = 0.0, total_asm = 0.0;
		double c_sdot = 0.0, asm_sdot = 0.0;
		int pass = 1;

		for (int r = 0; r < NUM_RUNS; r++) {
			/* Time the C kernel only. */
			QueryPerformanceCounter(&t0);
			cdot_product(A, B, n, &c_sdot);
			QueryPerformanceCounter(&t1);
			total_c += elapsed_ms(t0, t1, freq);

			/* Time the x86-64 kernel only. */
			QueryPerformanceCounter(&t0);
			asmdot_product(A, B, n, &asm_sdot);
			QueryPerformanceCounter(&t1);
			total_asm += elapsed_ms(t0, t1, freq);

			if (!is_correct(c_sdot, asm_sdot)) pass = 0;
		}

		avg_c[s] = total_c / NUM_RUNS;
		avg_asm[s] = total_asm / NUM_RUNS;
		if (!pass) all_pass = 0;

		printf("n = 2^%d (%lld)\n", SIZE_EXPONENTS[s], n);
		printf("  C      sdot = %.6f\n", c_sdot);
		printf("  x86-64 sdot = %.6f\n", asm_sdot);
		printf("  Correctness check (all %d runs): %s\n\n", NUM_RUNS, pass ? "PASS" : "FAIL");
	}

	printf("Average execution time over %d runs (ms)\n", NUM_RUNS);
	printf("%-8s %14s %14s\n", "n", "C", "x86-64");
	for (int s = 0; s < NUM_SIZES; s++)
		printf("2^%-6d %14.4f %14.4f\n", SIZE_EXPONENTS[s], avg_c[s], avg_asm[s]);
	printf("\nOverall correctness: %s\n", all_pass ? "PASS" : "FAIL");

	free(A);
	free(B);
	return 0;
}
