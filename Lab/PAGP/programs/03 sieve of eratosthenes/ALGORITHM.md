---
noteId: "c4b7eef0e66511f1bbdcd585a577f2d9"
tags: []

---

# How the Sieve of Eratosthenes Works — Detailed Walkthrough (Plain, Segmented, Parallel)

Companion to `README.md` (run instructions and inputs live there).

---

## 1. The classic sieve (the "cache-unfriendly" version)

### 1.1 The idea

To find all primes ≤ N:

1. Make a Boolean array `comp[0…N]` — all `false` ("not composite").
2. For each number `p = 2, 3, 4, …` while `p² ≤ N`: if `p` is still unmarked, it is prime — **cross out all multiples of `p`** starting from `p²` (`comp[j] = true` for `j = p², p²+p, p²+2p, …`).
3. Whatever is still unmarked at the end is prime.

### 1.2 Why start at `p²`, and why stop at `√N`?

- Every composite `c ≤ N` has a prime factor `≤ √N` (otherwise it would need two factors > √N and exceed N). So once all primes up to √N have crossed out their multiples, every composite ≤ N is marked. **No number > √N needs processing.**
- A multiple of p **below** `p²` has a smaller prime factor `q < p`, so it was already crossed out by `q`. E.g. for p = 7, start at 49: 7·2, 7·3, 7·4, 7·5, 7·6 were already killed by 2, 3 (and 5 kills 35).

### 1.3 Walkthrough for N = 30

```
p=2: cross 4,6,8,…,30
p=3: cross 9,15,21,27        (12,18,24,30 already gone)
p=4: marked → skip
p=5: cross 25                (10,15,20,30 already gone)
   (√30 ≈ 5.47 → stop, p²=36 > 30)
survivors: 2,3,5,7,11,13,17,19,23,29   → 10 primes
```

### 1.4 Why call it "cache-unfriendly"?

The marking loop strides across the whole `[0…N]` memory `√N/ln √N` times. For `N = 10⁷` the array is ~10 MB — many times larger than the typical few-hundred-KB L2 cache. Every pass keeps **re-fetching the same memory from RAM**, and each miss costs ~100× a cache hit. The algorithm's *operation count* is excellent (`O(N log log N)`); its *memory behaviour* is what's slow.

---

## 2. The segmented ("cache-friendly") version — `friendlySieve`

### 2.1 Observation

To mark composites in one small window you don't need the whole array — you only need the **base primes up to √N**. So process the range in windows ("segments") sized to fit in cache.

### 2.2 Algorithm, step by step (BLOCK = 32768)

1. `getPrimes(√N)` — run the plain sieve once, but only on `[0…√N]`. This list is tiny (for N = 10⁹ that's 3,401 primes). It stays resident in cache.
2. For each segment `[low, high]` (low goes 2, 2+BLOCK, 2+2·BLOCK, …):
   a. Create a local `mark` array for just this window (≤ 32 KB — fits in L1/L2).
   b. For each base prime `p`, find the first multiple of `p` inside the window:

      ```
      start = max(p², ⌈low/p⌉ · p)
      ```

      `⌈low/p⌉·p` = first multiple of p that is ≥ low; the `max` with `p²` reflects rule 1.2 (don't re-mark below p²). Then cross out `start, start+p, … ≤ high`.
   c. Count survivors in `[low, high]` → these are primes.
3. Sum of survivor counts over all segments = total prime count.

### 2.3 Worked example (N = 30, imagine BLOCK = 10)

```
base primes (up to √30): 2, 3, 5

segment 1: [2..11]   2 kills 4,6,8,10   3 kills 9   5 kills 10   → primes 2,3,5,7,11
segment 2: [12..21]  2 kills 12..20     3 kills 15,21,18  5 kills 20  → primes 13,17,19
segment 3: [22..30]  2 kills 22..       3 kills 24,27   5 kills 25,30 → primes 23,29
```

Each segment touches only ~32 KB — the whole working set stays in cache. Only the final counting pass touches memory sequentially. That's the entire speedup: same arithmetic, far better locality.

---

## 3. The parallel segmented version — `parallelySieve`

### 3.1 Key fact: segments are independent

A segment only **reads** the base-primes list and **writes** its own private `mark` window. It never looks at other segments. So segments can be processed in any order, by any number of threads, with **no locks and no races**:

```c
int blocks = ceil((n-1) / BLOCK);                 // number of segments

#pragma omp parallel for reduction(+:count) schedule(static)
for (int b = 0; b < blocks; b++) {
    int low  = 2 + b * BLOCK;                     // this segment's window
    ... private mark[] window ...
    count += survivors in window;                 // private accumulation
}
```

- `schedule(static)` divides the ~`N/32768` block-iterations evenly among threads (they cost the same, so static is ideal — no runtime scheduling overhead).
- Each thread has a private `count`; the `reduction` merges them once at the end (same mechanism as in Program 1a).
- Correctness check that all three versions must agree: the prime count is a *deterministic* number (78498 for N = 10⁶) regardless of threads.

### 3.2 Execution picture (N ≈ 160K, BLOCK = 32768, 4 threads — 5 blocks)

```
block 0 [2…32769]      block 1…3            block 4 [131074…163841]  (smaller tail)
   │                      │                      │
thread 0 ─ block 0     thread 1 ─ block 1    thread 2 ─ block 3     thread 3 ─ block 4
   └────────── reduction: count = Σ per-thread counts ──────────┘
```

### 3.3 What the three timings demonstrate

| Version | Operation count | Memory behaviour | Parallelism |
|---|---|---|---|
| unfriendlySieve | `O(N log log N)` | whole array chased through cache repeatedly | none |
| friendlySieve   | same | window ≤ 32 KB, cache-resident | none |
| parallelySieve  | same | cache-resident + `T` threads on separate windows | blocks distributed with reduction |

Typical outcome for large N: friendly ≥ 2–3× faster than unfriendly, parallel ≈ friendly/threads until core count saturates. If parallel isn't faster, first check the machine's load, then whether N was large enough to amortize thread startup.
