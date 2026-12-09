# Program 3: Sieve of Eratosthenes — Cache-Unfriendly vs Cache-Friendly vs Parallel (OpenMP)

**File:** `sieve_omp.cpp`

> 📖 For the deep, line-by-line explanation (worked example, exactly why segments make it cache-friendly and race-free), read **[ALGORITHM.md](ALGORITHM.md)**.

---

## What the program does

Counts the number of **prime numbers up to N** using three different implementations of the Sieve of Eratosthenes, and prints the time taken by each:

1. **Cache-unfriendly sieve** — textbook, plain sequential sieve.
2. **Cache-friendly sieve** — *segmented* sieve that processes the range in fixed-size blocks of `32768` numbers, so the active data always fits in L1/L2 cache.
3. **Parallel segmented sieve** — the same segmented sieve, but the blocks are distributed across OpenMP threads.

The point of the program is to **demonstrate two performance effects**:
- **Cache locality:** the segmented version is much faster than the plain version for large N.
- **Parallelism:** the parallel version is faster still because blocks are independent, computed with `#pragma omp parallel for reduction(+:count) schedule(static)`.

### How the segmented sieve works

1. First find all primes up to `√N` with the simple sieve (`getPrimes`). These are the only primes needed to mark composites in the whole range.
2. Process the range `[2, N]` in blocks (`low … high`). For each block, mark multiples of each base-prime `p` that fall inside the block (starting from `max(p², first multiple of p ≥ low)`).
3. Count the unmarked (prime) numbers in the block, then move to the next block.

Each block is independent — that's what makes the parallel version safe without locks (each thread has its own local `mark` array; the count is combined with a `reduction`).

---

## How to build and run

```bash
# From the PAGP folder (Git Bash)
g++ -O2 -fopenmp "programs/03 sieve of eratosthenes/sieve_omp.cpp" -o bin/sieve.exe

./bin/sieve.exe
```

Or pipe the inputs:

```bash
printf "1000000\n4\n" | ./bin/sieve.exe
```

---

## What input it asks for

| Prompt | What you type | Good values to try |
|--------|---------------|--------------------|
| `Enter N:` | Integer — count primes from 2 up to N | `1000000` (fast demo), `10000000` (clear performance differences) |
| `Enter number of threads:` | Integer ≥ 1 — used by the parallel version only | `4` (demo), `1` vs `2` vs `4` vs `8` for speedup table |

Entering a negative N or threads ≤ 0 prints `Invalid input` and stops.

---

## Expected result

```
Enter N: 1000000
Enter number of threads: 4

Cache-unfriendly: Time: 0.019 seconds

Cache-friendly: Time: 0.007 seconds

Parallel Sieve: Time: 0.003 seconds
Cache-unfriendly: 78498

Cache-friendly: 78498

Parallel Sieve: 78498
```

- **All three versions must report the same prime count.** For N = 1,000,000 the correct answer is **78498** primes. For other N you can check known values: N = 100 → 25, N = 10,000 → 1229, N = 10,000,000 → 664579.
- **Times** ordered fastest → slowest should be: parallel segmented < cache-friendly segmented < cache-unfriendly (differences only become visible for larger N, e.g. 10 million).

For the lab record: fix N = 10,000,000, note the three times, then rerun the parallel case with 1/2/4/8 threads.
