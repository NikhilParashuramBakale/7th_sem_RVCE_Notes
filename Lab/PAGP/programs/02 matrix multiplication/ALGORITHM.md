---
noteId: "b0473ca0e66511f1bbdcd585a577f2d9"
tags: []

---

# How the Matrix Multiplication Algorithm Works — Detailed Walkthrough

Companion to `README.md` (run instructions and inputs live there).

---

## 1. The definition of matrix multiplication

For square `n × n` matrices, the element in row `i`, column `j` of the product is:

```
C[i][j] = A[i][0]·B[0][j] + A[i][1]·B[1][j] + … + A[i][n-1]·B[n-1][j]
        = Σ (k = 0 … n-1)  A[i][k] · B[k][j]
```

Conceptually: a **dot product of row `i` of A with column `j` of B**. Every one of the `n²` elements needs such a dot product of length `n` ⇒ total work is `n² · n = **O(n³)**` multiply-adds.

### 1.1 Worked example (n = 2, to build intuition)

```
A = | 1 3 |      B = | 2 0 |
    | 4 5 |          | 1 6 |

C[0][0] = A[0][0]·B[0][0] + A[0][1]·B[1][0] = 1·2 + 3·1 = 5
C[0][1] = 1·0 + 3·6 = 18
C[1][0] = 4·2 + 5·1 = 13
C[1][1] = 4·0 + 5·6 = 30
```

In *this* program `A` is all 1s and `B` all 2s, so each dot product is `n` terms of `1 × 2 = 2`, giving `C[i][j] = 2n` everywhere — a built-in self-test (n = 3 ⇒ all 6s).

### 1.2 The triple loop in the code

```c
for (int i = 0; i < n; i++)           // outer: which ROW of C we are producing
    for (int j = 0; j < n; j++)       // then: which COLUMN of C
        for (int k = 0; k < n; k++)   // finally: the dot-product accumulation
            C[n*i+j] += A[n*i+k] * B[n*k+j];
```

Matrices are stored as flat `int` arrays (row-major): element `(r, c)` lives at index `n*r + c`. Note the access patterns:

- `A[n*i+k]` — walking **along a row of A** (index varies by 1) → cache friendly.
- `B[n*k+j]` — jumping **down a column of B** between `k` steps (jumps of `n`) → each access is likely in a different cache line. This *column access* is exactly why naive matmul is slow for big n; blocked/tiled versions (or transposing B) fix it — an optional extension worth mentioning.
- `C[n*i+j]` — stays fixed during the whole `k` loop and is read+written `n` times.

---

## 2. Parallelizing with OpenMP

### 2.1 Why parallelize the outer `i` loop?

Two requirements for a parallel loop:

1. **Independence:** no iteration may write a value another iteration reads. `C[i][j]` is written **only** by iteration `i` (each row belongs to exactly one `i`), and `A`, `B` are read-only. ✓
2. **Enough iterations:** `n` rows give plenty of chunks to keep all threads busy. ✓

Parallelizing `j` or `k` instead would be wrong/problematic:
- Parallelizing `k` would mean several threads doing `C[i][j] += …` on the **same cell simultaneously** → data race (you'd need an atomic/reduction per cell and it would be slower anyway).

### 2.2 What `#pragma omp parallel for` actually does

Equivalent to opening a parallel region + a `for` work-sharing construct:

1. A team of `T` threads is created at the pragma (T was set by `omp_set_num_threads(th)`).
2. The `n` iterations of `i` are **chunked across threads** (default `static`: thread 0 gets rows 0…n/T−1, etc.).
3. **Default data scoping rules** decide variable ownership:
   - Variables declared *outside* the parallel region are **shared**: `A`, `B`, `C`, and `n` — exactly what we want, since all threads must see the same matrices.
   - The **loop induction variable `i` of the work-sharing loop is implicitly private** — each thread has its own copy.
   - `j`, `k` are declared *inside* the loop body (they're block-scoped per thread iteration), so they are private too.
   That is why the commented alternative in the source, `#pragma omp parallel for shared(A,B,C,n)`, compiles to the same thing — the clause is only needed if you want to make the scoping explicit for readability.
4. Threads hit an **implicit barrier at the end of the loop**: no thread proceeds until all rows are finished, so the timing after the loop is honest.

### 2.3 Execution picture (n = 6, 4 threads, static)

```
thread 0: rows 0,1      C[0][*], C[1][*]   ┐
thread 1: rows 2,3.5-ish (n/4 each)          ├─ all run at the same time
thread 2: rows 3,4                             │  no locks, no races
thread 3: row 5                               ┘
        ── barrier ── all rows complete ── print C
```

With `T` threads theoretically the time drops from `T₁ = c·n³` to `Tₜ ≈ c·n³/T`. In practice:

- At small `n` (e.g. 3) everything finishes so fast the timing is meaningless.
- At large `n` gains saturate below linear because of memory bandwidth (streaming `B[k][j]` is the bottleneck) and the imbalance when `n` isn't divisible by `T`.

### 2.4 Speedup & efficiency (for your record)

Given times `T₁, T₂, T₄, T₈` for the same `n`:

```
speedup(p)   = T₁ / Tₚ
efficiency(p)= speedup(p) / p
```

Report both — speedup ≈ p with efficiency near 1 is the ideal case; falling efficiency at more threads is normal and the reason is memory bandwidth, not a bug.
