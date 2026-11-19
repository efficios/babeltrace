/*
 * SPDX-License-Identifier: MIT
 *
 * Copyright 2026 Philippe Proulx <pproulx@efficios.com>
 */

#include <algorithm>
#include <cstdint>
#include <functional>

#include <fmt/format.h>
#include <sys/stat.h>

#include "common/assert.h"
#include "compat/mman.h"

#include "align.hpp"
#include "exc.hpp"
#include "fmt.hpp" /* IWYU pragma: keep */
#include "make-span.hpp"
#include "mem-map.hpp"

namespace bt2c {

void internal::MunmapDeleter::operator()(void * const addr) const noexcept
{
    if (addr) {
        bt_munmap(addr, this->len.bytes());
    }
}

MemMap::MemMap(const int fd, const std::string_view path, const Logger& parentLogger,
               const BitDataLen windowLen, const AccessPattern accessPattern)
    : _mLogger {parentLogger, "CPP-COMMON/MEM-MAP"},
      _mFd {fd},
      _mAccessPattern {accessPattern}
{
    BT_ASSERT(*windowLen > 0);
    BT_ASSERT(!windowLen.hasExtraBits());
    _mLogger.setCtxField("path", path);
    _mLogger.setCtxField("fd", _mFd);

    {
        struct stat st;

        if (fstat(_mFd, &st) != 0) {
            BT_CPPLOGE_ERRNO_APPEND_CAUSE_AND_THROW_SPEC(_mLogger, Error, "Cannot stat file", "");
        }

        _mFileLen = BitDataLen::fromBytes(static_cast<unsigned long long>(st.st_size));
    }

    /*
     * Round the requested window up to a multiple of the minimal memory
     * map block.
     */
    _mWindowLen = BitDataLen::fromBytes(bt2c::align(
        windowLen.bytes(), bt_mmap_get_offset_align_size(static_cast<int>(_mLogger.level()))));

    BT_CPPLOGD_SPEC(_mLogger, "Created memory map: file-len={:h}, window-len={:h}", _mFileLen,
                    _mWindowLen);
}

MemMap::MemMap(std::FILE& file, const std::string_view path, const Logger& parentLogger,
               const BitDataLen windowLen, const AccessPattern accessPattern)
    : MemMap {fileno(&file), path, parentLogger, windowLen, accessPattern}
{
}

ConstByteSpan MemMap::data(const BitDataLen offset, const BitDataLen len)
{
    BT_ASSERT_DBG(*len > 0);
    BT_ASSERT_DBG(!offset.hasExtraBits());
    BT_ASSERT_DBG(!len.hasExtraBits());
    BT_ASSERT_DBG(len <= _mWindowLen);
    BT_ASSERT_DBG(offset <= _mFileLen);
    BT_ASSERT_DBG(len <= _mFileLen.subDbg(offset));

    /*
     * Remap unless the current window already fully contains the
     * requested range.
     *
     * Can't overflow: both ranges are within the file (checked above
     * and by _remap()).
     */
    if (!(_mCurMmap.mapping && offset >= _mCurMmap.offset &&
          offset.addDbg(len) <= _mCurMmap.offset.addDbg(_mCurMmap.len))) {
        this->_remap(offset, len);
    }

    return makeSpan(static_cast<const std::uint8_t *>(_mCurMmap.mapping.get()) +
                        offset.subDbg(_mCurMmap.offset).bytes(),
                    static_cast<std::size_t>(len.bytes()));
}

void MemMap::_remap(const BitDataLen offset, const BitDataLen len)
{
    /* Unmap the current window first */
    _mCurMmap.mapping.reset();

    /* bt_mmap() requires a block-aligned offset: floor to the block */
    _mCurMmap.offset = offset.subDbg(BitDataLen::fromBytesDbg(
        offset.bytes() % bt_mmap_get_offset_align_size(static_cast<int>(_mLogger.level()))));

    /*
     * Map the configured window, but always large enough to contain the
     * requested range (`offset` may sit up to (the block length - 1)
     * bytes into the mapping), clamped to the end of the file.
     */
    _mCurMmap.len = std::min(_mFileLen.subDbg(_mCurMmap.offset),
                             std::max(_mWindowLen, offset.subDbg(_mCurMmap.offset).addDbg(len)));

    const auto addr =
        bt_mmap(_mCurMmap.len.bytes(), PROT_READ, MAP_PRIVATE, _mFd,
                static_cast<off_t>(_mCurMmap.offset.bytes()), static_cast<int>(_mLogger.level()));

    if (addr == MAP_FAILED) {
        BT_CPPLOGE_ERRNO_APPEND_CAUSE_AND_THROW_SPEC(_mLogger, Error, "Cannot memory-map file",
                                                     ": offset={}, len={}", _mCurMmap.offset,
                                                     _mCurMmap.len);
    }

    _mCurMmap.mapping = internal::MmapUP {addr, internal::MunmapDeleter {_mCurMmap.len}};
    BT_CPPLOGD_SPEC(_mLogger,
                    "Mapped new file window: req-offset={}, req-len={}, "
                    "map-offset={}, map-len={}, addr={}",
                    offset, len, _mCurMmap.offset, _mCurMmap.len, fmt::ptr(addr));
    this->_applyMadvise();
}

void MemMap::_applyMadvise() const noexcept
{
#ifdef POSIX_MADV_NORMAL
    const auto advice = std::invoke([this] {
        switch (_mAccessPattern) {
        case AccessPattern::Sequential:
            return POSIX_MADV_SEQUENTIAL;
        case AccessPattern::Random:
            return POSIX_MADV_RANDOM;
        default:
            return POSIX_MADV_NORMAL;
        }
    });

    /*
     * posix_madvise() is a best effort hint: on failure it returns an
     * error number (it doesn't set `errno`).
     *
     * Log it and carry on.
     */
    if (const auto ret = posix_madvise(_mCurMmap.mapping.get(), _mCurMmap.len.bytes(), advice);
        ret != 0) {
        BT_CPPLOGD_SPEC(_mLogger, "posix_madvise() failed; ignoring: ret={}, len={}", ret,
                        _mCurMmap.len);
    }
#endif
}

} /* namespace bt2c */
