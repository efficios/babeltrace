/*
 * SPDX-License-Identifier: MIT
 *
 * Copyright 2026 Philippe Proulx <pproulx@efficios.com>
 */

#ifndef BABELTRACE_CPP_COMMON_BT2C_SIMPLE_BIN_READER_HPP
#define BABELTRACE_CPP_COMMON_BT2C_SIMPLE_BIN_READER_HPP

/*!
@file

@brief
    Simple binary data reader class.

@ingroup common-cpp-bt2c

@code{.cpp}
#include "cpp-common/bt2c/simple-bin-reader.hpp"
@endcode
*/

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

/*!
@brief
    Simple, endianness-aware, sequential binary data reader.

@ingroup common-cpp-bt2c

A simple binary reader keeps a reading position within some data and
reads data items from it at that position: bytes, fixed-length integers
having the \bt_p{EndiannessV} endianness, and null-terminated strings.

Each kind of data item comes with two methods:

<table>
  <tr>
    <th>Method
    <th>Effect
  <tr>
    <td><code>read*()</code>
    <td>Returns the data item and advances the reading position past it.
  <tr>
    <td><code>peek*()</code>
    <td>Returns the data item, leaving the reading position unchanged.
</table>

The bytes/integer reading and peeking methods also have a throwing
<code>try*()</code> version, for example tryReadInt() and
tryPeekBytes(), which validates that the requested data item is within
the data of the reader. The null-terminated string methods only have a
<code>try*()</code> version, tryReadNullTerminatedStr() and
tryPeekNullTerminatedStr(), because they throw when they find no null
character.

The endianness \bt_p{EndiannessV} is a template parameter so that this
reader decodes integers with no run-time endianness branch.

A simple binary reader borrows its data: the data \em must outlive the
reader. The reading position is a property of the reader, not of the
data, therefore you may have many readers over the same data, each one
having its own position.

Except for the <code>try*()</code> methods, the reading and peeking
methods have a narrow contract: it's a precondition that the requested
bytes are within the data of the reader. When the data may be invalid,
either use hasRemainingBytes() to validate what you're about to read,
or use the <code>try*()</code> version of the method, which throws
bt2c::Error instead. The former is the better choice to validate many
data items at once, whereas the latter avoids specifying the length of
a data item twice. The returned views point directly into the data of
the reader (no copy), therefore they remain valid for as long as
it does.

The integer methods are templates. For each of the eight fixed-width
standard integer types, this class also offers four helpers,
for example:

<dl>
  <dt><code>readU*()</code>
  <dd>Same as <code>readInt&lt;std::uint*_t&gt;()</code>.

  <dt><code>peekS*()</code>
  <dd>Same as <code>peekInt&lt;std::int*_t&gt;()</code>.

  <dt><code>tryReadU*()</code>
  <dd>Same as <code>tryReadInt&lt;std::uint*_t&gt;()</code>.

  <dt><code>tryPeekS*()</code>
  <dd>Same as <code>tryPeekInt&lt;std::int*_t&gt;()</code>.
</dl>

To remain as lightweight as possible, a simple binary reader reuses
an existing logger to log when needed instead of creating a fresh one.

Use pos() to get the current reading position, and seek() or skip() to
change it.

@note
    You must use this class in libbabeltrace2 context because the
    <code>try*()</code> methods append causes to the error of the
    current thread and throw bt2c::Error on error.

@code{.cpp}
#include "cpp-common/bt2c/simple-bin-reader.hpp"
@endcode
*/
template <Endianness EndiannessV>
class SimpleBinReader final
{
public:
    /*!
    @brief
        Builds a simple binary reader over \bt_p{data}, having the
        initial reading position \bt_p{initPos} and logging
        with \bt_p{logger}.

    @param[in] data
        @parblock
        Data to read.

        Not owned: the underlying bytes must remain valid for as long as
        this reader exists.
        @endparblock
    @param[in] logger
        @parblock
        Logger to use.

        Not owned: must remain valid for as long as this reader exists.
        @endparblock
    @param[in] initPos
        Initial reading position, from the beginning of \bt_p{data}.

    @pre
        - \bt_p{initPos} is a whole number of bytes (no extra bits).
        - \bt_p{initPos} is less than or equal to the length of
          \bt_p{data}.
    */
    explicit SimpleBinReader(const ConstByteSpan data, const Logger& logger,
                             const BitDataLen initPos = BitDataLen::fromBits(0))
        : _mData {data},
          _mPos {initPos},
          _mLogger {&logger}
    {
        BT_ASSERT_DBG(!initPos.hasExtraBits());
        BT_ASSERT_DBG(initPos.bytes() <= _mData.size());
    }

