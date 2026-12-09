# Program 2: Matrix Multiplication (OpenMP)

**File:** `matrix_multiply_omp.cpp`

> 📖 For the deep, line-by-line explanation (worked example, data scoping, why only the outer loop can be parallelized), read **[ALGORITHM.md](ALGORITHM.md)**.

---

## What the program does

Multiplies two `n × n` integer matrices `A × B = C` and prints the result, using **OpenMP** to parallelize the work across CPU threads.

### The idea

Standard matrix multiplication uses the triple loop:

```
C[i][j] = Σ A[i][k] * B[k][j]      for k = 0 … n-1
```

Each output element `C[i][j]` is independent of every other element, so the **outer loop over rows `i`** is a perfect candidate for parallelism: different threads compute different rows of `C` at the same time with no conflicts.

### How it is parallelized

```c
#pragma omp parallel for
for (int i = 0; i < n; i++)          // rows are distributed across threads
    for (int j = 0; j < n; j++)
        for (int k = 0; k < n; k++)
            C[i][j] += A[i][k] * B[k][j];
```

- `A`, `B`, `C` are **shared** by all threads (default data scope).
- The loop variable `i` is automatically made **private** per thread by OpenMP.
- `omp_set_num_threads(th)` sets how many threads OpenMP uses, taken from user input.
- Matrices are filled with fixed values: every element of `A` = 1 and `B` = 2, so every element of `C` = `n × 2` — easy to verify at a glance.

The timing is measured with `omp_get_wtime()` around the parallel section so you can show speedup with different thread counts.

---

## How to build and run

```bash
# From the PAGP folder (Git Bash)
g++ -O2 -fopenmp "programs/02 matrix multiplication/matrix_multiply_omp.cpp" -o bin/matmul.exe

./bin/matmul.exe
```

Or pipe the inputs without typing:

```bash
printf "3\n4\n" | ./bin/matmul.exe
```

(Every run of `./build_and_run.sh` also rebuilds this into `bin/matmul.exe`.)

---

## What input it asks for

| Prompt | What you type | Good values to try |
|--------|---------------|--------------------|
| `Enter matrix size:` | Integer `n` — the matrices are `n × n` | `3` (prints nicely), `500` or `1000` (for timing) |
| `Enter number of threads:` | Integer ≥ 1 — OpenMP threads to use | `1`, `2`, `4`, `8` — repeat and compare times to show speedup |

Invalid sizes (0, negative) will crash or misbehave — use `n ≥ 1`.

---

## Expected result

With `n = 3`, every element of C must be `3 × 1 × 2 = 6`:

```
Enter matrix size: 3
Enter number of threads: 4
Output matrix:
6 6 6
6 6 6
6 6 6
Time taken: 0.000012 seconds
```

- **Output matrix:** every value must equal `2 × n` (rows of 3 → all 6s; if you enter `n = 5`, all 10s). If the numbers are wrong, the program is broken.
- **Time taken:** for small `n` it's microseconds; for `n = 500–1000` you'll see measurable milliseconds that drop as you increase the thread count.

For the lab record: fix `n = 500`, run with threads = 1, 2, 4, 8, note the times, and compute speedup = T(1)/T(p).
