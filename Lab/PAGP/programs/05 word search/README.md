# Program 5: Word Search / Word Frequency Count (OpenMP)

**Files:** `word_search_omp.c`, sample input `sample_text.txt`

> 📖 For the deep, line-by-line explanation (tokenization, matching rules, why no reduction is needed, the I/O-boundness caveat), read **[ALGORITHM.md](ALGORITHM.md)**.

---

## What the program does

Counts how many times five given words appear in a text file — a **MapReduce-style word count** parallelized with OpenMP.

### The idea

1. The target words are fixed in the source code:

   ```c
   #define SIZE 5
   char *words[SIZE] = {"lorem", "ipsum", "dolo", "sit", "amet"};
   ```

2. For each target word, the function `getCount` opens the text file and counts word-by-word matches (`fscanf` reads one whitespace-separated token at a time). Both the word and the text token are lower-cased first, so matching is **case-insensitive** and **exact** (`dolor` does **not** match `dolo`).
3. The loop over the 5 words is parallelized:

   ```c
   #pragma omp parallel for
   for (int i = 0; i < SIZE; i++)
       counts[i] = getCount(fileName, words[i]);
   ```

   Each thread independently opens the file and counts one of the words — equivalent to the *map* phase of MapReduce. There are no write conflicts because each thread writes to a different `counts[i]`.

### Important

- Run the program **from the folder containing the text file**, or type the full/relative path of the file.
- If the file name is wrong, the program prints `-1` as the count for every word (that's `getCount`'s "file not found" return value).

---

## How to build and run

```bash
# From the PAGP folder (Git Bash)
gcc -O2 -fopenmp "programs/05 word search/word_search_omp.c" -o bin/wordsearch.exe

# Run from the program's own folder so it finds sample_text.txt:
cd "programs/05 word search"
../../bin/wordsearch.exe
```

Or pipe the inputs:

```bash
cd "programs/05 word search"
printf "sample_text.txt\n4\n" | ../../bin/wordsearch.exe
```

You can also search any other plain-text file — e.g. copy a large `.txt` into this folder and type its name, or type a path relative to your current directory.

---

## What input it asks for

| Prompt | What you type | Good values to try |
|--------|---------------|--------------------|
| `Enter file name:` | Name (or path) of a text file, max 99 characters | `sample_text.txt` (included here) |
| `Enter number of threads:` | Integer ≥ 1 | `1` vs `4` vs `8` to show thread speedup |

There are only 5 target words, so beyond ~2–5 threads there is little further speedup — that observation itself is a valid point for the record. To search different words, change the `words[]` array in the source and rebuild.

---

## Expected result

With the provided `sample_text.txt`:

```
Enter file name: sample_text.txt
Enter number of threads: 4

Word frequencies:
lorem : 7
ipsum : 5
dolo : 2
sit : 6
amet : 6
Time taken: 0.000834 seconds
```

- **Counts are deterministic** — they will be exactly these values for the sample file, regardless of thread count:
  - `lorem` → 7
  - `ipsum` → 5
  - `dolo` → 2
  - `sit` → 6
  - `amet` → 6
- **Time taken** may shrink slightly with more threads (each thread searches the file independently).

Tip for the record: verify at least one count manually (e.g. search "lorem" in an editor with match-case off), then show times for 1 vs 4 threads.