    /*!
    @brief
        Current reading position.

    @returns
        Current reading position, from the beginning of what data()
        returns.
    */
    BitDataLen pos() const noexcept
    {
        return _mPos;
    }

    /*!
    @brief
        Moves the current reading position to \bt_p{pos}.

    @param[in] pos
        New reading position, from the beginning of what data() returns.

    @pre
        - \bt_p{pos} is a whole number of bytes (no extra bits).
        - \bt_p{pos} is less than or equal to the length of what data()
          returns.
    */
    void seek(const BitDataLen pos) noexcept
    {
        BT_ASSERT_DBG(!pos.hasExtraBits());
        BT_ASSERT_DBG(pos.bytes() <= _mData.size());
        _mPos = pos;
    }

    /*!
    @brief
        Advances the current reading position by \bt_p{len}.

    @param[in] len
        Quantity of data by which to advance the current reading
        position.

    @pre
        - \bt_p{len} is a whole number of bytes (no extra bits).
        - (pos()&nbsp;+&nbsp;\bt_p{len}) is less than or equal to the
          length of what data() returns.
    */
    void skip(const BitDataLen len) noexcept
    {
        BT_ASSERT_DBG(!len.hasExtraBits());
        this->seek(_mPos.addDbg(len));
    }

    /*!
    @brief
        Data of this reader.

    @returns
        @parblock
        Data of this reader, as passed at construction time.

        This reader doesn't own it: the underlying bytes must remain
        valid for as long as this reader exists.
        @endparblock
    */
    ConstByteSpan data() const noexcept
    {
        return _mData;
    }

    /*!
    @brief
        Fixed endianness with which this reader decodes integers.

    @returns
        Endianness of this reader.
    */
    static constexpr Endianness endianness() noexcept
    {
        return EndiannessV;
    }

    /*!
    @brief
        Remaining data of this reader, that is, from the current reading
        position to the end of what data() returns.

    @returns
        Length of the remaining data of this reader.

    @sa hasRemainingBytes()
    */
    BitDataLen remainingLen() const noexcept
    {
        return BitDataLen::fromBytesDbg(_mData.size()).subDbg(_mPos);
    }

    /*!
    @brief
        Returns whether or not the remaining data of this reader is at
        least \bt_p{len}.

    Use this to validate that some data item is within the data of this
    reader before calling any reading or peeking method.

    @param[in] len
        Length to check against the remaining data of this reader.

    @returns
        \c true if what remainingLen() returns is greater than or equal
        to \bt_p{len}.
    */
    bool hasRemainingBytes(const BitDataLen len) const noexcept
    {
        return len <= this->remainingLen();
    }

    /*!
    @brief
        Returns a view of the \bt_p{len} bytes at the current reading
        position, \em without advancing.

    @param[in] len
        Number of bytes of the returned view.

    @returns
        @parblock
        View of the \bt_p{len} bytes at the current reading position.

        The returned view points into the data of this reader: it
        remains valid for as long as that data does.
        @endparblock

    @pre
        - \bt_p{len} is a whole number of bytes (no extra bits).
        - <code>hasRemainingBytes(len)</code> returns \c true.

    @sa readBytes()
    */
    ConstByteSpan peekBytes(const BitDataLen len) const noexcept
    {
        BT_ASSERT_DBG(!len.hasExtraBits());
        BT_ASSERT_DBG(this->hasRemainingBytes(len));

        if (len.bits() == 0) {
            return {};
        }

        return _mData.subspan(_mPos.bytes(), len.bytes());
    }

