/*
 * SPDX-License-Identifier: MIT
 *
 * Copyright (C) 2011-2013 Mathieu Desnoyers <mathieu.desnoyers@efficios.com>
 */

#ifndef BABELTRACE_COMPAT_UTC_H
#define BABELTRACE_COMPAT_UTC_H

/*
 * WRAPPERS OF `<time.h>` (POSIX)
 * ━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━
 * See time.h(0p).
 *
 * Use bt_timegm() instead of timegm().
 */

#include <time.h>

/*
 * Wrapper of timegm(); see timegm(3).
 *
 * On MinGW, calls _mkgmtime().
 */
static inline
time_t bt_timegm(struct tm *tm)
{
#ifdef __MINGW32__
	return _mkgmtime(tm);
#else
	return timegm(tm);
#endif
}

#endif /* BABELTRACE_COMPAT_UTC_H */
