/*
 * SPDX-License-Identifier: MIT
 *
 * Copyright (C) 2015-2016  Michael Jeanson <mjeanson@efficios.com>
 */

#ifndef BABELTRACE_COMPAT_MMAN_H
#define BABELTRACE_COMPAT_MMAN_H

/*
 * WRAPPERS OF `<sys/mman.h>` (POSIX)
 * ━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━
 * See sys_mman.h(0p).
 *
 * Use the Babeltrace 2 wrappers instead of the system functions, for
 * example bt_mmap() instead of mmap().
 *
 * Defined for Windows:
 *
 * • `MAP_ANON`
 * • `MAP_ANONYMOUS`
 * • `MAP_FAILED`
 * • `MAP_FILE`
 * • `MAP_FIXED`
 * • `MAP_PRIVATE`
 * • `MAP_SHARED`
 * • `MAP_TYPE`
 * • `PROT_EXEC`
 * • `PROT_NONE`
 * • `PROT_READ`
 * • `PROT_WRITE`
 *
 * See also `common/mmap-align.h`.
 */

#ifdef __MINGW32__

#include <sys/types.h>
#include "common/macros.h"

#define PROT_NONE	0x0
#define PROT_READ	0x1
#define PROT_WRITE	0x2
#define PROT_EXEC	0x4

#define MAP_FILE	0
#define MAP_SHARED	1
#define MAP_PRIVATE	2
#define MAP_TYPE	0xF
#define MAP_FIXED	0x10
#define MAP_ANONYMOUS	0x20
#define MAP_ANON	MAP_ANONYMOUS
#define MAP_FAILED	((void *) -1)

/*
 * Note that some platforms (e.g. Windows) do not allow read-only
 * mappings to exceed the file's size (even within a page).
 */
BT_EXTERN_C void *bt_mmap(size_t length, int prot, int flags, int fd,
	off_t offset, int log_level);

BT_EXTERN_C int bt_munmap(void *addr, size_t length);

/*
 * On Windows the memory mapping offset must be aligned to the memory
 * allocator allocation granularity and not the page size.
 */
BT_EXTERN_C size_t bt_mmap_get_offset_align_size(int log_level);

#else /* __MINGW32__ */

#include <sys/mman.h>
#include "common/common.h"

/*
 * Wrapper of mmap(); see mmap(3p).
 *
 * `log_level` is unused.
 *
 * See also mmap_align().
 */
static inline
void *bt_mmap(size_t length, int prot, int flags, int fd,
	off_t offset, int log_level __attribute__((unused)))
{
	return (void *) mmap(NULL, length, prot, flags, fd, offset);
}

/*
 * Wrapper of munmap(); see munmap(3p).
 */
static inline
int bt_munmap(void *addr, size_t length)
{
	return munmap(addr, length);
}

/*
 * Returns the system page size, logging with the log level `log_level`.
 */
static inline
size_t bt_mmap_get_offset_align_size(int log_level)
{
	return bt_common_get_page_size(log_level);
}
#endif /* __MINGW32__ */

#ifndef MAP_ANONYMOUS
# ifdef MAP_ANON
#   define MAP_ANONYMOUS MAP_ANON
# endif
#endif

#endif /* BABELTRACE_COMPAT_MMAN_H */