    /*!
    @brief
        Returns a view of the \bt_p{len} bytes at the current reading
        position, advancing it past them.

    @param[in] len
        Number of bytes of the returned view.

    @returns
        @parblock
        View of the \bt_p{len} bytes at the current reading position.

        The returned view points into the data of this reader: it
        remains valid for as long as that data does.
        @endparblock

    @pre
        See peekBytes().

    @sa peekBytes()
    */
    ConstByteSpan readBytes(const BitDataLen len) noexcept
    {
        const auto view = this->peekBytes(len);

        _mPos = _mPos.addDbg(len);
        return view;
    }

    /*!
    @brief
        Like peekBytes(), but validates that the remaining data of this
        reader is at least \bt_p{len}.

    @param[in] len
        Number of bytes of the returned view.

    @returns
        @parblock
        View of the \bt_p{len} bytes at the current reading position.

        The returned view points into the data of this reader: it
        remains valid for as long as that data does.
        @endparblock

    @pre
        \bt_p{len} is a whole number of bytes (no extra bits).

    @throws Error
        The remaining data of this reader is less than \bt_p{len}, having
        logged an error and appended a cause to the error of the current
        thread.

    @sa peekBytes()
    @sa tryReadBytes()
    */
    ConstByteSpan tryPeekBytes(const BitDataLen len) const
    {
        this->_validateRemainingBytes(len);
        return this->peekBytes(len);
    }

    /*!
    @brief
        Like readBytes(), but validates that the remaining data of this
        reader is at least \bt_p{len}.

    @param[in] len
        Number of bytes of the returned view.

    @returns
        @parblock
        View of the \bt_p{len} bytes at the current reading position.

        The returned view points into the data of this reader: it
        remains valid for as long as that data does.
        @endparblock

    @pre
        \bt_p{len} is a whole number of bytes (no extra bits).

    @throws Error
        The remaining data of this reader is less than \bt_p{len}, having
        logged an error and appended a cause to the error of the current
        thread. The reading position remains unchanged.

    @sa readBytes()
    @sa tryPeekBytes()
    */
    ConstByteSpan tryReadBytes(const BitDataLen len)
    {
        this->_validateRemainingBytes(len);
        return this->readBytes(len);
    }

    /*!
    @brief
        Returns the integer of the integral type \bt_p{IntT} at the
        current reading position, decoded with \bt_p{EndiannessV},
        \em without advancing.

    @returns
        Decoded integer at the current reading position.

    @pre
        <code>hasRemainingBytes(bt2c::BitDataLen::fromBytes(sizeof(IntT)))</code>
        returns \c true.

    @sa readInt()
    */
    template <typename IntT>
    IntT peekInt() const noexcept
    {
        return readFixedLenInt<IntT, EndiannessV>(
            this->peekBytes(BitDataLen::fromBytesDbg(sizeof(IntT))).data());
    }

    /*!
    @brief
        Returns the integer of the integral type \bt_p{IntT} at the
        current reading position, decoded with the endianness of this
        reader, advancing the position past it.

    @returns
        Decoded integer at the current reading position.

    @pre
        <code>hasRemainingBytes(bt2c::BitDataLen::fromBytes(sizeof(IntT)))</code>
        returns \c true.

    @sa peekInt()
    */
    template <typename IntT>
    IntT readInt() noexcept
    {
        return readFixedLenInt<IntT, EndiannessV>(
            this->readBytes(BitDataLen::fromBytesDbg(sizeof(IntT))).data());
    }

    /*!
    @brief
        Like peekInt(), but validates that the remaining data of this
        reader is at least the size of \bt_p{IntT}.

    @returns
        Decoded integer at the current reading position.

    @throws Error
        The remaining data of this reader is less than the size of \bt_p{IntT}, having
        logged an error and appended a cause to the error of the current
        thread.

    @sa peekInt()
    @sa tryReadInt()
    */
    template <typename IntT>
    IntT tryPeekInt() const
    {
        this->_validateRemainingBytes(BitDataLen::fromBytesDbg(sizeof(IntT)));
        return this->peekInt<IntT>();
    }

