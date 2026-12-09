# Program 7: 2D Jacobi Iteration with OpenACC

**File:** `jacobi_2d_acc.c`

> 📖 For the deep, line-by-line explanation (Laplace equation, why two grids are needed, what `copy`/`create`/`collapse(2)` really do), read **[ALGORITHM.md](ALGORITHM.md)**.

---

## What the program does

Solves a 2D steady-state heat-distribution (Laplace equation) problem on a 10×10 grid using **Jacobi iteration**, accelerated with **OpenACC** directives that can offload the work to a **GPU**.

### The idea

1. A `10 × 10` grid `A` starts with all **0.0** in the interior, and all **boundary cells set to 100.0** (the "hot" edges — like the borders of a hot plate).
2. Jacobi iteration: repeatedly recompute every interior cell as the **average of its 4 neighbours** (up, down, left, right):

   ```
   B[i][j] = 0.25 * ( A[i-1][j] + A[i][j] + A[i][j-1] + A[i][j+1] )   // note: uses the 4 neighbours
   ```

   implemented as:

   ```c
   B[i][j] = 0.25 * (A[i-1][j] + A[i+1][j] + A[i][j-1] + A[i][j+1]);
   ```

   Two buffers (`A` and `B`) are used: new values are written into `B` while `A` (last iteration's values) is still being read, then `B` is copied back into `A`. That's the defining trick of the Jacobi method (vs. Gauss–Seidel, which updates in place).
3. This repeats for a fixed **100 iterations**, after which the interior heats up toward the boundary value.

### How it is parallelized (OpenACC)

```c
#pragma acc data copy(A) create(B)     // A goes to the GPU and comes back; B exists only on the GPU
{
    for (k = 0; k < ITER; k++) {
        #pragma acc parallel loop collapse(2)   // interior update: both loop nest levels parallel
        for (i = 1; i < N-1; i++)
            for (j = 1; j < N-1; j++)
                B[i][j] = ...;

        #pragma acc parallel loop collapse(2)   // copy B into A
        ...
    }
}
```

- `copy(A)` — upload `A` before the loop, download the final `A` afterwards.
- `create(B)` — allocate `B` only on the device.
- `collapse(2)` — merge the `i` and `j` loops into one parallel space, so each GPU thread handles one cell.
- The outer `k` loop stays on the host; GPU data persists across the 100 iterations inside the one `data` region, avoiding repeated transfers.

**No input is read; the grid size (N = 10) and iteration count (ITER = 100) are `#define` constants** in the source — edit them and rebuild to change the problem.

---

## How to build and run

### CPU fallback (works right now, on this machine)

`gcc -fopenacc` accepts the pragmas but runs them on the **CPU**:

```bash
# From the PAGP folder (Git Bash)
gcc -O2 -fopenacc "programs/07 jacobi openacc/jacobi_2d_acc.c" -o bin/jacobi_acc.exe

./bin/jacobi_acc.exe
```

(`./build_and_run.sh` builds this too.)

### Real GPU offload (optional, needs NVIDIA HPC SDK)

```bash
nvc++ -acc -gpu=managed jacobi_2d_acc.c -o jacobi_gpu
./jacobi_gpu
```

---

## What input it asks for

**Nothing.** The program takes no user input and no command-line arguments — it runs the 100 Jacobi iterations immediately and prints the result.

---

## Expected result

Since **all four boundaries are 100.0** and the interior starts at 0, after 100 sweeps every interior cell has warmed up, approaching 100 from the inside out:

```
Final Matrix:
100.00 100.00 100.00 100.00 100.00 100.00 100.00 100.00 100.00 100.00
100.00 99.96 99.88 99.83 99.80 99.80 99.83 99.88 99.96 100.00
100.00 99.88 99.68 99.54 99.47 99.47 99.54 99.68 99.88 100.00
100.00 99.83 99.54 99.29 99.15 99.15 99.29 99.54 99.83 100.00
100.00 99.80 99.47 99.15 98.98 98.98 99.15 99.47 99.80 100.00
100.00 99.80 99.47 99.15 98.98 98.98 99.15 99.47 99.80 100.00
100.00 99.83 99.54 99.29 99.15 99.15 99.29 99.54 99.83 100.00
100.00 99.88 99.68 99.54 99.47 99.47 99.54 99.68 99.88 100.00
100.00 99.96 99.88 99.83 99.80 99.80 99.83 99.88 99.96 100.00
100.00 100.00 100.00 100.00 100.00 100.00 100.00 100.00 100.00 100.00
```

(Your printed values may differ in the 2nd decimal from the sample above — the essential checks are:)

- **Border untouched:** the outermost row/column is exactly `100.00`.
- **Symmetric:** the matrix is identical left↔right and top↔bottom.
- **Interior approaching 100:** center ≈ 98–99, monotone increasing toward the edges, and no cell exceeds 100.
- Run it several times — the numbers must be **identical every run** (deterministic, unlike Monte Carlo PI).
