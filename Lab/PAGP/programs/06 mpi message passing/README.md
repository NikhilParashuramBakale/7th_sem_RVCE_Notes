# Program 6: MPI Message Passing

**File:** `mpi_message_passing.c` — requires **MS-MPI** on Windows (see main `README.md`, section 2) or any MPI on Linux.

> 📖 For the deep, line-by-line explanation (blocking semantics, tags, envelope matching, when this would deadlock), read **[ALGORITHM.md](ALGORITHM.md)**.

---

## What the program does

A minimal demonstration of **point-to-point message passing** with MPI: worker processes send a text message to the root process, which receives and prints them.

### The idea — communicate / distribute pattern (`MPI_Send` / `MPI_Recv`)

1. The program must be started with exactly **4 processes** (`mpiexec -n 4`). If more or fewer are used it prints `Run with -np 4` and exits.
2. Each process gets a **rank** (ID from 0 to 3). The messages are defined in the source:

   ```c
   char *m[4] = {"", "HELLO", "CSE", "RVCE"};
   ```

3. Every process with `rank != 0` copies `m[rank]` into a buffer and does a **blocking send** (`MPI_Send`) to rank 0.
4. Rank 0 (the root) loops over ranks 1–3, doing a blocking **receive** (`MPI_Recv`) from each, and prints what arrived:

   ```
   Received HELLO from process 1
   Received CSE   from process 2
   Received RVCE  from process 3
   ```

### Key MPI concepts shown

| Call | Purpose |
|------|---------|
| `MPI_Init` / `MPI_Finalize` | Start / shut down the MPI environment |
| `MPI_Comm_rank` | Get this process's ID (rank) |
| `MPI_Comm_size` | Get total number of processes |
| `MPI_Send(msg, BUFSIZE, MPI_CHAR, 0, tag, MPI_COMM_WORLD)` | Send a 32-char buffer to rank 0 with tag 0 |
| `MPI_Recv(..., MPI_STATUS_IGNORE)` | Blocking receive from a specific rank |

Contrast with Program 1b: there the processes used **collective** communication (`MPI_Bcast`), here they use **point-to-point** send/receive.

---

## How to build

**Windows (after installing MS-MPI runtime + SDK):**

```bash
gcc -O2 -I"C:/Program Files/Microsoft SDKs/MPI/Include" \
    "programs/06 mpi message passing/mpi_message_passing.c" \
    -L"C:/Program Files/Microsoft SDKs/MPI/Lib/x64" -lmsmpi -o bin/msg_passing.exe
```

**Linux lab:**

```bash
mpicc mpi_message_passing.c -o msg_passing
```

## How to run

```bash
mpiexec -n 4 ./bin/msg_passing.exe       # Windows / MS-MPI
mpirun  -np 4 ./msg_passing              # Linux
```

The `-n 4` / `-np 4` is **mandatory** — the program checks `MPI_Comm_size` and refuses to run otherwise.

---

## What input it asks for

**Nothing.** There is no keyboard input at all — everything (message count, messages, ranks) is decided by the source code and by `-n 4` on the command line.

---

## Expected result

```
Received HELLO from process 1
Received CSE from process 2
Received RVCE from process 3
```

- The three lines always appear (rank 0 receives them in order 1, 2, 3), typically printed by whichever `mpiexec` console launched the job.
- With any other process count you instead get:

  ```
  Run with -np 4
  ```

- This program is pure demonstration (no timing), so the expected outcome is exactly the three "Received …" lines above.