    /*!
    @brief
        Like readInt(), but validates that the remaining data of this
        reader is at least the size of \bt_p{IntT}.

    @returns
        Decoded integer at the current reading position.

    @throws Error
        The remaining data of this reader is less than the size of \bt_p{IntT}, having
        logged an error and appended a cause to the error of the current
        thread. The reading position remains unchanged.

    @sa readInt()
    @sa tryPeekInt()
    */
    template <typename IntT>
    IntT tryReadInt()
    {
        this->_validateRemainingBytes(BitDataLen::fromBytesDbg(sizeof(IntT)));
        return this->readInt<IntT>();
    }

    /*!
    @brief
        Returns a view of the null-terminated string at the current
        reading position, excluding its null character,
        \em without advancing.

    @returns
        @parblock
        View of the null-terminated string at the current reading
        position, excluding its null character.

        The returned view points into the data of this reader: it
        remains valid for as long as that data does.
        @endparblock

    @throws Error
        There's no null character between the current reading position
        and the end of the data of this reader, having logged an error
        and appended a cause to the error of the current thread.

    @sa tryReadNullTerminatedStr()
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
                                                   bt2c::BitDataLen::fromBytesDbg(_mData.size()));
        }

        return std::string_view {reinterpret_cast<const char *>(begin),
                                 static_cast<std::size_t>(nul - begin)};
    }

    /*!
    @brief
        Returns a view of the null-terminated string at the current
        reading position, excluding its null character, advancing the
        position \em past the null character.

    @returns
        @parblock
        View of the null-terminated string at the current reading
        position, excluding its null character.

        The returned view points into the data of this reader: it
        remains valid for as long as that data does.
        @endparblock

    @throws Error
        There's no null character between the current reading position
        and the end of the data of this reader, having logged an error
        and appended a cause to the error of the current thread.

    @sa tryPeekNullTerminatedStr()
    */
    std::string_view tryReadNullTerminatedStr()
    {
        const auto str = this->tryPeekNullTerminatedStr();

        _mPos = _mPos.addDbg(BitDataLen::fromBytesDbg(str.size() + 1));
        return str;
    }

    /*!
    @name Fixed-width integer helpers
    @{
    */

    /*!
    @brief
        Same as <code>readInt&lt;std::uint8_t&gt;()</code>.

    @returns
        Decoded 8-bit unsigned integer at the current reading position.
    */
    std::uint8_t readU8() noexcept
    {
        return this->readInt<std::uint8_t>();
    }

    /*!
    @brief
        Same as <code>peekInt&lt;std::uint8_t&gt;()</code>.

    @returns
        Decoded 8-bit unsigned integer at the current reading position.
    */
    std::uint8_t peekU8() const noexcept
    {
        return this->peekInt<std::uint8_t>();
    }

    /*!
    @brief
        Same as <code>tryReadInt&lt;std::uint8_t&gt;()</code>.

    @returns
        Decoded 8-bit unsigned integer at the current reading position.
    */
    std::uint8_t tryReadU8()
    {
        return this->tryReadInt<std::uint8_t>();
    }

    /*!
    @brief
        Same as <code>tryPeekInt&lt;std::uint8_t&gt;()</code>.

    @returns
        Decoded 8-bit unsigned integer at the current reading position.
    */
    std::uint8_t tryPeekU8() const
    {
        return this->tryPeekInt<std::uint8_t>();
    }

    /*!
    @brief
        Same as <code>readInt&lt;std::int8_t&gt;()</code>.

    @returns
        Decoded 8-bit signed integer at the current reading position.
    */
    std::int8_t readS8() noexcept
    {
        return this->readInt<std::int8_t>();
    }

    /*!
    @brief
        Same as <code>peekInt&lt;std::int8_t&gt;()</code>.

    @returns
        Decoded 8-bit signed integer at the current reading position.
    */
    std::int8_t peekS8() const noexcept
    {
        return this->peekInt<std::int8_t>();
    }

