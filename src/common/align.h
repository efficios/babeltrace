/*
 * SPDX-License-Identifier: MIT
 *
 * Copyright 2010 Mathieu Desnoyers <mathieu.desnoyers@efficios.com>
 */

#ifndef BABELTRACE_COMMON_ALIGN_H
#define BABELTRACE_COMMON_ALIGN_H

/*
 * ALIGNMENT MACROS
 * ━━━━━━━━━━━━━━━━
 * If you're writing C++ code, use bt2c::align() instead.
 */

/*
 * Returns the _next_ multiple of `a` from `x` (an integer variable), or
 * `x` if it's already a multiple of `a`.
 *
 * `a` must be greater than 0 and a power of two.
 *
 * See also bt2c::align() and BT_ALIGN_FLOOR().
 */
#define BT_ALIGN(x, a)		__BT_ALIGN_MASK(x, (__typeof__(x))(a) - 1)

#define __BT_ALIGN_MASK(x, mask)	(((x) + (mask)) & ~(mask))

/*
 * Returns the _previous_ multiple of `a` from `x` (an integer
 * variable), or `x` if it's already a multiple of `a`.
 *
 * `a` must be greater than 0 and a power of two.
 *
 * See also BT_ALIGN().
 */
#define BT_ALIGN_FLOOR(x, a)	__BT_ALIGN_FLOOR_MASK(x, (__typeof__(x)) (a) - 1)

#define __BT_ALIGN_FLOOR_MASK(x, mask)	((x) & ~(mask))

#endif /* BABELTRACE_COMMON_ALIGN_H */
