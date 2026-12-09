---
noteId: "df5d11e0e66511f1bbdcd585a577f2d9"
tags: []

---

# How the Word Search (Frequency Count) Works — Detailed Walkthrough

Companion to `README.md` (run instructions and inputs live there).

---

## 1. The problem

Given a text file and a small dictionary of target words, count occurrences of each word. In big-data terms this is the **word-count problem** — the classic example of *map*-style parallelism: the work splits into independent, identical tasks (one per target word), each producing a single number.

Here the dictionary is fixed in the source:

```c
#define SIZE 5
char *words[SIZE] = {"lorem", "ipsum", "dolo", "sit", "amet"};
int  counts[SIZE] = {0};
```

---

## 2. The per-word scan — `getCount(fileName, key)`

### 2.1 Tokenization

```c
while (fscanf(fp, "%99s", word) == 1) { ... }
```

- `%s` skips whitespace and reads one **whitespace-delimited token** (max 99 chars) into `word`. Punctuation travels with the token: `"amet,"` is the token `amet,` — not `amet`.
- The loop stops when `fscanf` returns something else than 1 (EOF) — i.e. after the last token. `== 1` checks that exactly one string was read.
- The file is **re-scanned once per target word** (5 passes over the file). A single-pass histogram over all words would be an alternative; the 5-pass shape is what makes this a clean parallel *map* (five fully independent jobs).

### 2.2 Case-insensitive, exact matching

```c
lower(search);              // key ("Lorem" → "lorem")
while (...) {
    lower(word);            // token ("SIT" → "sit", "amet," stays "amet,")
    if (strcmp(word, search) == 0) count++;
}
```

- `lower()` walks the string applying `tolower` to each char (the `(unsigned char)` cast avoids passing negative values into `tolower`, which is undefined behaviour).
- `strcmp == 0` means **exact equality**, so:
  - `Sit` matches `sit` (case folded) ✓
  - `dolor` does **not** match `dolo` (different length) ✗
  - `amet,` does **not** match `amet` (punctuation not stripped) ✗

### 2.3 Error handling

`fopen` failing (e.g. the file name was typed wrong) returns `-1`, and that becomes the printed count for every word. If all five counts print as `-1`, the file wasn't found from the program's current directory.

---

## 3. The parallel structure

```c
omp_set_num_threads(threads);

#pragma omp parallel for
for (int i = 0; i < SIZE; i++)
    counts[i] = getCount(fileName, words[i]);
```

### 3.1 Why this is race-free without any reduction

The loop has only 5 iterations — with default static scheduling and `T ≥ 5` threads each thread gets **at most one iteration**. Each thread:

- opens and reads the file with its own `FILE*` (local to `getCount`),
- accumulates its own local `count`,
- writes the result to a **different** `counts[i]`.

No two threads touch the same memory cell → no shared `count++` race, so no `reduction` clause is needed. Contrast with Program 1a where all threads incremented *one* counter.

### 3.2 Execution picture (4 threads)

```
thread 0: scan file for "lorem" → counts[0]
thread 1: scan file for "ipsum" → counts[1]
thread 2: scan file for "dolo"  → counts[2]
thread 3: scan file for "sit"   → counts[3]
   "amet" waits for a free thread, then:
thread 0 (or whoever finishes first): scan for "amet" → counts[4]
```

### 3.3 The real performance caveat — worth mentioning in the record

Each task is **disk-reading-bound**, not CPU-bound. The five scans then read the same file in parallel; OS file caching means after the first pass everything often comes from RAM. So:

- With only 5 tasks, speedup saturates at ~5 threads at most (can't split 5 jobs over 8 threads usefully).
- Time is dominated by file I/O, so adding threads helps much less than in the CPU-bound programs (1–3). That asymmetry — CPU-bound vs I/O-bound workloads — is exactly the kind of comparison the lab is after.

### 3.4 Timing

`omp_get_wtime()` wraps the whole parallel for (includes the barrier where all threads finish), measured in wall-clock seconds — same convention as the other programs.
