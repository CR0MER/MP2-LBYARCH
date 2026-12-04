# MP2 LBYARCH

x86-to-C Interface Programming Project 

**Group members:**
1. Bien Aouien C. Miranda 

Just me for now, maybe forever 

## Description

This project computes the dot product of two vectors of double-precision floats,

```
sdot = A[0]*B[0] + A[1]*B[1] + ... + A[n-1]*B[n-1]
```

with two kernels:

- `cdot_product` in **C** (`cdot_product.c`). This is the "answer key".
- `asmdot_product` in **x86-64 assembly** (`asmdot_product.asm`, NASM). It uses scalar SIMD registers (`xmm0`, `xmm1`) and scalar SIMD floating-point instructions (`movsd`, `mulsd`, `addsd`).

The C `main` program:

1. Allocates vectors A and B and fills them with random doubles in [-1, 1] (fixed seed, so runs are repeatable).
2. Runs each kernel **20 times** for each vector size, timing **only the kernel call** with `QueryPerformanceCounter`.
3. Prints `sdot` and the time of every run for both kernels, and checks that the x86-64 result matches the C result.

Vector sizes tested: n = 2^20, 2^24 and **2^28**. 2^30 was not used because two vectors of 2^30 doubles need 16 GB of memory, which my laptop (15.9 GB RAM) cannot support, so it was reduced to 2^28 as allowed by the specs.

The assembly function follows the Windows x64 calling convention: `rcx` = A, `rdx` = B, `r8` = n, `r9` = address of `sdot`.

## How to run

1. Download the repo as a zip file and extract it
3. Get [NASM](https://www.nasm.us/) and place `nasm.exe` at `C:\NASM\nasm.exe`. The project builds the `.asm` file with that path.
4. Open `MIRANDA_MP2.slnx` in Visual Studio.
5. Select the **x64** platform (Debug or Release) and hit run.

Note: the program allocates about 4 GB of memory (two vectors of 2^28 doubles), so close other heavy programs before running it.

## Comparative execution time and analysis

Average kernel execution time over 20 runs, in milliseconds (lower is better):

**Debug mode**

| n | C (ms) | x86-64 (ms) | Speed Difference (x86-64) |
|---|---:|---:|---:|
| 2^20 | 6.5665 | 1.6466 | 3.99x |
| 2^24 | 108.2822 | 30.1025 | 3.60x |
| 2^28 | 1591.8011 | 410.9188 | 3.87x |

**Release mode**

| n | C (ms) | x86-64 (ms) | Speed Difference (x86-64) |
|---|---:|---:|---:|
| 2^20 | 1.7434 | 1.7047 | 1.02x |
| 2^24 | 27.8315 | 28.2270 | 0.99x |
| 2^28 | 437.7702 | 430.9921 | 1.02x |

The x86-64 result matched the C result in all 20 runs at every size, in both modes (`PASS`).

### Analysis

**Debug.** The assembly kernel wins clearly here, finishing in roughly a quarter of the C kernel's time at every size (2^20: 1.65 ms vs 6.57 ms, 2^24: 30.10 ms vs 108.28 ms, 2^28: 410.92 ms vs 1591.80 ms). The reason is that a Debug build turns compiler optimization off. The C loop therefore stores `total` and `i` in memory on the stack and has to load and store them again on each pass through the loop. The assembly version avoids this because the running sum stays in `xmm0` and the counter stays in `rax` for the whole loop.

**Release.** Once optimization is on, the C kernel catches up and the two versions are practically identical (1.74 ms vs 1.70 ms, 27.83 ms vs 28.23 ms, 437.77 ms vs 430.99 ms). The optimizer keeps the sum and counter in registers and emits the same kind of scalar `movsd`/`mulsd`/`addsd` loop that was written by hand in the assembly file, so the assembly no longer has an edge. Compared with Debug, the C kernel got about 3.6 to 3.9 times faster, while the assembly barely changed since the compiler never modifies it. The gaps that remain (about 1 to 2%) are small enough to be measurement noise.

**Effect of vector size.** Execution time rises in proportion to n. Going from one size to the next multiplies n by 16, and the time grows by about 16 as well (Release C: 1.74 ms to 27.83 ms is 16.0x, and 27.83 ms to 437.77 ms is 15.7x). This is expected, since the kernel does a fixed amount of work per element and so runs in O(n) time.

**Run-to-run variation.** The first run of each size is usually slower (cold caches and first access to the memory pages). In the Debug 2^28 test, runs 17 to 19 were much faster than the rest for both kernels (for example C dropped from about 1670 ms to about 1015 ms), which was probably caused by other activity on the machine. This is why the Debug 2^28 average (1591.80 ms) is lower than most individual runs.

## Screenshots

Each screenshot shows the output of both the C version and the x86-64 version side by side, together with the correctness check. The `check` column compares the x86-64 `sdot` against the C `sdot` for every run, and the line under each table reports the average times and `PASS`.

### Debug mode

n = 2^20:

![Debug, n = 2^20](screenshots/debug_2e20.png)

n = 2^24 and n = 2^28:

![Debug, n = 2^24 and 2^28](screenshots/debug_2e24_2e28.png)

### Release mode

n = 2^20:

![Release, n = 2^20](screenshots/release_2e20.png)

n = 2^24 and n = 2^28:

![Release, n = 2^24 and 2^28](screenshots/release_2e24_2e28.png)

## Video

https://youtu.be/X4pQUOVGz08
