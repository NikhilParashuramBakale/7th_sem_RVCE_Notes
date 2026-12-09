---
noteId: "e83c3020e66511f1bbdcd585a577f2d9"
tags: []

---

# How MPI Message Passing Works — Detailed Walkthrough

Companion to `README.md` (build/run and the `-n 4` rule live there).

---

## 1. The world the program runs in

```
        MPI_COMM_WORLD  (4 processes, launched by mpiexec -n 4)
   rank 0        rank 1        rank 2        rank 3
 ┌─────────┐  ┌─────────┐  ┌─────────┐  ┌─────────┐
 │ "root"  │  │"HELLO"  │  │ "CSE"   │  │"RVCE"   │
 └────┬────┘  └────┬────┘  └────┬────┘  └────┬────┘
      └──────◀─────┴──────◀─────┴──────◀─────┘   MPI_Send / MPI_Recv
        (only rank 0 receives)
```

- **`MPI_Init`** starts the MPI runtime: your one executable is now running as `size` independent OS processes, possibly on different machines.
- **`MPI_Comm_rank`** gives each process its ID (`rank`, 0…size−1); all copies of the program run the *same code*, but the rank makes them follow *different paths* through it. This "SPMD" style (Single Program, Multiple Data) is the standard MPI programming model.
- **`MPI_Comm_size`** returns the process count — used here to enforce exactly 4.

There is **no shared memory**: rank 0 cannot "look into" rank 2's `msg`. The only way data crosses process boundaries is an explicit `MPI_Send`/`MPI_Recv` pair — the whole point of this program.

---

## 2. Sending and receiving

### 2.1 The payload

```c
char *m[4] = {"", "HELLO", "CSE", "RVCE"};
```

Index `m[rank]` — empty string for rank 0 (it never sends), one word per worker.

### 2.2 The workers' side (rank ≠ 0)

```c
strcpy(msg, m[rank]);                          // 32-byte buffer (BUFSIZE)
MPI_Send(msg, BUFSIZE, MPI_CHAR, 0, 0, MPI_COMM_WORLD);
```

Arguments in order: buffer, **count** (in units of the datatype — chars here, so 32 bytes), **datatype** (`MPI_CHAR` — needed so heterogeneous machines agree on encoding), destination **rank 0**, message **tag 0**, and the communicator in which the ranks are numbered.

Note: the *whole 32 bytes* are sent, including the zero-padding after the `\0`. That's fine for text, and the receiver demands 32 bytes too — the matching sizes guarantee the message fits.

### 2.3 The root's side (rank 0)

```c
for (int i = 1; i < SIZE; i++) {
    MPI_Recv(msg, BUFSIZE, MPI_CHAR, i, 0, MPI_COMM_WORLD, MPI_STATUS_IGNORE);
    printf("Received %s from process %d\n", msg, i);
}
```

- **Source `i`** is a specific rank, not `MPI_ANY_SOURCE` — messages are collected in the strict order 1, 2, 3, which is what makes the output deterministic.
- **Tag 0** must match the sender's tag; with multiple message types flying around, tags let a receiver pick the right one.
- `MPI_STATUS_IGNORE` discards the status struct (which reports actual length, source, tag — needed only with wildcards).

### 2.4 Blocking semantics — why no deadlock here

`MPI_Send` **blocks** until the message is on its way (locally buffered or accepted), `MPI_Recv` blocks until it completes. Blocking calls risk deadlock only when every process is stuck waiting for a receive that nobody will perform. Here:

- 4 processes: three send at once, rank 0 receives in a loop → sends complete, receives complete.
- The order root receives (1 → 2 → 3) and the order workers fire is irrelevant, because MPI's **non-overtaking guarantee** says messages between the same pair with the same tag arrive in the order they were sent; from *different* senders the root explicitly selects each source, so no confusion is possible.

### 2.5 Envelope matching (viva summary)

A receive matches a send when **communicator + source + tag + datatype/length** all agree. If a worker sent with tag 7, the root's tag-0 receive would never match → the whole job would hang until the run limit. Message passing is precise: everything is explicit.

---

## 3. Relation to the other MPI program (1b)

| | Program 1b (Monte Carlo MPI) | Program 6 (this one) |
|---|---|---|
| Communication style | **Collective**: every rank calls the same routine | **Point-to-point**: one sender ↔ one receiver pair |
| Calls used | `MPI_Bcast` (one→all), `MPI_Reduce` (all→one, summed) | `MPI_Send`, `MPI_Recv` |
| Who participates | All ranks, by definition | Only the ranks named in the call |
| Data exchanged | The work amount `n`, then the hit counts | Arbitrary small messages between chosen ranks |

Point-to-point is the primitive everything else is built on; collectives are library-optimized patterns over it. This program is the "hello world" of that primitive.

---

## 4. What changes with the flags on the command line

- `mpiexec -n 4` → program works, prints 3 received messages.
- `mpiexec -n 2` (or 8) → `MPI_Comm_size` returns ≠ 4; **all ranks** take the guard branch, rank 0 prints `Run with -np 4`, everyone calls `MPI_Finalize` and exits with status 1. Guard checks like this are standard practice: fail fast and consistently in every process rather than leaving some ranks waiting forever (a **hang**). If the size check were missing and you ran `-n 2`, you'd see only `Received HELLO from process 1` and the program would hang on the receive from rank 2 — that hang *is* the deadlock scenario from §2.4.
