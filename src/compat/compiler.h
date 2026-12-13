/*
 * SPDX-License-Identifier: MIT
 *
 * Copyright 2010 Mathieu Desnoyers <mathieu.desnoyers@efficios.com>
 */

#ifndef BABELTRACE_COMPAT_COMPILER_H
#define BABELTRACE_COMPAT_COMPILER_H

#include <stddef.h>	/* for offsetof */

/*
 * Returns the pointer to the parent structure of type `type` from the
 * pointer `ptr` to its member named `member`.
 */
#ifndef container_of
#define container_of(ptr, type, member)					\
	({								\
		const __typeof__(((type *)NULL)->member) * __ptr = (ptr);	\
		(type *)((char *)__ptr - offsetof(type, member));	\
	})
#endif

#endif /* BABELTRACE_COMPAT_COMPILER_H */
