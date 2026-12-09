---
noteId: "a6058120e66511f1bbdcd585a577f2d9"
tags: []

---

# How the Monte Carlo PI Algorithm Works — Detailed Walkthrough

Companion to `README.md` (which has the how-to-run info). This file explains **the math and the parallel machinery**, line by line.

---

## 1. The mathematics behind the estimate

### 1.1 Setting up the geometry

Take the unit square `[0,1] × [0,1]` and the quarter circle of radius 1 centered at the origin.

- Area of the unit square = `1`
- Area of the quarter circle = `(π · r²) / 4 = π/4`

So if you throw a dart uniformly at random at the square, the probability it lands inside the quarter circle is:

```
P(inside) = area(circle part) / area(square) = (π/4) / 1 = π/4   ≈ 0.7854
```

### 1.2 From probability to PI

If we throw `n` darts and `count` land inside, then by the law of large numbers:

```
count / n  →  π/4        ⇒        PI ≈ 4 · count / n
```

That is exactly the final line of both programs:

```c
double pi = 4.0 * count / n;
```

### 1.3 Why the answer is only approximate — the error law

Each dart is a Bernoulli trial with success probability `p = π/4`. The number of hits follows a binomial distribution with standard deviation `√(n·p·(1-p))`. Converting to the PI estimate:

```
std. deviation of the PI estimate ≈ 4 · √(p(1-p)/n) ≈ 1.64/√n
```

| n | expected error (~1 σ) | typical digits correct |
|---|---|---|
| 10,000 | ±0.016 | 3.12 … 3.17 (≈ 3) |
| 1,000,000 | ±0.0016 | 3.139 … 3.143 (≈ 4) |
| 100,000,000 | ±0.00016 | 3.1414 … 3.1416 (≈ 5) |

**Key observation:** error falls as `1/√n`, so 100× more darts buy only ~1 extra correct digit. This is why Monte Carlo is called a *stochastic* method — and why it's a perfect parallel workload: the darts are completely independent.

### 1.4 The "intervals" terminology

The prompt says *intervals* but the loop really draws `n` **random points** (many textbook versions discretize the x-axis into intervals; here each iteration consumes two random numbers, x and y). Keep that in mind when reading `n`.

---

## 2. Generating the random points

```c
double x = (double)rand_r(&seed) / RAND_MAX;
double y = (double)rand_r(&seed) / RAND_MAX;
```

- `rand_r(&seed)` is a **linear congruential generator (LCG)**: `next = next * 1103515245 + 12345`, returning a value in `[0, 32767]`.
- Dividing by `RAND_MAX` maps it into the range `[0, 1]` — our dart coordinates.
- `rand()` (the non-`_r` version) keeps **one hidden global seed**. If two threads called it concurrently, they would corrupt each other's state (a data race) and both get garbage sequences. `rand_r` avoids this by keeping the seed in a **local variable owned by that thread/process**:

```c
// OpenMP: seed differs per thread
unsigned int seed = time(NULL) + omp_get_thread_num();

// MPI: seed differs per process
unsigned int seed = time(NULL) + rank;
```

Using `time(NULL) + id` means every worker starts from a different point in the LCG sequence, so the threads/processes don't all count the *same* darts.

---

## 3. Parallel version 1a — OpenMP (shared memory)

```c
#pragma omp parallel                     // 1. team of T threads is created
{
    unsigned int seed = time(NULL) + omp_get_thread_num();   // 2. private seed

    #pragma omp for reduction(+:count)   // 3. split the loop + safe summing
    for (int i = 0; i < n; i++) { ... }  // 4. iterations distributed statically
}
```

Step by step:

1. `#pragma omp parallel` starts `T` threads (default = number of CPU cores; changeable via `OMP_NUM_THREADS`).
2. Everything declared **inside** the parallel region is *private*: each thread gets its own `seed`, `x`, `y`.
3. `#pragma omp for` divides the `n` iterations of the counting loop among threads. With the default `static` schedule and 4 threads, thread 0 gets iterations 0…n/4−1, thread 1 the next quarter, and so on. `i` is automatically private.
4. Each thread adds to its **own local `count`** during the loop (that's what `reduction(+:count)` asks the compiler to create). When the parallel loop ends, OpenMP combines the T private counters into the shared `count` *atomically* — no two threads ever write the shared variable at the same time. Without the reduction, `count++` from multiple threads would race and produce a wrong (too small) result.

**Timeline picture (4 threads, 12 darts, static):**

```
thread 0: darts 0-2    → local count = 2
thread 1: darts 3-5    → local count = 3
thread 2: darts 6-8    → local count = 2
thread 3: darts 9-11   → local count = 3
                            reduction: shared count = 10   → PI = 4·10/12
```

Timing: `omp_get_wtime()` before/after gives wall-clock time of the whole parallel computation — that's what you tabulate for speedup.

---

## 4. Parallel version 1b — MPI (distributed memory)

Each process is a **separate program instance** with its own memory; they can only talk through messages.

### 4.1 Setup and input distribution

```c
MPI_Comm_rank(MPI_COMM_WORLD, &rank);   // who am I? (0 … size-1)
MPI_Comm_size(MPI_COMM_WORLD, &size);   // how many of us are there?
```

- Only **rank 0** reads `n` from the keyboard (in `mpiexec` terms, only rank 0 is attached to your console).
- `MPI_Bcast(&n, 1, MPI_INT, ROOT, ...)` copies `n` from rank 0 to **all** other processes. One collective call for everyone — no process is left with an uninitialized `n`.

### 4.2 Work splitting (with the remainder handled correctly)

```c
int local_n = n / size;          // base share
int remainder = n % size;
if (rank < remainder) local_n++; // first `remainder` ranks take one extra
```

Example: `n = 1,000,000`, `size = 4` → every rank draws 250,000 darts.
Example: `n = 1,000,000`, `size = 6` → 166,666 each, ranks 0–3 get one extra. Total drawn = exactly `n`, so `PI = 4·total_count/n` is unbiased.

### 4.3 Independent work + reduction

Each process runs the same dart loop for its `local_n` iterations with seed `time(NULL) + rank`, then:

```c
MPI_Reduce(&count, &total_count, 1, MPI_INT, MPI_SUM, ROOT, MPI_COMM_WORLD);
```

This is the distributed analogue of the OpenMP reduction: every process sends its local `count`, and rank 0 receives the **sum of all of them**. Only rank 0 ends with a meaningful `total_count`, so only rank 0 computes and prints PI and the timing (`MPI_Wtime()`, the MPI equivalent of `omp_get_wtime()`).

### 4.4 Data-flow summary

```
rank 0: read n ──Bcast──▶ all ranks: local_n darts ──Reduce(SUM)──▶ rank 0: PI, time
```

---

## 5. OpenMP vs MPI — what to say in the viva

| Aspect | OpenMP (1a) | MPI (1b) |
|---|---|---|
| Memory model | Shared (one address space) | Distributed (each process private memory) |
| Workers | Threads in one process | Independent OS processes |
| Splitting of work | `#pragma omp for` | `local_n = n/size (+1 for first residues)` |
| Random seed separated by | thread number | rank |
| Combining results | `reduction(+:count)` clause | `MPI_Reduce` with `MPI_SUM` |
| Scaling limit | Cores on one machine | Cores across many machines |

Both are **embarrassingly parallel**: no iteration depends on any other, which is why they scale nearly perfectly until startup/communication overhead dominates for tiny `n`.
