/*
 * SPDX-License-Identifier: MIT
 *
 * Copyright 2026 Philippe Proulx <pproulx@efficios.com>
 */

#ifndef BABELTRACE_CPP_COMMON_BT2C_SIMPLE_BIN_READER_HPP
#define BABELTRACE_CPP_COMMON_BT2C_SIMPLE_BIN_READER_HPP

#include <algorithm>
#include <cstdint>
#include <string_view>

#include "logging.hpp"

#include "common/assert.h"

#include "aliases.hpp"
#include "data-len.hpp"
#include "endian.hpp"
#include "exc.hpp"
#include "fmt.hpp" /* IWYU pragma: keep */
#include "read-fixed-len-int.hpp"

namespace bt2c {

/*
 * Simple, endianness-aware, sequential binary data reader.
 *
 * A simple binary reader keeps a reading position within some data
 * and reads data items (bytes, fixed-length integers having the
 * `EndiannessV` endianness, and null-terminated strings) from it at
 * that position.
 *
 * Each kind of data item comes with two methods:
 *
 * read*():
 *     Returns the data item and advances the reading position past it.
 *
 * peek*():
 *     Returns the data item, leaving the reading position unchanged.
 *
 * The bytes/integer reading and peeking methods also have a throwing
 * try*() version, for example tryReadInt() and tryPeekBytes(), which
 * validates that the requested data item is within the data of the
 * reader. The null-terminated string methods only have a try*()
 * version, tryReadNullTerminatedStr() and tryPeekNullTerminatedStr(),
 * because they throw when they find no null character.
 *
 * The endianness `EndiannessV` is a template parameter so that this
 * reader decodes integers with no run-time endianness branch.
 *
 * A simple binary reader borrows its data: the data _must_ outlive the
 * reader. The reading position is a property of the reader, not of the
 * data, therefore you may have many readers over the same data, each
 * one having its own position.
 *
 * Except for the try*() methods, the reading and peeking methods have
 * a narrow contract: it's a precondition that the requested bytes are
 * within the data of the reader. When the data may be invalid, either
 * use hasRemainingBytes() to validate what you're about to read, or use
 * the try*() version of the method, which throws `bt2c::Error` instead.
 * The former is the better choice to validate many data items at once,
 * whereas the latter avoids specifying the length of a data item twice.
 * The returned views point directly into the data of the reader (no
 * copy), therefore they remain valid for as long as it does.
 *
 * The integer methods are templates. For each of the eight fixed-width
 * standard integer types, this class also offers four helpers,
 * for example:
 *
 * readU*():
 *     Same as readInt<std::uint*_t>().
 *
 * peekS*():
 *     Same as peekInt<std::int*_t>().
 *
 * tryReadU*():
 *     Same as tryReadInt<std::uint*_t>().
 *
 * tryPeekS*():
 *     Same as tryPeekInt<std::int*_t>().
 *
 * To remain as lightweight as possible, a simple binary reader
 * reuses an existing logger to log when needed instead of creating a
 * fresh one.
 *
 * Use pos() to get the current reading position, and seek() or skip()
 * to change it.
 *
 * NOTE: You must use this class in libbabeltrace2 context because the
 * try*() methods append causes to the error of the current thread and
 * throw `bt2c::Error` on error.
 */
template <Endianness EndiannessV>
class SimpleBinReader final
{
public:
    /*
     * Builds a simple binary reader over `data`, having the initial
     * reading position `initPos` (from the beginning of `data`) and
     * logging with `logger`.
     *
     * This reader doesn't own `data` and `logger`: the underlying
     * bytes and the logger must remain valid for as long as this
     * reader exists.
     *
     * `initPos` must be less than or equal to the length of `data`.
     */
    explicit SimpleBinReader(const ConstByteSpan data, const Logger& logger,
                             const ByteDataLen initPos = ByteDataLen::fromBytes(0))
        : _mData {data},
          _mPos {initPos},
          _mLogger {&logger}
    {
        BT_ASSERT_DBG(initPos.bytes() <= _mData.size());
    }

    /*
     * Current reading position, from the beginning of what
     * data() returns.
     */
    ByteDataLen pos() const noexcept
    {
        return _mPos;
    }

    /*
     * Moves the current reading position to `pos`, from the beginning
     * of what data() returns.
     *
     * `pos` must be less than or equal to the length of what
     * data() returns.
     */
    void seek(const ByteDataLen pos) noexcept
    {
        BT_ASSERT_DBG(pos.bytes() <= _mData.size());
        _mPos = pos;
    }

