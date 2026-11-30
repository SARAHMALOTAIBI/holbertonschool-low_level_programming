# Valgrind & AI Memory Tracer Analysis

## 1. Execution & Tooling Setup

- **Valgrind command used:**
  `valgrind --leak-check=full --show-leak-kinds=all --track-origins=yes -s <binary>`
- **`heap_example`:** Built via `programs/Makefile` (`gcc -Wall -Wextra -Werror -pedantic -std=gnu89 -g`) and executed directly under Valgrind (`./heap_example`).
- **`aliasing_example`:** Under `programs/Makefile`, `gcc` rejects compilation with `-Werror=use-after-free` on `b` after `free(a)` (lines 40, 42, 44, 45). To inspect runtime behavior under Valgrind without modifying source files in the repository, it was compiled with `-Wall -Wextra -pedantic -std=gnu89 -g` into `/tmp/aliasing_example_dbg`, traced with Valgrind, and then removed.

---

## 2. Reported Issues Mapped to Memory Misuse

### 2.1 `heap_example` — Memory Leak (`definitely lost`)

- **Issue Type:** Memory leak (`definitely lost`: `6 bytes in 1 blocks`; `5 allocs, 4 frees`, `1,066` bytes allocated total).
- **Memory Object Involved:** Heap-allocated character buffer for `alice->name` (`6` bytes, allocated via `malloc` inside `person_new` at `heap_example.c:21`, called from `main` at `heap_example.c:51`).
- **Lifetime Violation / Misuse:** Heap memory has dynamic lifetime extending from `malloc` until explicitly passed to `free`. Partial deallocation (`person_free_partial`) frees the outer `Person` struct allocation without freeing the inner `name` buffer; once `main` finishes without passing `alice->name` to `free`, no reachable pointer owns or can reclaim that 6-byte heap block, resulting in a leak due to lost ownership / missing deallocation.

### 2.2 `aliasing_example` — Use-After-Free (`Invalid read` / `Invalid write`)

Both `a` and `b` are local pointers on `main`'s stack frame that point to the same 20-byte heap block (`5 * sizeof(int)`) allocated by `make_numbers` (`aliasing_example.c:12`, called at line `30`). Calling `free(a)` (`aliasing_example.c:38`) ends the valid lifetime of that heap allocation and returns the block to the heap allocator, while `b` remains a dangling alias holding the freed heap address (`0x4a79480`).

1. **Invalid read of size 4 (`aliasing_example.c:42`):**
   - **Memory Object:** 4 bytes at offset `8` bytes (`0x4a79488`, index `b[2]`) inside the 20-byte heap block freed at line `38`.
   - **Lifetime Violation:** Reading through dangling alias `b` after `free(a)` accesses heap storage whose allocation lifetime has already ended.
2. **Invalid write of size 4 (`aliasing_example.c:44`):**
   - **Memory Object:** 4 bytes at offset `12` bytes (`0x4a7948c`, index `b[3]`) inside the freed 20-byte heap block (`b[3] = 1234`).
   - **Lifetime Violation:** Writing through dangling alias `b` after `free(a)` mutates reclaimed heap memory (use-after-free / undefined behavior).
3. **Invalid read of size 4 (`aliasing_example.c:45`):**
   - **Memory Object:** 4 bytes at offset `12` bytes (`0x4a7948c`, index `b[3]`) inside the freed 20-byte heap block (`printf("  wrote b[3]=%d\n", b[3])`).
   - **Lifetime Violation:** Reading `b[3]` after `free(a)` again accesses a freed heap allocation past its valid lifetime.

*(Note: No uninitialized memory errors were reported in these runs, and `aliasing_example` reported `0 bytes` leaked because `free(a)` freed the block.)*

---

## 3. Summary Table

| Program | Valgrind Finding | Location | Affected Object | Memory Misuse & Lifetime Cause |
| :--- | :--- | :--- | :--- | :--- |
| `heap_example` | `definitely lost` (6 bytes, 1 block) | `person_new` (`heap_example.c:21`) / `main` (`:51`) | `alice->name` heap buffer | Missing `free` on inner heap allocation (`leak due to lost ownership`). |
| `aliasing_example` | `Invalid read of size 4` | `main` (`aliasing_example.c:42`) | Freed 20-byte heap array (`+8` bytes, `b[2]`) | Read via dangling alias `b` after `free(a)` (`use-after-free`). |
| `aliasing_example` | `Invalid write of size 4` | `main` (`aliasing_example.c:44`) | Freed 20-byte heap array (`+12` bytes, `b[3]`) | Write via dangling alias `b` after `free(a)` (`use-after-free`). |
| `aliasing_example` | `Invalid read of size 4` | `main` (`aliasing_example.c:45`) | Freed 20-byte heap array (`+12` bytes, `b[3]`) | Read via dangling alias `b` after `free(a)` (`use-after-free`). |

---

## 4. AI Explanation Critique & Verification

- **AI claim to verify:** An initial AI interpretation suggested that because `b = a` creates an alias and `b[2]` printed `22` during execution under Valgrind, the heap block was still safely readable until `b[3] = 1234` occurred, or that `free(a)` automatically invalidated `b`'s address value.
- **Why this is incorrect (verified against code, `analysis/memory_maps.md`, and Valgrind):**
  1. `free(a)` frees the underlying heap allocation at line `38`; `b` is never set to `NULL` and still holds the numeric address `0x4a79480`, making `b` a dangling pointer—not automatically zeroed or cleared.
  2. Printing `22` for `b[2]` at runtime does not mean the access is valid; Valgrind explicitly flags `Invalid read of size 4` at `aliasing_example.c:42` because the memory block was already freed at line `38` (`free` precedes both `b[2]` read and `b[3]` write/read). Every access to that freed heap block after `free(a)` violates object lifetime and constitutes a use-after-free.
