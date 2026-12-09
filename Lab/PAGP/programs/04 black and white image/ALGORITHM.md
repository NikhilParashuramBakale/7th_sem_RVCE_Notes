---
noteId: "cf852190e66511f1bbdcd585a577f2d9"
tags: []

---

# How the Grayscale Conversion & Scheduling Demo Works — Detailed Walkthrough

Companion to `README.md` (build/run and the three prompts live there).

---

## 1. The image representation

### 1.1 What libgd gives the program

- `gdImageCreateFromPng(fp)` decodes the PNG into a `gdImagePtr` — libgd's internal structure holding the pixel grid of size `gdImageSX × gdImageSY` (width × height).
- `gdImageGetPixel(img, x, y)` fetches pixel `(x, y)`; the other calls extract its **channels**: `gdImageRed`, `gdImageGreen`, `gdImageBlue`, each an integer 0–255.

### 1.2 Packing channels into one integer

```c
input[y*w + x] = (R << 16) | (G << 8) | B;
```

One pixel is stored as one 32-bit int, laid out like a hex color `0xRRGGBB`:

```
bit  23……16  15……8  7……0
      RRRRRRR  GGGGGG  BBBBBB
```

Flat array `input[i]`, `i = y*w + x` (row-major, same as Program 2's matrices). Decoding reverses it:

```c
int r = input[i] >> 16;        // top 8 bits
int g = (input[i] >> 8) & 255; // middle 8 bits, mask off r
int b = input[i] & 255;        // low 8 bits
```

---

## 2. The grayscale transform and the parallel loop

### 2.1 The averaging formula

```c
int a = (r + g + b) / 3;       // luminance approximation
gray[i] = (a << 16) | (a << 8) | a;   // re-pack: R = G = B = a
```

Equal R=G=B renders as a neutral shade: `0,0,0` = black, `255,255,255` = white. (A more perceptually accurate weight is `0.3R + 0.59G + 0.11B` because the eye is most sensitive to green — an easy improvement to mention.) The transform is **per-pixel independent** → perfectly parallel, exactly like the Monte Carlo darts.

### 2.2 Loop decomposition

The 2D grid is flattened into one 1D loop of `n = w·h` pixel indices. Each iteration:

1. unpacks channel triples,
2. computes the average,
3. **stores the thread's own ID**: `owner[i] = omp_get_thread_num()`.

`owner[]` is the bookkeeping that makes the schedule visible; `gray[]` holds the answer. Both arrays are indexed by the loop variable alone, so iterations are again conflict-free.

### 2.3 The chosen schedule — implemented as four separate loops

OpenMP schedules can't be switched by a runtime variable in one pragma, so the program compiles **four variants** and selects one with an `if (s == …)`:

```c
if      (s == 0) #pragma omp parallel for                          // default
else if (s == 1) #pragma omp parallel for schedule(static,  ch)    // static + chunk
else if (s == 2) #pragma omp parallel for schedule(dynamic, ch)    // dynamic + chunk
else             #pragma omp parallel for schedule(guided,  ch)    // guided + chunk
```

---

## 3. The scheduling strategies — what actually happens

With `T` threads, chunk size `c`, and `n` pixels:

### 3.1 Default / `static, c`

- The `n` iterations are cut into fixed chunks of `c` consecutive indices at the very start.
- Chunks are dealt **round-robin**: thread 0 gets chunk 0, thread 1 chunk 1, … thread T−1 chunk T−1, then back to thread 0 — purely from the iteration number, decided before any work runs.
- **Predictable, synchronized, zero overhead** → normally the fastest choice when every pixel costs the same, as here.

### 3.2 `dynamic, c`

- The chunks sit in a virtual work queue. A thread **finishes its current chunk, then grabs the next unclaimed one** (protected internally by an atomic lock).
- Assignment depends on *when* each thread becomes free → no predictable pattern, visible as a patchwork in the owner map.
- Costs lock traffic per chunk, but **self-balances** when per-iteration cost varies (e.g. variable-complexity images) or threads finish at different speeds.

### 3.3 `guided, c`

- Chunks start **large** (≈ remaining/T) and **shrink** toward `c` as the loop progresses; still handed out by request.
- Tries to get static's low overhead for the early bulk + dynamic's balancing for the ragged tail.

### 3.4 What the owner-map image looks like for each

```
static,  c=64  : 4,5 evenly striped/banded rows — solid blocks, crisp boundaries
dynamic, c=64  : irregular blobs and speckles — rings depend on runtime timing
guided,  c=64  : thick regions early, wedges thinning toward the end of the image
```

### 3.5 Choosing chunk size ( laboratories observation to report)

- `c` too small (e.g. 1) → perchunk scheduling overhead dominates, especially for `dynamic`.
- `c` too large (≥ n/T) → degenerate single assignment, no balancing possible.
- Sweet spot is typically a few hundred to a few thousand iterations for cheap per-pixel work.

---

## 4. Output stage

After the barrier (end of the parallel section), all `n` pixels are finalized, and the serial epilogue:

1. `gdImageCreateTrueColor(w, h)` makes two blank output images.
2. For each pixel: `gdImageSetPixel(out, x, y, gray[i])` writes the grayscale result; `gdImageSetPixel(vis, x, y, colors[owner[i]])` paints with the fixed palette

   ```c
   colors[8] = red, green, blue, yellow, magenta, cyan, orange, violet
   ```

   (safe because threads ≤ 8 is validated).
3. `gdImagePng` encodes and writes both PNGs; `gdImageDestroy` frees the images.
4. The reported `Time` covers only the parallel conversion loop — the same convention as `omp_get_wtime()` in the other programs, so timing comparisons across programs and thread counts stay fair.
