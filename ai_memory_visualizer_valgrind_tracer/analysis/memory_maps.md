# AI Memory Visualizer — Step-by-Step Memory Maps

## 1. Build & Normal Execution Summary

- **Compiler & Flags (`programs/Makefile`):** `gcc -Wall -Wextra -Werror -pedantic -std=gnu89 -g`
- **`stack_example`:** Compiles cleanly and runs normally (`./stack_example`). It demonstrates recursive stack frames (`depth = 0` through `depth = 3` and unwinding back to `depth = 0`), local variable addresses on the stack, and lifetime termination upon function return.
- **`aliasing_example`:** Fails to compile under `-Werror` because `gcc` flags `[-Werror=use-after-free]` on pointer `b` after `free(a)` (`b` as dangling pointer/address print, reading `b[2]`, writing `b[3] = 1234`, and printing `b[3]`). No `./aliasing_example` binary is produced unless `-Werror` / compiler diagnostics are bypassed, and the source file is left unmodified for analysis.
- **`heap_example` (Optional bonus coverage):** Compiles cleanly and allocates `Person` structs plus dynamically allocated `name` buffers on the heap, exhibiting a deliberate leak on `alice->name`.

---

## 2. Stack vs. Heap & Object Lifetimes

| Memory Region | Storage Duration / Lifetime | Ownership & Reclamation | Examples in Task 0 |
| :--- | :--- | :--- | :--- |
| **Stack** | Automatic storage duration: created on function entry / block scope entry, destroyed when that stack frame exits / scope ends. | Managed automatically by call frame push/pop (ABI/compiler frame layout); never freed with `free()`. | `walk_stack` (`marker`), `dump_frame` (`local_int`, `local_buf`, `p_local`), `main` locals (`a`, `b`, `n`, `alice`, `bob`). |
| **Heap** | Dynamic storage duration: persists from `malloc` until explicitly reclaimed by `free` (or process termination). | Explicitly managed by programmer/caller (`malloc` paired with `free`). | `make_numbers` array (`n * sizeof(int)` bytes), `person_make` (`Person` struct and `name` `char` buffer). |

---

## 3. Step-by-Step Memory Maps

### 3.1 `stack_example.c`

#### Key Execution Points
1. **`main` entry → `walk_stack(0, 3)`:** `main` frame is active; `walk_stack(0, 3)` is called.
2. **Recursive descent (`depth = 0 -> 1 -> 2 -> 3`):** Each `walk_stack` call pushes its own frame (`marker = depth * 10`) and calls `dump_frame("enter", depth)` (`local_int = 100 + depth`, `local_buf[0] = 'A' + depth`, `p_local = &local_int`). Each `dump_frame` frame ends when `dump_frame` returns, while outer `walk_stack` frames remain on the stack until deeper recursion finishes.
3. **Unwinding (`depth = 3 -> 2 -> 1 -> 0`):** After `depth = 3` finishes its inner call (`depth = 4` is not entered because `depth == max_depth`), `dump_frame("exit", depth)` runs in reverse order as each frame returns to `main`.

#### Memory Maps Across Key Steps

- **Step A — `main` calls `walk_stack(0, 3)` and `dump_frame("enter", 0)` is active:**
  - **Heap:** None.
  - **Stack (top to bottom):**
    - `frame: dump_frame(depth=0)` [ACTIVE] → `local_int = 100` (at `&local_int`), `p_local = &local_int`, `local_buf[0] = 'A'` (`local_buf[1] = '0'`, `local_buf[2] = '\0'`). Lifetime: until `dump_frame(0)` returns.
    - `frame: walk_stack(depth=0, max_depth=3)` [ACTIVE] → `marker = 0` (at `&marker`). Lifetime: until `walk_stack(0)` returns.
    - `frame: main` [ACTIVE] → return value / caller frame.

- **Step B — Deepest recursion (`depth = 3`) before `dump_frame("exit", 3)`:**
  - **Heap:** None.
  - **Stack:** Four `walk_stack` frames (`depth = 0, 1, 2, 3`) exist concurrently, each with its own distinct `marker` address and value (`0, 10, 20, 30`). Any `dump_frame` from an earlier depth has already exited and its `local_int` / `local_buf` frame is no longer live.