    /*!
    @brief
        Same as <code>tryReadInt&lt;std::int8_t&gt;()</code>.

    @returns
        Decoded 8-bit signed integer at the current reading position.
    */
    std::int8_t tryReadS8()
    {
        return this->tryReadInt<std::int8_t>();
    }

    /*!
    @brief
        Same as <code>tryPeekInt&lt;std::int8_t&gt;()</code>.

    @returns
        Decoded 8-bit signed integer at the current reading position.
    */
    std::int8_t tryPeekS8() const
    {
        return this->tryPeekInt<std::int8_t>();
    }

    /*!
    @brief
        Same as <code>readInt&lt;std::uint16_t&gt;()</code>.

    @returns
        Decoded 16-bit unsigned integer at the current reading position.
    */
    std::uint16_t readU16() noexcept
    {
        return this->readInt<std::uint16_t>();
    }

    /*!
    @brief
        Same as <code>peekInt&lt;std::uint16_t&gt;()</code>.

    @returns
        Decoded 16-bit unsigned integer at the current reading position.
    */
    std::uint16_t peekU16() const noexcept
    {
        return this->peekInt<std::uint16_t>();
    }

    /*!
    @brief
        Same as <code>tryReadInt&lt;std::uint16_t&gt;()</code>.

    @returns
        Decoded 16-bit unsigned integer at the current reading position.
    */
    std::uint16_t tryReadU16()
    {
        return this->tryReadInt<std::uint16_t>();
    }

    /*!
    @brief
        Same as <code>tryPeekInt&lt;std::uint16_t&gt;()</code>.

    @returns
        Decoded 16-bit unsigned integer at the current reading position.
    */
    std::uint16_t tryPeekU16() const
    {
        return this->tryPeekInt<std::uint16_t>();
    }

    /*!
    @brief
        Same as <code>readInt&lt;std::int16_t&gt;()</code>.

    @returns
        Decoded 16-bit signed integer at the current reading position.
    */
    std::int16_t readS16() noexcept
    {
        return this->readInt<std::int16_t>();
    }

    /*!
    @brief
        Same as <code>peekInt&lt;std::int16_t&gt;()</code>.

    @returns
        Decoded 16-bit signed integer at the current reading position.
    */
    std::int16_t peekS16() const noexcept
    {
        return this->peekInt<std::int16_t>();
    }

    /*!
    @brief
        Same as <code>tryReadInt&lt;std::int16_t&gt;()</code>.

    @returns
        Decoded 16-bit signed integer at the current reading position.
    */
    std::int16_t tryReadS16()
    {
        return this->tryReadInt<std::int16_t>();
    }

    /*!
    @brief
        Same as <code>tryPeekInt&lt;std::int16_t&gt;()</code>.

    @returns
        Decoded 16-bit signed integer at the current reading position.
    */
    std::int16_t tryPeekS16() const
    {
        return this->tryPeekInt<std::int16_t>();
    }

    /*!
    @brief
        Same as <code>readInt&lt;std::uint32_t&gt;()</code>.

    @returns
        Decoded 32-bit unsigned integer at the current reading position.
    */
    std::uint32_t readU32() noexcept
    {
        return this->readInt<std::uint32_t>();
    }

    /*!
    @brief
        Same as <code>peekInt&lt;std::uint32_t&gt;()</code>.

    @returns
        Decoded 32-bit unsigned integer at the current reading position.
    */
    std::uint32_t peekU32() const noexcept
    {
        return this->peekInt<std::uint32_t>();
    }

    /*!
    @brief
        Same as <code>tryReadInt&lt;std::uint32_t&gt;()</code>.

    @returns
        Decoded 32-bit unsigned integer at the current reading position.
    */
    std::uint32_t tryReadU32()
    {
        return this->tryReadInt<std::uint32_t>();
    }

    /*!
    @brief
        Same as <code>tryPeekInt&lt;std::uint32_t&gt;()</code>.

    @returns
        Decoded 32-bit unsigned integer at the current reading position.
    */
    std::uint32_t tryPeekU32() const
    {
        return this->tryPeekInt<std::uint32_t>();
    }