    /*
     * Advances the current reading position by `len`.
     *
     * The sum of what pos() returns and `len` must be less than or
     * equal to the length of what data() returns.
     */
    void skip(const ByteDataLen len) noexcept
    {
        this->seek(_mPos.addDbg(len));
    }

    /*
     * Data of this reader, as passed at construction time.
     *
     * This reader doesn't own it: the underlying bytes must remain
     * valid for as long as this reader exists.
     */
    ConstByteSpan data() const noexcept
    {
        return _mData;
    }

    /*
     * Fixed endianness with which this reader decodes integers.
     */
    static constexpr Endianness endianness() noexcept
    {
        return EndiannessV;
    }

    /*
     * Length of the remaining data of this reader, that is, from the
     * current reading position to the end of what data() returns.
     *
     * See also hasRemainingBytes().
     */
    ByteDataLen remainingLen() const noexcept
    {
        return ByteDataLen::fromBytes(_mData.size()).subDbg(_mPos);
    }

    /*
     * Returns whether or not the remaining data of this reader is at
     * least `len`, that is, whether or not what remainingLen() returns
     * is greater than or equal to `len`.
     *
     * Use this to validate that some data item is within the data of
     * this reader before calling any reading or peeking method.
     */
    bool hasRemainingBytes(const ByteDataLen len) const noexcept
    {
        return len <= this->remainingLen();
    }

    /*
     * Returns a view of the `len` bytes at the current reading
     * position, _without_ advancing.
     *
     * The returned view points into the data of this reader: it remains
     * valid for as long as that data does.
     *
     * `hasRemainingBytes(len)` must return true.
     *
     * See also readBytes().
     */
    ConstByteSpan peekBytes(const ByteDataLen len) const noexcept
    {
        BT_ASSERT_DBG(this->hasRemainingBytes(len));

        if (len.bytes() == 0) {
            return {};
        }

        return _mData.subspan(_mPos.bytes(), len.bytes());
    }

    /*
     * Returns a view of the `len` bytes at the current reading
     * position, advancing it past them.
     *
     * The returned view points into the data of this reader: it remains
     * valid for as long as that data does.
     *
     * Same precondition as peekBytes().
     */
    ConstByteSpan readBytes(const ByteDataLen len) noexcept
    {
        const auto view = this->peekBytes(len);

        _mPos = _mPos.addDbg(len);
        return view;
    }

    /*
     * Like peekBytes(), but validates that the remaining data of this
     * reader is at least `len`.
     *
     * The returned view points into the data of this reader: it remains
     * valid for as long as that data does.
     *
     * Throws `Error`, having logged an error and appended a cause to
     * the error of the current thread, if the remaining data of this
     * reader is less than `len`.
     *
     * See also tryReadBytes().
     */
    ConstByteSpan tryPeekBytes(const ByteDataLen len) const
    {
        this->_validateRemainingBytes(len);
        return this->peekBytes(len);
    }

    /*
     * Like readBytes(), but validates that the remaining data of this
     * reader is at least `len`.
     *
     * The returned view points into the data of this reader: it remains
     * valid for as long as that data does.
     *
     * Throws `Error`, having logged an error and appended a cause to
     * the error of the current thread, if the remaining data of this
     * reader is less than `len`. The reading position remains unchanged
     * in that case.
     *
     * See also tryPeekBytes().
     */
    ConstByteSpan tryReadBytes(const ByteDataLen len)
    {
        this->_validateRemainingBytes(len);
        return this->readBytes(len);
    }

    /*
     * Returns the integer of the integral type `IntT` at the
     * current reading position, decoded with `EndiannessV`,
     * _without_ advancing.
     *
     * `hasRemainingBytes(bt2c::ByteDataLen::fromBytes(sizeof(IntT)))`
     * must return true.
     *
     * See also readInt().
     */
    template <typename IntT>
    IntT peekInt() const noexcept
    {
        return readFixedLenInt<IntT, EndiannessV>(
            this->peekBytes(ByteDataLen::fromBytes(sizeof(IntT))).data());
    }

    /*
     * Returns the integer of the integral type `IntT` at the current
     * reading position, decoded with the endianness of this reader,
     * advancing the position past it.
     *
     * `hasRemainingBytes(bt2c::ByteDataLen::fromBytes(sizeof(IntT)))`
     * must return true.
     *
     * See also peekInt().
     */
    template <typename IntT>
    IntT readInt() noexcept
    {
        return readFixedLenInt<IntT, EndiannessV>(
            this->readBytes(ByteDataLen::fromBytes(sizeof(IntT))).data());
    }

