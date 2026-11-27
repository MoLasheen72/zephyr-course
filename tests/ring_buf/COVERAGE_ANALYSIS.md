# Coverage Analysis — ring_buf (L8 Task 2)

Command:

```bash
west twister -T tests/ring_buf -p native_sim \
    --coverage --coverage-tool gcovr \
    --coverage-basedir app/modules/ring_buf
```

Report: `twister-out/coverage/index.html`

## Result

| Metric    | Covered | Total | %      |
|-----------|---------|-------|--------|
| Lines     | 35      | 43    | 81.4%  |
| Functions | 7       | 7     | 100.0% |
| Branches  | 9       | 14    | 64.3%  |

All 8 tests pass and the numbers match the expected values in `HOMEWORK.md`.

## Uncovered lines (red)

All 8 uncovered lines are **error paths** that no test in `TEST_SPEC.md` triggers.
The 5 missed branches are the "error" side of the same 4 `if` checks (one of them, `capacity == 0U || capacity > MAX`, has two conditions).

| Function  | Uncovered code                                   | Why it is not reached                                       | Test that would cover it |
|-----------|--------------------------------------------------|-------------------------------------------------------------|--------------------------|
| `rb_init` | `LOG_ERR("invalid capacity ...")`, `return -EINVAL` | Every test calls `rb_init(4)`, which is always valid       | `rb_init(0)` → `-EINVAL`, and `rb_init(RING_BUF_MAX_CAPACITY + 1)` → `-EINVAL` (two cases for the two conditions) |
| `rb_pop`  | `LOG_WRN("buffer empty")`, `return -ENODATA`     | Every pop in the spec happens on a non-empty buffer         | `rb_pop(&v)` on a fresh buffer → `-ENODATA` |
| `rb_peek` | `LOG_ERR("value pointer is NULL")`, `return -EINVAL` | Only `rb_pop(NULL)` is tested, not `rb_peek(NULL)`      | `rb_peek(NULL)` → `-EINVAL` |
| `rb_peek` | `LOG_WRN("buffer empty")`, `return -ENODATA`     | Peek is only tested after a push                            | `rb_peek(&v)` on a fresh buffer → `-ENODATA` |

## What coverage does not show

- **Wrap-around**: the `% rb.capacity` lines in `rb_push`/`rb_pop` are green, but no test pushes
  and pops past the end of the array (e.g. fill 4, pop 2, push 2, then check FIFO order).
  The line runs, but the wrap-around result is never asserted.
- **Valid boundary capacities**: `rb_init(1)` and `rb_init(RING_BUF_MAX_CAPACITY)` are not tested.
- 100% line coverage would still not prove correctness: coverage shows what *ran*, not what was *checked*.