- **Step C — Return from `walk_stack(0, 3)` to `main`:**
  - **Heap:** None.
  - **Stack:** All `walk_stack` and `dump_frame` frames have been popped; their local variables (`marker`, `local_int`, `local_buf`, `p_local`) have ended their lifetimes. Accessing any address that previously held a stack local variable is invalid / undefined behavior.

---

### 3.2 `aliasing_example.c`

#### Key Execution Points
1. **Initialization in `main`:** `int *a = NULL; int *b = NULL; int n = 5;` on `main`'s stack frame.
2. **Heap allocation in `make_numbers(5)`:** Allocates `5 * sizeof(int)` bytes on the heap, populates `arr[i] = i * 10` (`0, 10, 20, 30, 40`), and returns the heap base pointer to `a`.
3. **Pointer aliasing (`b = a`):** Both `a` and `b` hold the exact same heap address (`alias`).
4. **Deallocation (`free(a)`) and post-free accesses via `b`:** `free(a)` releases the heap block back to the allocator. `b` is never assigned `NULL` and still holds the stale heap address (`dangling` alias). Subsequent reads/writes via `b` access freed heap memory (`use-after-free` / undefined behavior).

#### Memory Maps Across Key Steps

- **Step A — After `a = make_numbers(5);` and `b = a;`:**
  - **Stack (`main`):**
    - `n = 5`
    - `a` → points to `H1` (`0x...`)
    - `b` → points to `H1` (`0x...`) **[Alias of `a`]**
  - **Heap (`H1`, `5 * sizeof(int)` bytes):**
    - `[0]=0, [1]=10, [2]=20, [3]=30, [4]=40`. Lifetime: from `malloc` inside `make_numbers` until `free`.

- **Step B — After `free(a);` (before/at attempted access via `b`):**
  - **Stack (`main`):**
    - `a` → still holds address `H1` (do not dereference or free again).
    - `b` → still holds address `H1` (**dangling alias**; `free(a)` does not modify `b`'s stored pointer value).
  - **Heap (`H1`):**
    - Freed / reclaimed by the heap allocator; `H1` is no longer a valid live allocation for the program. Reading `b[2]` or writing `b[3] = 1234` is a use-after-free (undefined behavior) and triggers `-Werror=use-after-free` during compilation.

---

### 3.3 `heap_example.c` (Optional Summary)

- `person_make("Alice", 30)` allocates two heap blocks: a `Person` struct (`alice`) and a `char *` buffer (`alice->name`). Same for `bob = person_make("Bob", 45)`.
- `person_free_partial(p)` checks `if (!p) return;` and calls `free(p);` — it frees the `Person` struct allocation itself, **not** `p->name`.
- In `main`, `bob->name` and `bob` are freed explicitly, while `person_free_partial(alice)` only frees the `Person` struct for `alice`, leaving `alice->name` allocated on the heap with no remaining pointer to free it (**memory leak**).

---

## 4. Critical AI Review & Correction

### Documented AI Mistake
- **Initial AI claim:** When analyzing `aliasing_example.c` and `stack_example.c`, an AI explanation claimed two inaccurate things:
  1. That `b = a` copies the array elements into a separate stack buffer for `b`, so `free(a)` leaves `b` pointing to valid array data on the stack.
  2. That local variables inside `dump_frame` and `walk_stack` remain valid to inspect after `walk_stack` returns as long as their addresses are printed.

### Why It Was Wrong & How It Was Corrected
1. **`b = a` vs. stack copy:** `a` receives a heap pointer from `malloc` in `make_numbers`, and `b = a` copies the **pointer value (address)** into `b` on `main`'s stack frame—creating an alias to the same heap block, not a copy of the array on the stack. Calling `free(a)` frees that heap block, making `b` a dangling pointer to freed heap memory (which `gcc` catches under `-Werror=use-after-free`).
2. **Lifetime vs. address value:** Printing an address (`%p`) prints a numeric address value, not proof that the object at that address is still alive. Each `dump_frame` and `walk_stack` variable has automatic lifetime tied to its stack frame; once that frame pops on return, its lifetime has ended and dereferencing or relying on its storage is undefined behavior.
3. **Correction applied:** Separated stack frames from heap blocks explicitly in the maps, tracked `a` and `b` as aliases pointing to the single heap allocation `H1`, and tied every variable's validity strictly to its storage duration and `malloc`/`free` lifecycle.