    /*
     * Like peekInt(), but validates that the remaining data of this
     * reader is at least the size of `IntT`.
     *
     * Throws `Error`, having logged an error and appended a cause to
     * the error of the current thread, if the remaining data of this
     * reader is less than the size of `IntT`.
     *
     * See also tryReadInt().
     */
    template <typename IntT>
    IntT tryPeekInt() const
    {
        this->_validateRemainingBytes(ByteDataLen::fromBytes(sizeof(IntT)));
        return this->peekInt<IntT>();
    }

    /*
     * Like readInt(), but validates that the remaining data of this
     * reader is at least the size of `IntT`.
     *
     * Throws `Error`, having logged an error and appended a cause to
     * the error of the current thread, if the remaining data of this
     * reader is less than the size of `IntT`. The reading position
     * remains unchanged in that case.
     *
     * See also tryPeekInt().
     */
    template <typename IntT>
    IntT tryReadInt()
    {
        this->_validateRemainingBytes(ByteDataLen::fromBytes(sizeof(IntT)));
        return this->readInt<IntT>();
    }

    /*
     * Returns a view of the null-terminated string at the
     * current reading position, excluding its null character,
     * _without_ advancing.
     *
     * The returned view points into the data of this reader: it remains
     * valid for as long as that data does.
     *
     * Throws `Error`, having logged an error and appended a cause to
     * the error of the current thread, if there's no null character
     * between the current reading position and the end of the data of
     * this reader.
     *
     * See also tryReadNullTerminatedStr().
     */
    std::string_view tryPeekNullTerminatedStr() const
    {
        /* Locate the null char. from the current position onwards */
        const auto begin = _mData.data() + _mPos.bytes();
        const auto end = _mData.data() + _mData.size();
        const auto nul = std::find(begin, end, std::uint8_t {0});

        if (nul == end) {
            BT_CPPLOGE_APPEND_CAUSE_AND_THROW_SPEC(*_mLogger, Error,
                                                   "No null terminator found while reading a "
                                                   "null-terminated string: "
                                                   "offset={}, len={}",
                                                   _mPos,
                                                   bt2c::ByteDataLen::fromBytes(_mData.size()));
        }

        return std::string_view {reinterpret_cast<const char *>(begin),
                                 static_cast<std::size_t>(nul - begin)};
    }

    /*
     * Returns a view of the null-terminated string at the current
     * reading position, excluding its null character, advancing the
     * position _past_ the null character.
     *
     * The returned view points into the data of this reader: it remains
     * valid for as long as that data does.
     *
     * Throws `Error`, having logged an error and appended a cause to
     * the error of the current thread, if there's no null character
     * between the current reading position and the end of the data of
     * this reader.
     *
     * See also tryPeekNullTerminatedStr().
     */
    std::string_view tryReadNullTerminatedStr()
    {
        const auto str = this->tryPeekNullTerminatedStr();

        _mPos = _mPos.addDbg(ByteDataLen::fromBytes(str.size() + 1));
        return str;
    }

    /*
     * Same as readInt<std::uint8_t>().
     */
    std::uint8_t readU8() noexcept
    {
        return this->readInt<std::uint8_t>();
    }

    /*
     * Same as peekInt<std::uint8_t>().
     */
    std::uint8_t peekU8() const noexcept
    {
        return this->peekInt<std::uint8_t>();
    }

    /*
     * Same as tryReadInt<std::uint8_t>().
     */
    std::uint8_t tryReadU8()
    {
        return this->tryReadInt<std::uint8_t>();
    }

    /*
     * Same as tryPeekInt<std::uint8_t>().
     */
    std::uint8_t tryPeekU8() const
    {
        return this->tryPeekInt<std::uint8_t>();
    }

    /*
     * Same as readInt<std::int8_t>().
     */
    std::int8_t readS8() noexcept
    {
        return this->readInt<std::int8_t>();
    }

    /*
     * Same as peekInt<std::int8_t>().
     */
    std::int8_t peekS8() const noexcept
    {
        return this->peekInt<std::int8_t>();
    }

    /*
     * Same as tryReadInt<std::int8_t>().
     */
    std::int8_t tryReadS8()
    {
        return this->tryReadInt<std::int8_t>();
    }

    /*
     * Same as tryPeekInt<std::int8_t>().
     */
    std::int8_t tryPeekS8() const
    {
        return this->tryPeekInt<std::int8_t>();
    }

    /*
     * Same as readInt<std::uint16_t>().
     */
    std::uint16_t readU16() noexcept
    {
        return this->readInt<std::uint16_t>();
    }

    /*
     * Same as peekInt<std::uint16_t>().
     */
    std::uint16_t peekU16() const noexcept
    {
        return this->peekInt<std::uint16_t>();
    }

    /*
     * Same as tryReadInt<std::uint16_t>().
     */
    std::uint16_t tryReadU16()
    {
        return this->tryReadInt<std::uint16_t>();
    }