    /*!
    @brief
        Same as <code>readInt&lt;std::int32_t&gt;()</code>.

    @returns
        Decoded 32-bit signed integer at the current reading position.
    */
    std::int32_t readS32() noexcept
    {
        return this->readInt<std::int32_t>();
    }

    /*!
    @brief
        Same as <code>peekInt&lt;std::int32_t&gt;()</code>.

    @returns
        Decoded 32-bit signed integer at the current reading position.
    */
    std::int32_t peekS32() const noexcept
    {
        return this->peekInt<std::int32_t>();
    }

    /*!
    @brief
        Same as <code>tryReadInt&lt;std::int32_t&gt;()</code>.

    @returns
        Decoded 32-bit signed integer at the current reading position.
    */
    std::int32_t tryReadS32()
    {
        return this->tryReadInt<std::int32_t>();
    }

    /*!
    @brief
        Same as <code>tryPeekInt&lt;std::int32_t&gt;()</code>.

    @returns
        Decoded 32-bit signed integer at the current reading position.
    */
    std::int32_t tryPeekS32() const
    {
        return this->tryPeekInt<std::int32_t>();
    }

    /*!
    @brief
        Same as <code>readInt&lt;std::uint64_t&gt;()</code>.

    @returns
        Decoded 64-bit unsigned integer at the current reading position.
    */
    std::uint64_t readU64() noexcept
    {
        return this->readInt<std::uint64_t>();
    }

    /*!
    @brief
        Same as <code>peekInt&lt;std::uint64_t&gt;()</code>.

    @returns
        Decoded 64-bit unsigned integer at the current reading position.
    */
    std::uint64_t peekU64() const noexcept
    {
        return this->peekInt<std::uint64_t>();
    }

    /*!
    @brief
        Same as <code>tryReadInt&lt;std::uint64_t&gt;()</code>.

    @returns
        Decoded 64-bit unsigned integer at the current reading position.
    */
    std::uint64_t tryReadU64()
    {
        return this->tryReadInt<std::uint64_t>();
    }

    /*!
    @brief
        Same as <code>tryPeekInt&lt;std::uint64_t&gt;()</code>.

    @returns
        Decoded 64-bit unsigned integer at the current reading position.
    */
    std::uint64_t tryPeekU64() const
    {
        return this->tryPeekInt<std::uint64_t>();
    }

    /*!
    @brief
        Same as <code>readInt&lt;std::int64_t&gt;()</code>.

    @returns
        Decoded 64-bit signed integer at the current reading position.
    */
    std::int64_t readS64() noexcept
    {
        return this->readInt<std::int64_t>();
    }

    /*!
    @brief
        Same as <code>peekInt&lt;std::int64_t&gt;()</code>.

    @returns
        Decoded 64-bit signed integer at the current reading position.
    */
    std::int64_t peekS64() const noexcept
    {
        return this->peekInt<std::int64_t>();
    }

    /*!
    @brief
        Same as <code>tryReadInt&lt;std::int64_t&gt;()</code>.

    @returns
        Decoded 64-bit signed integer at the current reading position.
    */
    std::int64_t tryReadS64()
    {
        return this->tryReadInt<std::int64_t>();
    }

    /*!
    @brief
        Same as <code>tryPeekInt&lt;std::int64_t&gt;()</code>.

    @returns
        Decoded 64-bit signed integer at the current reading position.
    */
    std::int64_t tryPeekS64() const
    {
        return this->tryPeekInt<std::int64_t>();
    }

    /*! @} */

private:
    /*
     * Validates that the remaining data of this reader is at least
     * `len`, appending a cause to the error of the current thread and
     * throwing `Error` otherwise.
     */
    void _validateRemainingBytes(const BitDataLen len) const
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
    BitDataLen _mPos;

    /* Borrowed logger */
    const Logger *_mLogger;
};

} /* namespace bt2c */

#endif /* BABELTRACE_CPP_COMMON_BT2C_SIMPLE_BIN_READER_HPP */
