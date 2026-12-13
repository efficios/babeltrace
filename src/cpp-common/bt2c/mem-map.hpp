/*
 * SPDX-License-Identifier: MIT
 *
 * Copyright 2026 Philippe Proulx <pproulx@efficios.com>
 */

#ifndef BABELTRACE_CPP_COMMON_BT2C_MEM_MAP_HPP
#define BABELTRACE_CPP_COMMON_BT2C_MEM_MAP_HPP

#include <cstdio>
#include <memory>
#include <string_view>

#include "logging.hpp"

#include "aliases.hpp"
#include "data-len.hpp"

namespace bt2c {
namespace internal {

/*
 * Stateful deleter for a memory-mapped region: it keeps the length of
 * the mapping so that its operator() (defined in the source file, which
 * calls bt_munmap()) has everything it needs.
 *
 * This lets `bt2c::MemMap` own its mapping through a unique pointer
 * without pulling `compat/mman.h` into this header.
 */
struct MunmapDeleter final
{
    ByteDataLen len = ByteDataLen::fromBytes(0);

    void operator()(void *addr) const noexcept;
};

/*
 * Unique pointer to a memory-mapped region, unmapped with bt_munmap()
 * on destruction.
 */
using MmapUP = std::unique_ptr<void, MunmapDeleter>;

} /* namespace internal */

/*
 * Sliding-window memory map of a file.
 *
 * A `MemMap` instance maps a file, referred to by a file descriptor
 * which it does not own, and lets you obtain views of its data with
 * data(): a given number of bytes at a given offset.
 *
 * The map keeps a single memory-mapped window. When a requested range
 * already falls within the current window, data() returns another view
 * into that same mapping; otherwise the map unmaps the current window
 * and maps a new one containing the requested range.
 *
 * The file descriptor must remain valid and open for the whole lifetime
 * of the map, as the map uses it to create new windows on demand. The
 * map never closes it.
 *
 * The window length and an access pattern hint are set at construction.
 * The hint is applied to each mapping with posix_madvise(3) on
 * platforms which provide it. The window length is rounded up to a
 * multiple of the minimal memory map block; get the effective value
 * afterwards with windowLen().
 *
 * A `MemMap` instance is movable; the old memory map becomes unusable.
 *
 * NOTE: You must use this class in libbabeltrace2 context because
 * it appends causes to the error of the current thread and throws
 * `bt2c::Error` on error.
 */
class MemMap final
{
public:
    /*
     * Access pattern hint.
     */
    enum class AccessPattern
    {
        /* No special treatment (`POSIX_MADV_NORMAL`) */
        Normal,

        /* Expect sequential access (`POSIX_MADV_SEQUENTIAL`) */
        Sequential,

        /* Expect random access (`POSIX_MADV_RANDOM`) */
        Random,
    };

    /*
     * Builds a memory map of the file described by `fd`, logging with a
     * logger created from `parentLogger`.
     *
     * This constructor does not take ownership of `fd`: the caller must
     * keep it valid and open for the whole lifetime of this map, and is
     * responsible for closing it afterwards. `fd` must be a valid, open
     * file descriptor.
     *
     * `path` is the path of the file which `fd` refers to, used only
     * for logging.
     *
     * This constructor rounds `windowLen`, the target length of the
     * memory-mapped window, up to a multiple of the minimal memory
     * map block; get the effective window length afterwards with
     * windowLen(). `*windowLen` must be greater than zero.
     *
     * This constructor applies the access pattern hint `accessPattern`
     * to each mapping with posix_madvise(3) on platforms which
     * provide it.
     *
     * Throws `Error` on any stat error, having logged an error and
     * appended a cause to the error of the current thread.
     */
    explicit MemMap(int fd, std::string_view path, const Logger& parentLogger,
                    ByteDataLen windowLen, AccessPattern accessPattern = AccessPattern::Normal);

    /*
     * Alias of the other constructor, using the file descriptor of
     * `file`, obtained with fileno(3).
     */
    explicit MemMap(std::FILE& file, std::string_view path, const Logger& parentLogger,
                    ByteDataLen windowLen, AccessPattern accessPattern = AccessPattern::Normal);

    MemMap(const MemMap&) = delete;
    MemMap(MemMap&&) = default;
    MemMap& operator=(const MemMap&) = delete;
    MemMap& operator=(MemMap&&) = default;
    ~MemMap() = default;

    /*
     * Returns a view of `len` bytes at offset `offset` within the file.
     *
     * The returned span points into an internal memory map: it remains
     * valid until the next data() call and for as long as this
     * map exists.
     *
     * Moving this map transfers the mapping, and therefore the validity
     * of any outstanding span, to the destination map.
     *
     * Preconditions:
     *
     * • `len` is greater than zero.
     *
     * • `len` is less than or equal to what windowLen() returns.
     *
     * • (`offset` + `len`) is less than or equal to what
     *   fileLen() returns.
     *
     * Throws `Error` on any memory mapping error, having logged an
     * error and appended a cause to the error of the current thread.
     */
    ConstByteSpan data(ByteDataLen offset, ByteDataLen len);

    /*
     * File descriptor of the mapped file.
     *
     * This is the file descriptor passed at construction time.
     *
     * This memory map doesn't own it: it must stay valid and open for
     * as long as this map exists.
     */
    int fd() const noexcept
    {
        return _mFd;
    }

    /*
     * Length of the file.
     */
    ByteDataLen fileLen() const noexcept
    {
        return _mFileLen;
    }

    /*
     * Effective memory map window length (the construction-time window
     * length rounded up to the minimal memory map block).
     */
    ByteDataLen windowLen() const noexcept
    {
        return _mWindowLen;
    }

private:
    /*
     * Unmaps the current window (if any) and maps a new one which
     * contains the range [`offset`, `offset` + `len`[.
     */
    void _remap(ByteDataLen offset, ByteDataLen len);

    /*
     * Applies the access pattern hint to the current mapping.
     */
    void _applyMadvise() const noexcept;

    Logger _mLogger;

    /* Borrowed file descriptor (not owned) */
    int _mFd;

    ByteDataLen _mFileLen = ByteDataLen::fromBytes(0);
    ByteDataLen _mWindowLen = ByteDataLen::fromBytes(0);
    AccessPattern _mAccessPattern;

    /* Current mapping (its `mapping` is empty when none) */
    struct
    {
        internal::MmapUP mapping;
        ByteDataLen offset = ByteDataLen::fromBytes(0);
        ByteDataLen len = ByteDataLen::fromBytes(0);
    } _mCurMmap;
};

} /* namespace bt2c */

#endif /* BABELTRACE_CPP_COMMON_BT2C_MEM_MAP_HPP */
