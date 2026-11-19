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
    BitDataLen len = BitDataLen::fromBits(0);

    void operator()(void *addr) const noexcept;
};

/*
 * Unique pointer to a memory-mapped region, unmapped with bt_munmap()
 * on destruction.
 */
using MmapUP = std::unique_ptr<void, MunmapDeleter>;

} /* namespace internal */

/*!
@brief
    Sliding-window memory map of a file.

@ingroup common-cpp-bt2c

A MemMap instance maps a file, referred to by a file descriptor which
it does \e not own, and lets you obtain views of its data with
data(): a given number of bytes at a given offset.

The map keeps a single memory-mapped window. When a requested range
already falls within the current window, data() returns another view
into that same mapping; otherwise the map unmaps the current window and
maps a new one containing the requested range.

The file descriptor must remain valid and open for the whole lifetime of
the map, as the map uses it to create new windows on demand. The map
never closes it.

The window length and an access pattern hint are set at construction.
The hint is applied to each mapping with \bt_ext_man{posix_madvise,3,3}
on platforms which provide it. The window length is rounded up to a
multiple of the minimal memory map block; get the effective value
afterwards with windowLen().

A MemMap instance is movable; the old memory map becomes unusable.

@note
    You must use this class in libbabeltrace2 context because it
    appends causes to the error of the current thread and throws
    bt2c::Error on error.

@code{.cpp}
#include "cpp-common/bt2c/mem-map.hpp"
@endcode
*/
class MemMap final
{
public:
    /*!
    @brief
        Access pattern hint.
    */
    enum class AccessPattern
    {
        /// No special treatment (\c POSIX_MADV_NORMAL).
        Normal,

        /// Expect sequential access (\c POSIX_MADV_SEQUENTIAL).
        Sequential,

        /// Expect random access (\c POSIX_MADV_RANDOM).
        Random,
    };

    /*!
    @brief
        Builds a memory map of the file described by \bt_p{fd},
        logging with a logger created from \bt_p{parentLogger}.

    This constructor does \e not take ownership of \bt_p{fd}: the
    caller must keep it valid and open for the whole lifetime of this
    map, and is responsible for closing it afterwards.

    @param[in] fd
        @parblock
        File descriptor of the file to map.

        Not owned: must stay valid and open for as long as this
        map exists.
        @endparblock
    @param[in] path
        Path of the file which \bt_p{fd} refers to, used only for
        logging.
    @param[in] parentLogger
        Parent logger.
    @param[in] windowLen
        @parblock
        Target length of the memory-mapped window.

        This constructor rounds this value up to a multiple of the
        minimal memory map block; get the effective window length
        afterwards with windowLen().
        @endparblock
    @param[in] accessPattern
        Access pattern hint applied to each mapping with
        \bt_ext_man{posix_madvise,3,3} on platforms which provide it.

    @throws Error
        On any stat error, having logged an error and appended a cause
        to the error of the current thread.

    @pre
        - \bt_p{fd} is a valid, open file descriptor.
        - <code>*windowLen</code> is greater than zero.
        - \bt_p{windowLen} is a whole number of bytes (no extra bits).
    */
    explicit MemMap(int fd, std::string_view path, const Logger& parentLogger, BitDataLen windowLen,
                    AccessPattern accessPattern = AccessPattern::Normal);

    /*!
    @brief
        Alias of the other constructor, using the file descriptor of
        \bt_p{file}, obtained with \bt_ext_man{fileno,3}.

    @param[in] file
        File to map, whose file descriptor is obtained with
        \bt_ext_man{fileno,3}.
    @param[in] path
        See the other constructor.
    @param[in] parentLogger
        See the other constructor.
    @param[in] windowLen
        See the other constructor.
    @param[in] accessPattern
        See the other constructor.
    */
    explicit MemMap(std::FILE& file, std::string_view path, const Logger& parentLogger,
                    BitDataLen windowLen, AccessPattern accessPattern = AccessPattern::Normal);

    MemMap(const MemMap&) = delete;
    MemMap(MemMap&&) = default;
    MemMap& operator=(const MemMap&) = delete;
    MemMap& operator=(MemMap&&) = default;
    ~MemMap() = default;

    /*!
    @brief
        Returns a view of \bt_p{len} bytes at offset \bt_p{offset}
        within the file.

    @param[in] offset
        Offset of the first byte to read.
    @param[in] len
        Number of bytes to read.

    @returns
        @parblock
        View of \bt_p{len} bytes at \bt_p{offset}.

        The returned span points into an internal memory map: it remains
        valid until the next data() call and for as long as this map
        exists.

        Moving this map transfers the mapping, and therefore the
        validity of any outstanding span, to the destination map.
        @endparblock

    @throws Error
        On any memory mapping error, having logged an error and appended
        a cause to the error of the current thread.

    @pre
        - \bt_p{offset} is a whole number of bytes (no extra bits).
        - \bt_p{len} is a whole number of bytes (no extra bits).
        - \bt_p{len} is greater than zero.
        - \bt_p{len} is less than or equal to what windowLen() returns.
        - (\bt_p{offset}&nbsp;+&nbsp;\bt_p{len}) is less than or equal
          to what fileLen() returns.
    */
    ConstByteSpan data(BitDataLen offset, BitDataLen len);

    /*!
    @brief
        File descriptor of the mapped file.

    This is the file descriptor passed at construction time.

    This memory map doesn't own it: it must stay valid and open for as
    long as this map exists.

    @returns
        File descriptor of the mapped file.
    */
    int fd() const noexcept
    {
        return _mFd;
    }

    /*!
    @brief
        Length of the file.

    @returns
        Length of the file.
    */
    BitDataLen fileLen() const noexcept
    {
        return _mFileLen;
    }

    /*!
    @brief
        Effective memory map window length (the construction-time window
        length rounded up to the minimal memory map block).

    @returns
        Effective window length.
    */
    BitDataLen windowLen() const noexcept
    {
        return _mWindowLen;
    }

private:
    /*
     * Unmaps the current window (if any) and maps a new one which
     * contains the range [`offset`, `offset` + `len`[.
     */
    void _remap(BitDataLen offset, BitDataLen len);

    /*
     * Applies the access pattern hint to the current mapping.
     */
    void _applyMadvise() const noexcept;

    Logger _mLogger;

    /* Borrowed file descriptor (not owned) */
    int _mFd;

    BitDataLen _mFileLen = BitDataLen::fromBits(0);
    BitDataLen _mWindowLen = BitDataLen::fromBits(0);
    AccessPattern _mAccessPattern;

    /* Current mapping (its `mapping` is empty when none) */
    struct
    {
        internal::MmapUP mapping;
        BitDataLen offset = BitDataLen::fromBits(0);
        BitDataLen len = BitDataLen::fromBits(0);
    } _mCurMmap;
};

} /* namespace bt2c */

#endif /* BABELTRACE_CPP_COMMON_BT2C_MEM_MAP_HPP */