    /*
     * Same as tryPeekInt<std::uint16_t>().
     */
    std::uint16_t tryPeekU16() const
    {
        return this->tryPeekInt<std::uint16_t>();
    }

    /*
     * Same as readInt<std::int16_t>().
     */
    std::int16_t readS16() noexcept
    {
        return this->readInt<std::int16_t>();
    }

    /*
     * Same as peekInt<std::int16_t>().
     */
    std::int16_t peekS16() const noexcept
    {
        return this->peekInt<std::int16_t>();
    }

    /*
     * Same as tryReadInt<std::int16_t>().
     */
    std::int16_t tryReadS16()
    {
        return this->tryReadInt<std::int16_t>();
    }

    /*
     * Same as tryPeekInt<std::int16_t>().
     */
    std::int16_t tryPeekS16() const
    {
        return this->tryPeekInt<std::int16_t>();
    }

    /*
     * Same as readInt<std::uint32_t>().
     */
    std::uint32_t readU32() noexcept
    {
        return this->readInt<std::uint32_t>();
    }

    /*
     * Same as peekInt<std::uint32_t>().
     */
    std::uint32_t peekU32() const noexcept
    {
        return this->peekInt<std::uint32_t>();
    }

    /*
     * Same as tryReadInt<std::uint32_t>().
     */
    std::uint32_t tryReadU32()
    {
        return this->tryReadInt<std::uint32_t>();
    }

    /*
     * Same as tryPeekInt<std::uint32_t>().
     */
    std::uint32_t tryPeekU32() const
    {
        return this->tryPeekInt<std::uint32_t>();
    }

    /*
     * Same as readInt<std::int32_t>().
     */
    std::int32_t readS32() noexcept
    {
        return this->readInt<std::int32_t>();
    }

    /*
     * Same as peekInt<std::int32_t>().
     */
    std::int32_t peekS32() const noexcept
    {
        return this->peekInt<std::int32_t>();
    }

    /*
     * Same as tryReadInt<std::int32_t>().
     */
    std::int32_t tryReadS32()
    {
        return this->tryReadInt<std::int32_t>();
    }

    /*
     * Same as tryPeekInt<std::int32_t>().
     */
    std::int32_t tryPeekS32() const
    {
        return this->tryPeekInt<std::int32_t>();
    }

    /*
     * Same as readInt<std::uint64_t>().
     */
    std::uint64_t readU64() noexcept
    {
        return this->readInt<std::uint64_t>();
    }

    /*
     * Same as peekInt<std::uint64_t>().
     */
    std::uint64_t peekU64() const noexcept
    {
        return this->peekInt<std::uint64_t>();
    }

    /*
     * Same as tryReadInt<std::uint64_t>().
     */
    std::uint64_t tryReadU64()
    {
        return this->tryReadInt<std::uint64_t>();
    }

    /*
     * Same as tryPeekInt<std::uint64_t>().
     */
    std::uint64_t tryPeekU64() const
    {
        return this->tryPeekInt<std::uint64_t>();
    }

    /*
     * Same as readInt<std::int64_t>().
     */
    std::int64_t readS64() noexcept
    {
        return this->readInt<std::int64_t>();
    }

    /*
     * Same as peekInt<std::int64_t>().
     */
    std::int64_t peekS64() const noexcept
    {
        return this->peekInt<std::int64_t>();
    }

    /*
     * Same as tryReadInt<std::int64_t>().
     */
    std::int64_t tryReadS64()
    {
        return this->tryReadInt<std::int64_t>();
    }

    /*
     * Same as tryPeekInt<std::int64_t>().
     */
    std::int64_t tryPeekS64() const
    {
        return this->tryPeekInt<std::int64_t>();
    }

private:
    /*
     * Validates that the remaining data of this reader is at least
     * `len`, appending a cause to the error of the current thread and
     * throwing `Error` otherwise.
     */
    void _validateRemainingBytes(const ByteDataLen len) const
    {
        if (!this->hasRemainingBytes(len)) {
            BT_CPPLOGE_APPEND_CAUSE_AND_THROW_SPEC(
                *_mLogger, Error,
                "Not enough remaining data: offset={}, remaining-len={}, requested-len={}", _mPos,
                this->remainingLen(), len);
        }
    }

    /* Borrowed data (not owned) */
    ConstByteSpan _mData;

    /* Current reading position within `_mData` */
    ByteDataLen _mPos;

    /* Borrowed logger */
    const Logger *_mLogger;
};

} /* namespace bt2c */

#endif /* BABELTRACE_CPP_COMMON_BT2C_SIMPLE_BIN_READER_HPP */
