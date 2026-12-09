# PAGP Lab Programs — How to Build & Run

All 7 programs from `Parallel Architecture and GPU programming programs.pdf`, one source file each:

| # | Program | File | Needs |
|---|---------|------|-------|
| 1a | Monte Carlo PI — **OpenMP** | `programs/01 monte carlo pi/monte_carlo_pi_openmp.cpp` | g++ (installed) |
| 1b | Monte Carlo PI — **MPI** | `programs/01 monte carlo pi/monte_carlo_pi_mpi.cpp` | MS-MPI (see below) |
| 2 | Matrix Multiplication — OpenMP | `programs/02 matrix multiplication/matrix_multiply_omp.cpp` | g++ (installed) |
| 3 | Sieve of Eratosthenes — OpenMP | `programs/03 sieve of eratosthenes/sieve_omp.cpp` | g++ (installed) |
| 4 | Black & White image — OpenMP + libgd | `programs/04 black and white image/image_grayscale_omp.cpp` | libgd (see below) |
| 5 | Word Search — OpenMP | `programs/05 word search/word_search_omp.c` | gcc (installed) |
| 6 | MPI Message Passing | `programs/06 mpi message passing/mpi_message_passing.c` | MS-MPI (see below) |
| 7 | 2D Jacobi — OpenACC | `programs/07 jacobi openacc/jacobi_2d_acc.c` | gcc `-fopenacc` (works now) / NVIDIA HPC SDK for GPU |

Executables go into `bin/`. `bin/` already contains the ones you can build right now.

Each program folder contains its own `README.md` (run steps, inputs, expected output) and `ALGORITHM.md` (deep line-by-line walkthrough of the math and parallel machinery):

| Program | How to run | Detailed algorithm walkthrough |
|---|---|---|
| 1 — Monte Carlo PI (OpenMP + MPI) | [`README.md`](programs/01%20monte%20carlo%20pi/README.md) | [`ALGORITHM.md`](programs/01%20monte%20carlo%20pi/ALGORITHM.md) |
| 2 — Matrix Multiplication | [`README.md`](programs/02%20matrix%20multiplication/README.md) | [`ALGORITHM.md`](programs/02%20matrix%20multiplication/ALGORITHM.md) |
| 3 — Sieve of Eratosthenes | [`README.md`](programs/03%20sieve%20of%20eratosthenes/README.md) | [`ALGORITHM.md`](programs/03%20sieve%20of%20eratosthenes/ALGORITHM.md) |
| 4 — Black & White image | [`README.md`](programs/04%20black%20and%20white%20image/README.md) | [`ALGORITHM.md`](programs/04%20black%20and%20white%20image/ALGORITHM.md) |
| 5 — Word Search | [`README.md`](programs/05%20word%20search/README.md) | [`ALGORITHM.md`](programs/05%20word%20search/ALGORITHM.md) |
| 6 — MPI Message Passing | [`README.md`](programs/06%20mpi%20message%20passing/README.md) | [`ALGORITHM.md`](programs/06%20mpi%20message%20passing/ALGORITHM.md) |
| 7 — 2D Jacobi (OpenACC) | [`README.md`](programs/07%20jacobi%20openacc/README.md) | [`ALGORITHM.md`](programs/07%20jacobi%20openacc/ALGORITHM.md) |

---

## 1. Quick start (works right now)

From **Git Bash**, open at the PAGP folder:

```bash
./build_and_run.sh   # compiles programs 1a, 2, 3, 5, 7 into bin/
./run_demo.sh        # runs each with sample inputs
```

### Run programs individually

All of these read from keyboard (type the numbers when asked). To pipe input instead, e.g.:

```bash
echo 1000000 | ./bin/pi_omp.exe               # 1a: number of intervals
printf "3\n4\n" | ./bin/matmul.exe            # 2: matrix size, threads
printf "1000000\n4\n" | ./bin/sieve.exe       # 3: N, threads
./bin/jacobi_acc.exe                          # 7: no input needed
```

Program 5 asks for a **file name** and **threads** — run it from its own folder so it finds the sample text:

```bash
cd "programs/05 word search"
../../bin/wordsearch.exe        # enter: sample_text.txt  then: 4
```

Sample answers for your record: intervals = `1000000` (PI ≈ 3.14), sieve N = `1000000` (78498 primes), matrix size = `3`, each with threads = `1`, `2`, `4`, `8` to show speedup.

---

## 2. Program 6 + 1b: MPI programs

They need **MS-MPI** (Microsoft's MPI for Windows), not currently installed:

1. Download and install both from <https://www.microsoft.com/en-us/download/details.aspx?id=105289>:
   - `msmpisetup.exe` (runtime)
   - `msmpisdk.exe` (headers/libs)
2. Reopen Git Bash, then build:

```bash
g++ -O2 -fopenmp -I"C:/Program Files/Microsoft SDKs/MPI/Include" \
    "programs/01 monte carlo pi/monte_carlo_pi_mpi.cpp" \
    -L"C:/Program Files/Microsoft SDKs/MPI/Lib/x64" -lmsmpi -o bin/pi_mpi.exe

gcc -O2 -I"C:/Program Files/Microsoft SDKs/MPI/Include" \
    "programs/06 mpi message passing/mpi_message_passing.c" \
    -L"C:/Program Files/Microsoft SDKs/MPI/Lib/x64" -lmsmpi -o bin/msg_passing.exe
```

3. Run:

```bash
echo 1000000 | mpiexec -n 4 ./bin/pi_mpi.exe     # program 1b
mpiexec -n 4 ./bin/msg_passing.exe               # program 6 (must be -n 4)
```

Alternative: run these two in the **college Linux lab** (just `mpic++ file.cpp && mpirun -np 4 ./a.out`).

## 3. Program 4: Image program (libgd)

Builds with g++ but needs the **libgd** library (`gd.h`), not on this machine. Options:

- **MSYS2:** open the MSYS2 UCRT64 shell and run `pacman -S mingw-w64-ucrt-x86_64-libgd`, then:

  ```bash
  g++ -O2 -fopenmp "programs/04 black and white image/image_grayscale_omp.cpp" -lgd -o bin/image.exe
  ```

- **College Linux lab:** `sudo apt install libgd-dev`, then `g++ -fopenmp image.cpp -lgd -o image`.

Once built (a test image `sample_input.png` is provided in the program's folder):

```bash
cd "programs/04 black and white image"
../../bin/image.exe sample_input.png gray.png schedule.png
# then answer: threads (e.g. 4), schedule (0-3), chunk size (e.g. 64)
```

It writes `gray.png` (grayscale result) and `schedule.png` (colour-coded, shows which thread handled each pixel — great for demonstrating static/dynamic/guided scheduling).

## 4. Program 7: OpenACC on real GPU (optional)

`gcc -fopenacc` compiles the pragmas but runs on the **CPU**. For actual GPU offload you need the **NVIDIA HPC SDK** (`nvc++`), which is separate from the CUDA toolkit you already have:

- <https://developer.nvidia.com/hpc-sdk> → `nvc++ -acc -gpu=managed jacobi_2d_acc.c -o jacobi_gpu`

## 5. Makefile alternative

`Makefile` is provided; since `make` isn't installed but Strawberry Perl is, you can use:

```bash
mingw32-make all
```
