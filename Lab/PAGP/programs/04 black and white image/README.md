# Program 4: Black & White (Grayscale) Image Conversion with OpenMP Scheduling Demo

**File:** `image_grayscale_omp.cpp` — requires the **libgd** image library.
A test image `sample_input.png` is provided in this folder.

> ⚠️ This program needs `gd.h` / libgd, which is **not installed on this machine**.
> See build options below, or run it in the college Linux lab.

> 📖 For the deep, line-by-line explanation (pixel packing, exactly what static/dynamic/guided schedules do), read **[ALGORITHM.md](ALGORITHM.md)**.

---

## What the program does

Converts a color PNG image to **grayscale (black & white)** in parallel with OpenMP, and also produces a second image that visualizes **which thread processed which pixel**.

### The idea

1. Read the input PNG (built with libgd) into an array of RGB values, one entry per pixel (`w × h` total).
2. For every pixel, compute the gray intensity as the average of its channels:
   `gray = (R + G + B) / 3` — then set R = G = B = gray. This is the classic "averaging" grayscale formula.
3. Alongside the gray value, each pixel records the **ID of the thread that processed it** (`omp_get_thread_num()`).
4. Write two output PNGs:
   - **Output 1:** the real grayscale image.
   - **Output 2:** the same image, but every pixel is painted with a fixed color according to which thread owned it (8 distinct colors for up to 8 threads).

### Why it is interesting for the lab

The program lets you choose an OpenMP **schedule** and **chunk size**, so you can *see* the difference between scheduling strategies in the second output image:

| Choice at the prompt | Schedule used | What the thread-map image shows |
|---|---|---|
| `0` | Default (compiler chooses) | Compiler's default partition — usually uniform blocks |
| `1` | `schedule(static, c)` | Clean horizontal bands of chunk `c` rows, fixed at start |
| `2` | `schedule(dynamic, c)` | Scattered/irregular patches — threads grab chunks in runtime order |
| `3` | `schedule(guided, c)` | Large chunks at first, shrinking chunks later |

(Since grayscale conversion costs the same for every pixel, `static` is expected to be fastest — dynamic/guided help when work per iteration is uneven.)

---

## How to build

**MSYS2 (Windows):** open the MSYS2 UCRT64 shell:

```bash
pacman -S mingw-w64-ucrt-x86_64-libgd
g++ -O2 -fopenmp "programs/04 black and white image/image_grayscale_omp.cpp" -lgd -o bin/image.exe
```

**College Linux lab:**

```bash
sudo apt install libgd-dev
g++ -fopenmp image_grayscale_omp.cpp -lgd -o image
```

## How to run

Run from the program's folder so the sample image is found (the input file name is a **command-line argument**, not typed at a prompt):

```bash
cd "programs/04 black and white image"
../../bin/image.exe sample_input.png gray.png schedule.png
```

Format: `./image.exe <input.png> <output_gray.png> <output_schedule.png>` — exactly 3 arguments are required, otherwise it prints `Usage: ./image input.png output.png schedule.png` and exits.

---

## What input it asks for

After it loads the image, it asks three questions at the keyboard:

| Prompt | What you type | Meaning / valid range |
|--------|---------------|----------------------|
| `Enter threads (1-8):` | Number of OpenMP threads | `1` – `8` |
| `Schedule: 0-Default, 1-Static, 2-Dynamic, 3-Guided:` | One digit choosing the scheduling strategy | `0` – `3` |
| `Enter chunk size:` | Chunk size given to the schedule | Any integer ≥ 1, e.g. `64`. (Ignored when schedule = 0/Default) |

Invalid values (threads outside 1–8, schedule outside 0–3, chunk < 1) print `Invalid input` and exit.

---

## Expected result

```
Enter threads (1-8): 4
Schedule: 0-Default, 1-Static, 2-Dynamic, 3-Guided: 1
Enter chunk size: 64
Grayscale image: gray.png
Scheduling image: schedule.png
Time: 0.002 seconds
```

- Two new PNG files appear in the current folder:
  - `gray.png` — the input image with all color information removed (pure black→white shades).
  - `schedule.png` — a color-coded version showing the pattern of thread assignment per pixel.
- **Time taken** is the duration of just the parallel conversion loop.
- Re-run with the same image but different schedules and compare `schedule.png` + the times — that comparison is what this program is meant to demonstrate in your record.
