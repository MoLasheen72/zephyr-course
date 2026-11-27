#include <zephyr/ztest.h>
#include <errno.h>

#include "ring_buf.h"

static void before(void *f)
{
	ARG_UNUSED(f);
	rb_init(4);
}

ZTEST_SUITE(ring_buf_init, NULL, NULL, before, NULL, NULL);

ZTEST(ring_buf_init, test_fresh_state)
{
	zassert_true(rb_is_empty(), "Fresh buffer must be empty");
	zassert_equal(rb_count(), 0, "Fresh buffer count must be 0");
}

ZTEST(ring_buf_init, test_reinit_clears_state)
{
	zassert_equal(rb_push(99), 0);
	zassert_equal(rb_init(4), 0);

	zassert_true(rb_is_empty(), "Buffer not empty after reinit");
	zassert_equal(rb_count(), 0, "Count not 0 after reinit");
}

ZTEST_SUITE(ring_buf_push_pop, NULL, NULL, before, NULL, NULL);

ZTEST(ring_buf_push_pop, test_single_push_pop)
{
	int v;

	zassert_equal(rb_push(42), 0);
	zassert_equal(rb_pop(&v), 0);
	zassert_equal(v, 42, "Expected 42, got %d", v);
	zassert_true(rb_is_empty());
}

ZTEST(ring_buf_push_pop, test_fifo_order)
{
	int v;

	zassert_equal(rb_push(1), 0);
	zassert_equal(rb_push(2), 0);
	zassert_equal(rb_push(3), 0);

	zassert_equal(rb_pop(&v), 0);
	zassert_equal(v, 1, "Expected 1, got %d", v);
	zassert_equal(rb_pop(&v), 0);
	zassert_equal(v, 2, "Expected 2, got %d", v);
	zassert_equal(rb_pop(&v), 0);
	zassert_equal(v, 3, "Expected 3, got %d", v);

	zassert_true(rb_is_empty());
}

ZTEST(ring_buf_push_pop, test_push_full_returns_enospc)
{
	for (int i = 1; i <= 4; i++) {
		zassert_equal(rb_push(i), 0);
	}
	zassert_true(rb_is_full());

	zassert_equal(rb_push(99), -ENOSPC);
	zassert_equal(rb_count(), 4);
}

ZTEST_SUITE(ring_buf_boundaries, NULL, NULL, before, NULL, NULL);

ZTEST(ring_buf_boundaries, test_peek_does_not_consume)
{
	int v;

	zassert_equal(rb_push(7), 0);

	zassert_equal(rb_peek(&v), 0);
	zassert_equal(v, 7);
	zassert_equal(rb_peek(&v), 0);
	zassert_equal(v, 7);

	zassert_equal(rb_count(), 1, "Peek consumed the element");
}

ZTEST(ring_buf_boundaries, test_pop_null_returns_einval)
{
	zassert_equal(rb_pop(NULL), -EINVAL);
}

ZTEST(ring_buf_boundaries, test_is_full_after_fill)
{
	for (int i = 1; i <= 4; i++) {
		zassert_equal(rb_push(i), 0);
	}

	zassert_true(rb_is_full());
	zassert_equal(rb_count(), 4);
}
