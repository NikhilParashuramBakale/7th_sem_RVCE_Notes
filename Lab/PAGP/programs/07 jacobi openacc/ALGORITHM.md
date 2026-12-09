---
noteId: "f4c7dba0e66511f1bbdcd585a577f2d9"
tags: []

---

# How the 2D Jacobi Iteration with OpenACC Works — Detailed Walkthrough

Companion to `README.md` (build/run and the expected matrix live there).

---

## 1. The physics problem being solved

The steady-state temperature on a square plate whose edges are held at fixed temperatures is governed by the **Laplace equation**:

```
∂²T/∂x² + ∂²T/∂y² = 0
```

"Steady state" = heat has stopped flowing; the temperature field is no longer changing. There is no closed-form solution for arbitrary boundaries, so we solve it **numerically** on a grid.

### 1.1 Discretization

Cover the plate with an N×N grid (`N = 10` here). The second derivative at a cell is approximated by the difference between the cell and the average of its 4 neighbours:

```
0 = (T[i-1][j] + T[i+1][j] + T[i][j-1] + T[i][j+1]) / 4  −  T[i][j]
   ⇒ steady state ⇒  T[i][j] = average of the 4 neighbours
```

So the solution is the fixed point of "replace every interior cell by its 4-neighbour average". **Jacobi iteration** simply applies that replacement over and over until the field stops changing:

```c
B[i][j] = 0.25 * (A[i-1][j] + A[i+1][j] + A[i][j-1] + A[i][j+1]);
```

The code runs a **fixed 100 iterations** (`ITER`), rather than testing convergence; with these boundary values the interior is already ≈99 after 100 sweeps.

### 1.2 Boundary conditions

```c
for (i = 0; i < N; i++) {
    A[0][i] = A[N-1][i] = 100.0;   // top & bottom row = 100
    A[i][0] = A[i][N-1] = 100.0;   // left & right column = 100
}
```

All edges = 100 ("the whole rim is hot"); interior starts at 0. Boundary cells are **never updated** — the loops run `i, j = 1 … N-2`, interior only. The steady solution is 100 everywhere; the transient shows the heat diffusing inward, fastest next to the edges (see the concentric pattern in the expected matrix).

---

## 2. Why two grids A and B (the Jacobi trick)

Updating `A[i][j]` **in place** while the 4-neighbour average mixes old and new values (Gauss–Seidel style) both changes the mathematics and destroys parallelism. Jacobi instead:

1. **Read** only from `A` (last completed iteration), **write** only to `B` →
2. every cell's new value depends only on the *previous* state →
3. all `n²` interior updates of one sweep are **completely independent** → embarrassingly parallel over the grid;
4. copy `B` back into `A` (second small parallel loop) and repeat.

That `A → B → A` double buffering is what earns Jacobi its reputation as the classic "hello world" of stencil / GPU computing.

```
sweep k:   A (old)  ──compute-neighbour-averages──▶  B (new)  ──copy──▶  A
sweep k+1: repeat
```

---

## 3. The OpenACC directives, one by one

### 3.1 `#pragma acc data copy(A) create(B)`

Defines the **managed data region**:

- `copy(A)` — copy `A` **to the device before** entering the region and copy the final `A` **back to the host after** leaving it. Exactly what we want: upload once, run 100 sweeps on the GPU, download the finished grid.
- `create(B)` — allocate `B` **on the device only**; it never exists on the host (the host never needs it).

Without this region, each `parallel loop` would by default copy its arrays in/out on *every* kernel — i.e. thousands of PCIe transfers (100 iterations × 2 kernels × 2 arrays). The data region reduces that to exactly one upload + one download. **Minimizing host↔device transfers is THE first rule of GPU programming**, and this is the idiom that does it.

### 3.2 `#pragma acc parallel loop collapse(2)`

- `parallel` — launch a gang/worker/vector kernel on the accelerator.
- `loop` — the following loop nest is executed by the device.
- `collapse(2)` — flatten the two nested loops (`i`, `j`) into **one** `8×8 = 64`-way parallel space (`N-2` in each dimension), so nearly every interior cell gets its own hardware thread instead of only 8 parallel rows. Essential for keeping a GPU busy.
- The update loop (0.25 × 4 reads + 1 write per cell) is a 4-point **stencil** — a hallmark GPU pattern: massive parallelism, cheap nearest-neighbour data reuse.

### 3.3 What the host CPU does

The host only orchestrates: it allocates, kicks off the `data` region, and drives the 100 iteration loop; each `parallel loop` compiles to a kernel launch. The final `printf` loop then runs on the **host**, which is why `copy(A)`'s download matters.

### 3.4 CPU fallback vs real GPU

- `gcc -fopenacc`: pragmas are accepted and the loops are auto-parallelized on the **CPU** (multicore), but no device transfers happen. Good for correctness and for showing the program is portable.
- `nvc++ -acc -gpu=managed`: real offload (potentially adding `-Minfo=accel` to see every transfer/loop decision the compiler made — highly recommended for the demo).
