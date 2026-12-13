/*
 * SPDX-License-Identifier: MIT
 *
 * Copyright (C) 2016 Michael Jeanson <mjeanson@efficios.com>
 */

#ifndef BABELTRACE_COMPAT_UNISTD_H
#define BABELTRACE_COMPAT_UNISTD_H

/*
 * WRAPPERS OF `<unistd.h>` (POSIX)
 * ━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━
 * See unistd.h(0p).
 *
 * Use bt_sysconf() instead of sysconf().
 */

#include <unistd.h>

#ifdef __MINGW32__
#include <windows.h>
#include <errno.h>

#define _SC_PAGESIZE 30

static inline
long bt_sysconf(int name)
{
	SYSTEM_INFO si;

	switch(name) {
	case _SC_PAGESIZE:
		GetNativeSystemInfo(&si);
		return si.dwPageSize;
	default:
		errno = EINVAL;
		return -1;
	}
}

#else

/*
 * Wrapper of sysconf(); see sysconf(3).
 */
static inline
long bt_sysconf(int name)
{
	return sysconf(name);
}

#endif

#endif /* BABELTRACE_COMPAT_UNISTD_H */
