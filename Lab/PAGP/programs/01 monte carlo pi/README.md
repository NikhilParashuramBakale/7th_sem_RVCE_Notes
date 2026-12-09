# Program 1: Monte Carlo Estimation of PI

Two versions of the same program:
- **1a — OpenMP:** `monte_carlo_pi_openmp.cpp` (shared-memory threads)
- **1b — MPI:** `monte_carlo_pi_mpi.cpp` (distributed processes, needs MS-MPI)

> 📖 For the deep, line-by-line explanation of the math and the parallel machinery, read **[ALGORITHM.md](ALGORITHM.md)**.

---

## What the program does

Estimates the value of **PI** using the **Monte Carlo method** — a statistical technique that uses random sampling.

### The idea

1. Generate `n` random points `(x, y)` inside the unit square `[0,1] × [0,1]`.
2. A point lies **inside the quarter circle** of radius 1 if `x² + y² ≤ 1`.
3. The probability a random point falls inside the circle is `π/4` (area of quarter circle / area of square).
4. So: **PI ≈ 4 × (points inside circle) / (total points)**

The more points you use, the closer the estimate gets to 3.14159...

### How it is parallelized

- **OpenMP version:** the loop over `n` points is split across threads with
  `#pragma omp for reduction(+:count)`. Each thread gets its **own random seed**
  (`time(NULL) + thread_num`) so threads don't produce identical random numbers,
  and a `reduction` safely sums each thread's private `count` at the end.
- **MPI version:** the root process (rank 0) reads `n` and broadcasts it with
  `MPI_Bcast`. Each of the `size` processes generates roughly `n/size` points
  (the remainder is given to the first `n % size` ranks). Each process counts
  its own hits, and `MPI_Reduce` with `MPI_SUM` collects the grand total back
  at rank 0, which computes and prints PI.

---

## How to build and run

### 1a — OpenMP (works right now)

```bash
# From the PAGP folder (Git Bash)
g++ -O2 -fopenmp "programs/01 monte carlo pi/monte_carlo_pi_openmp.cpp" -o bin/pi_omp.exe

./bin/pi_omp.exe
```

Or just use the provided scripts:

```bash
./build_and_run.sh     # builds into bin/
echo 1000000 | ./bin/pi_omp.exe
```

### 1b — MPI (needs MS-MPI, see main README.md section 2)

```bash
g++ -O2 -fopenmp -I"C:/Program Files/Microsoft SDKs/MPI/Include" \
    "programs/01 monte carlo pi/monte_carlo_pi_mpi.cpp" \
    -L"C:/Program Files/Microsoft SDKs/MPI/Lib/x64" -lmsmpi -o bin/pi_mpi.exe

echo 1000000 | mpiexec -n 4 ./bin/pi_mpi.exe
```

(In the college Linux lab: `mpic++ monte_carlo_pi_mpi.cpp && mpirun -np 4 ./a.out`)

---

## What input it asks for

| Prompt | What you type | Good values to try |
|--------|---------------|--------------------|
| `Enter the number of intervals:` | An integer ≥ 1 — the total number of random points | `1000000` (quick demo), `10000000` (more accurate, slightly slower) |

Only the **rank-0 process**�� reads the input; the value is broadcast to all others automatically. Larger `n` ⇒ more accurate PI but longer runtime.

Note: the *executable* itself has no thread-count option — the number of OpenMP threads comes from the environment (`OMP_NUM_THREADS`). In MPI, the process count comes from `mpiexec -n <p>`.

---

## Expected result

```
Enter the number of intervals: 1000000
Number of threads: 4
Number of intervals: 1000000
Estimated value of PI: 3.14256
Time taken: 0.011 seconds
```

- **PI estimate** will be roughly `3.14` and vary slightly run-to-run because it is random-sampling based. With `n` = 1,000,000, expect about 2–4 correct digits (3.13 – 3.15). With `n` = 10,000,000, expect ≈ 3.141x.
- **Time** decreases as you use more threads/processes — this is the speedup you demonstrate in the record.

Tip for the lab record: run with `OMP_NUM_THREADS=1` vs `4` vs `8` (or `mpiexec -n 1` vs `-n 4`) and copy the times into a table.
