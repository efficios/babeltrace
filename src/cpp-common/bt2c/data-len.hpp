/*
 * Copyright (c) 2022 Philippe Proulx <pproulx@efficios.com>
 *
 * SPDX-License-Identifier: MIT
 */

#ifndef BABELTRACE_CPP_COMMON_BT2C_DATA_LEN_HPP
#define BABELTRACE_CPP_COMMON_BT2C_DATA_LEN_HPP

/*!
@file

@brief
    Data length classes and related functions.

@ingroup common-cpp-bt2c

@code{.cpp}
#include "cpp-common/bt2c/data-len.hpp"
@endcode

This file offers two data length classes:

<dl>
  <dt>bt2c::BitDataLen
  <dd>
    A quantity of bits.

  <dt>bt2c::ByteDataLen
  <dd>
    A quantity of whole bytes.
</dl>

Both classes come with related operators.

This file also offers useful user-defined literals under the
\c bt2c::literals::datalen namespace: the bit literals (for example,
\c 64_bits and \c 8_KiBits) create bt2c::BitDataLen instances while the
byte literals (for example, \c 4_bytes and \c 588_KiBytes) create
bt2c::ByteDataLen instances, for example:

@code{.cpp}
using namespace bt2c::literals::datalen;

auto bitLen = 8_KiBits + myBitLen;

bitLen -= 64_bits;

auto byteLen = 588_KiBytes + myByteLen;

// Explicit conversion to a bit data length
bitLen += bt2c::BitDataLen::fromBytes(4_bytes);
@endcode
*/

#include <fmt/format.h>

#include "common/assert.h"

#include "exc.hpp"
#include "safe-int.hpp"

namespace bt2c {

class ByteDataLen;

/*!
@brief
    Bit data length.

A bit data length is a quantity of bits. You may also use it
for an offset which is just a number of bits from a given position.

This class can make some code clearer and safer because its
constructor is private so that you need to call BitDataLen::fromBits()
or BitDataLen::fromBytes() to create an instance.

Get the quantity in bits with bits() or operator*().

Get the quantity in bytes (floored) with bytes().

Get the number of extra bits with extraBitCount().

Check whether or not a bit data length is a power of two with
isPowOfTwo().

You may add to and subtract from a bit data length. All the comparison
operators are also implemented, also to compare with a byte data length
(bt2c::ByteDataLen), in which case they never overflow.

The operations which may overflow, that is, fromBytes() (bytes to bits
conversion), the addition, and the subtraction, throw
bt2c::OverflowError on overflow, for example:

@code{.cpp}
// Throws bt2c::OverflowError if `lenBytes × 8` doesn't fit
const auto len = bt2c::BitDataLen::fromBytes(lenBytes);
@endcode

This makes it safe to use a bit data length with untrusted data.

When an overflow would be a programming error instead (in a
\c noexcept function, for example), use fromBytesDbg(), addDbg(), and
subDbg() which only check in debug mode, like BT_ASSERT_DBG() does.

A BitDataLen instance is lightweight: it only contains an unsigned
integer. Pass and return by copy.
*/
class BitDataLen final
{
private:
    using _Bits = SafeInt<unsigned long long>;

    constexpr explicit BitDataLen(const _Bits lenBits) noexcept
        : _mLenBits {lenBits}
    {
    }

public:
    /*!
    @brief
        Builds and returns a bit data length of \bt_p{lenBits} bits.

    @param[in] lenBits
        Length of the created bit data length (bits).

    @returns
        Bit data length of \bt_p{lenBits} bits.

    @sa fromBytes()
    @sa
        The \c _bits user-defined literal under the \c bt2c::literals::datalen
        namespace.
    */
    static constexpr BitDataLen fromBits(const unsigned long long lenBits) noexcept
    {
        return BitDataLen {lenBits};
    }

    /*!
    @brief
        Builds and returns a bit data length of \bt_p{lenBytes} bytes.

    @param[in] lenBytes
        Length of the created bit data length (bytes).

    @returns
        Bit data length of \bt_p{lenBytes} bytes.

    @throws bt2c::OverflowError
        \bt_p{lenBytes}&nbsp;×&nbsp;8 doesn't fit an
        <code>unsigned long long</code>.

    @sa fromBytesDbg(unsigned long long)
    @sa fromBytes(ByteDataLen)
    @sa fromBits()
    */
    static constexpr BitDataLen fromBytes(const unsigned long long lenBytes)
    {
        return BitDataLen {_Bits {lenBytes} * 8ULL};
    }

    /*!
    @brief
        Like fromBytes(unsigned long long), but only checks in debug
        mode that \bt_p{lenBytes}&nbsp;×&nbsp;8 fits an
        <code>unsigned long long</code>.

    @param[in] lenBytes
        Length of the created bit data length (bytes).

    @returns
        Bit data length of \bt_p{lenBytes} bytes.

    @pre
        \bt_p{lenBytes}&nbsp;×&nbsp;8 fits an
        <code>unsigned long long</code>.
    */
    static constexpr BitDataLen fromBytesDbg(const unsigned long long lenBytes) noexcept
    {
        return BitDataLen::fromBits((SafeIntDbg<unsigned long long> {lenBytes} * 8ULL).val());
    }

    /*!
    @brief
        Builds and returns a bit data length equivalent to the byte
        data length \bt_p{len}.

    @param[in] len
        Byte data length to convert.

    @returns
        Bit data length of
        (<code>len.bytes()</code>&nbsp;×&nbsp;8)&nbsp;bits.

    @throws bt2c::OverflowError
        <code>len.bytes()</code>&nbsp;×&nbsp;8 doesn't fit an
        <code>unsigned long long</code>.

    @sa fromBytesDbg(ByteDataLen)
    @sa fromBytes(unsigned long long)
    @sa ByteDataLen::fromBits(BitDataLen)
    */
    static constexpr BitDataLen fromBytes(ByteDataLen len);

    /*!
    @brief
        Like fromBytes(ByteDataLen), but only checks in debug mode that
        <code>len.bytes()</code>&nbsp;×&nbsp;8 fits an
        <code>unsigned long long</code>.

    @param[in] len
        Byte data length to convert.

    @returns
        Bit data length of
        (<code>len.bytes()</code>&nbsp;×&nbsp;8)&nbsp;bits.

    @pre
        <code>len.bytes()</code>&nbsp;×&nbsp;8 fits an
        <code>unsigned long long</code>.

    @sa fromBytes(ByteDataLen)
    @sa ByteDataLen::fromBitsDbg(BitDataLen)
    */
    static constexpr BitDataLen fromBytesDbg(ByteDataLen len) noexcept;

    /*!
    @brief
        Alias of bits().

    @returns
        See bits().
    */
    constexpr unsigned long long operator*() const noexcept
    {
        return _mLenBits.val();
    }

    /*!
    @brief
        Number of bits.

    @returns
        Number of bits.
    */
    constexpr unsigned long long bits() const noexcept
    {
        return _mLenBits.val();
    }

    /*!
    @brief
        Number of bytes (floored).

    @returns
        Number of bytes (floored).
    */
    constexpr unsigned long long bytes() const noexcept
    {
        return _mLenBits.val() / 8;
    }

    /*!
    @brief
        Whether or not this bit data length is not a multiple
        of 8&nbsp;bits.

    @retval false
        This bit data length is a multiple of 8&nbsp;bits.
    @retval true
        This bit data length is \em not a multiple of 8&nbsp;bits.
    */
    constexpr bool hasExtraBits() const noexcept
    {
        return this->extraBitCount() > 0;
    }

    /*!
    @brief
        Remainder of this bit data length, in bits, divided by eight.

    @returns
        Remainder of this bit data length, in bits, divided by eight.
    */
    constexpr unsigned int extraBitCount() const noexcept
    {
        return _mLenBits.val() & 7;
    }

    /*!
    @brief
        Whether or not this bit data length, in bits, is a power of two.

    @returns
        \c true if this bit data length is a power of two.
    */
    constexpr bool isPowOfTwo() const noexcept
    {
        /* `bits - 1` wraps when `bits` is zero, but then `bits > 0` is false */
        const auto bits = _mLenBits.val();

        return ((bits & (bits - 1)) == 0) && bits > 0;
    }

    /*!
    @brief
        Returns whether or not this bit data length is equal
        to \bt_p{other}.

    @param[in] other
        Other bit data length to compare to.

    @returns
        \c true if this bit data length is equal to \bt_p{other}.
    */
    constexpr bool operator==(const BitDataLen& other) const noexcept
    {
        return _mLenBits.val() == other._mLenBits.val();
    }

    /*!
    @brief
        Returns whether or not this bit data length isn't equal
        to \bt_p{other}.

    @param[in] other
        Other bit data length to compare to.

    @returns
        \c true if this bit data length isn't equal to \bt_p{other}.
    */
    constexpr bool operator!=(const BitDataLen& other) const noexcept
    {
        return !(*this == other);
    }

    /*!
    @brief
        Returns whether or not this bit data length is less than
        \bt_p{other}.

    @param[in] other
        Other bit data length to compare to.

    @returns
        \c true if this bit data length is less than \bt_p{other}.
    */
    constexpr bool operator<(const BitDataLen& other) const noexcept
    {
        return _mLenBits.val() < other._mLenBits.val();
    }

    /*!
    @brief
        Returns whether or not this bit data length is less than or
        equal to \bt_p{other}.

    @param[in] other
        Other bit data length to compare to.

    @returns
        \c true if this bit data length is less than or equal
        to \bt_p{other}.
    */
    constexpr bool operator<=(const BitDataLen& other) const noexcept
    {
        return (*this == other) || (*this < other);
    }

    /*!
    @brief
        Returns whether or not this bit data length is greater than
        \bt_p{other}.

    @param[in] other
        Other bit data length to compare to.

    @returns
        \c true if this bit data length is greater than \bt_p{other}.
    */
    constexpr bool operator>(const BitDataLen& other) const noexcept
    {
        return !(*this <= other);
    }

    /*!
    @brief
        Returns whether or not this bit data length is greater than or
        equal to \bt_p{other}.

    @param[in] other
        Other bit data length to compare to.

    @returns
        \c true if this bit data length is greater than or equal
        to \bt_p{other}.
    */
    constexpr bool operator>=(const BitDataLen& other) const noexcept
    {
        return (*this > other) || (*this == other);
    }

    /*!
    @brief
        Returns a bit data length of
        (bits()&nbsp;+&nbsp;\bt_p{*len})&nbsp;bits, only checking in
        debug mode that it fits an <code>unsigned long long</code>.

    @param[in] len
        Quantity to add to this bit data length.

    @returns
        Bit data length of (bits()&nbsp;+&nbsp;\bt_p{*len})&nbsp;bits.

    @pre
        bits()&nbsp;+&nbsp;\bt_p{*len} fits an
        <code>unsigned long long</code>.

    @sa operator+=()
    */
    constexpr BitDataLen addDbg(const BitDataLen len) const noexcept
    {
        return BitDataLen::fromBits(
            (SafeIntDbg<unsigned long long> {this->bits()} + len.bits()).val());
    }

    /*!
    @brief
        Returns a bit data length of
        (bits()&nbsp;−&nbsp;\bt_p{*len})&nbsp;bits, only checking in
        debug mode that \bt_p{len} isn't greater than this
        bit data length.

    @param[in] len
        Quantity to subtract from this bit data length.

    @returns
        Bit data length of (bits()&nbsp;−&nbsp;\bt_p{*len})&nbsp;bits.

    @pre
        \bt_p{len} isn't greater than this bit data length.

    @sa operator-=()
    */
    constexpr BitDataLen subDbg(const BitDataLen len) const noexcept
    {
        return BitDataLen::fromBits(
            (SafeIntDbg<unsigned long long> {this->bits()} - len.bits()).val());
    }

    /*!
    @brief
        Adds \bt_p{*len} bits to this bit data length.

    @param[in] len
        Quantity to add to this bit data length.

    @returns
        <code>*this</code>

    @throws bt2c::OverflowError
        bits()&nbsp;+&nbsp;\bt_p{*len} doesn't fit an
        <code>unsigned long long</code> (this bit data length doesn't
        change).

    @sa addDbg()
    */
    constexpr BitDataLen& operator+=(const BitDataLen len)
    {
        _mLenBits += len._mLenBits;
        return *this;
    }

    /*!
    @brief
        Subtract \bt_p{*len} bits from this bit data length.

    @param[in] len
        Quantity to subtract from this bit data length.

    @returns
        <code>*this</code>

    @throws bt2c::OverflowError
        \bt_p{len} is greater than this bit data length (this bit
        data length doesn't change).

    @sa subDbg()
    */
    constexpr BitDataLen& operator-=(const BitDataLen len)
    {
        _mLenBits -= len._mLenBits;
        return *this;
    }

private:
    /* Number of bits */
    _Bits _mLenBits;
};

/*!
@brief
    Returns a bit data length of
    (\bt_p{*lenA}&nbsp;+&nbsp;\bt_p{*lenB})&nbsp;bits.

@param[in] lenA
    First term.
@param[in] lenB
    Second term.

@returns
    Bit data length of
    (\bt_p{*lenA}&nbsp;+&nbsp;\bt_p{*lenB})&nbsp;bits.

@throws bt2c::OverflowError
    \bt_p{*lenA}&nbsp;+&nbsp;\bt_p{*lenB} doesn't fit an
    <code>unsigned long long</code>.

@sa BitDataLen::addDbg()
*/
constexpr BitDataLen operator+(BitDataLen lenA, const BitDataLen lenB)
{
    return lenA += lenB;
}

/*!
@brief
    Returns a bit data length of
    (\bt_p{*lenA}&nbsp;−&nbsp;\bt_p{*lenB})&nbsp;bits.

@param[in] lenA
    Minuend.
@param[in] lenB
    Subtrahend.

@returns
    Bit data length of
    (\bt_p{*lenA}&nbsp;−&nbsp;\bt_p{*lenB})&nbsp;bits.

@throws bt2c::OverflowError
    \bt_p{lenB} is greater than \bt_p{lenA}.

@sa BitDataLen::subDbg()
*/
constexpr BitDataLen operator-(BitDataLen lenA, const BitDataLen lenB)
{
    return lenA -= lenB;
}

/*!
@brief
    Byte data length.

A byte data length is a quantity of whole bytes. You may also use it
for an offset which is just a number of bytes from a given position.

This class can make some code clearer and safer because its
constructor is private so that you need to call ByteDataLen::fromBytes()
or ByteDataLen::fromBits() to create an instance.

Get the quantity of bytes with bytes() or operator*().

Check whether or not a byte data length is a power of two with
isPowOfTwo().

You may add to and subtract from a byte data length. All the comparison
operators are also implemented, also to compare with a bit data length
(bt2c::BitDataLen), in which case they never overflow.

The operations which may overflow, that is, the addition and the
subtraction, throw bt2c::OverflowError on overflow.

fromBits() throws bt2c::ValueError when the quantity of bits to convert
isn't a multiple of 8.

When an overflow or extra bits would be a programming error instead (in
a \c noexcept function, for example), use fromBitsDbg(), addDbg(), and
subDbg() which only check in debug mode, like BT_ASSERT_DBG() does.

A ByteDataLen instance is lightweight: it only contains an unsigned
integer. Pass and return by copy.
*/
class ByteDataLen final
{
private:
    using _Bytes = SafeInt<unsigned long long>;

    constexpr explicit ByteDataLen(const _Bytes lenBytes) noexcept
        : _mLenBytes {lenBytes}
    {
    }

public:
    /*!
    @brief
        Builds and returns a byte data length of \bt_p{lenBytes} bytes.

    @param[in] lenBytes
        Length of the created byte data length (bytes).

    @returns
        Byte data length of \bt_p{lenBytes} bytes.

    @sa fromBits()
    @sa
        The \c _bytes user-defined literal under the
        \c bt2c::literals::datalen namespace.
    */
    static constexpr ByteDataLen fromBytes(const unsigned long long lenBytes) noexcept
    {
        return ByteDataLen {lenBytes};
    }

    /*!
    @brief
        Builds and returns a byte data length of \bt_p{lenBits} bits.

    @param[in] lenBits
        Length of the created byte data length (bits).

    @returns
        Byte data length of (\bt_p{lenBits}&nbsp;/&nbsp;8)&nbsp;bytes.

    @throws bt2c::ValueError
        \bt_p{lenBits} isn't a multiple of 8.

    @sa fromBitsDbg(unsigned long long)
    @sa fromBits(BitDataLen)
    @sa fromBytes()
    */
    static constexpr ByteDataLen fromBits(const unsigned long long lenBits)
    {
        if (lenBits % 8 != 0) {
            throw ValueError {
                fmt::format("Bit data length of {} bits isn't a multiple of 8 bits", lenBits)};
        }

        return ByteDataLen {lenBits / 8};
    }

    /*!
    @brief
        Like fromBits(unsigned long long), but only checks in debug
        mode that \bt_p{lenBits} is a multiple of 8.

    @param[in] lenBits
        Length of the created byte data length (bits).

    @returns
        Byte data length of (\bt_p{lenBits}&nbsp;/&nbsp;8)&nbsp;bytes.

    @pre
        \bt_p{lenBits} is a multiple of 8.
    */
    static constexpr ByteDataLen fromBitsDbg(const unsigned long long lenBits) noexcept
    {
        BT_ASSERT_DBG(lenBits % 8 == 0);
        return ByteDataLen {lenBits / 8};
    }

    /*!
    @brief
        Builds and returns a byte data length equivalent to the bit
        data length \bt_p{len}.

    @param[in] len
        Bit data length to convert.

    @returns
        Byte data length of <code>len.bytes()</code>&nbsp;bytes.

    @throws bt2c::ValueError
        \bt_p{len} has extra bits (isn't a multiple of 8&nbsp;bits).

    @sa fromBitsDbg(BitDataLen)
    @sa fromBits(unsigned long long)
    @sa BitDataLen::fromBytes(ByteDataLen)
    */
    static constexpr ByteDataLen fromBits(const BitDataLen len)
    {
        return ByteDataLen::fromBits(len.bits());
    }

    /*!
    @brief
        Like fromBits(BitDataLen), but only checks in debug mode that
        \bt_p{len} has no extra bits.

    @param[in] len
        Bit data length to convert.

    @returns
        Byte data length of <code>len.bytes()</code>&nbsp;bytes.

    @pre
        <code>len.hasExtraBits()</code> returns \c false.

    @sa fromBits(BitDataLen)
    @sa BitDataLen::fromBytesDbg(ByteDataLen)
    */
    static constexpr ByteDataLen fromBitsDbg(const BitDataLen len) noexcept
    {
        return ByteDataLen::fromBitsDbg(len.bits());
    }

    /*!
    @brief
        Alias of bytes().

    @returns
        See bytes().
    */
    constexpr unsigned long long operator*() const noexcept
    {
        return _mLenBytes.val();
    }

    /*!
    @brief
        Number of bytes.

    @returns
        Number of bytes.
    */
    constexpr unsigned long long bytes() const noexcept
    {
        return _mLenBytes.val();
    }

    /*!
    @brief
        Whether or not this byte data length, in bytes, is a power
        of two.

    @returns
        \c true if this byte data length is a power of two.
    */
    constexpr bool isPowOfTwo() const noexcept
    {
        /* `bytes - 1` wraps when `bytes` is zero, but then `bytes > 0` is false */
        const auto bytes = _mLenBytes.val();

        return ((bytes & (bytes - 1)) == 0) && bytes > 0;
    }

    /*!
    @brief
        Returns whether or not this byte data length is equal
        to \bt_p{other}.

    @param[in] other
        Other byte data length to compare to.

    @returns
        \c true if this byte data length is equal to \bt_p{other}.
    */
    constexpr bool operator==(const ByteDataLen& other) const noexcept
    {
        return _mLenBytes.val() == other._mLenBytes.val();
    }

    /*!
    @brief
        Returns whether or not this byte data length isn't equal
        to \bt_p{other}.

    @param[in] other
        Other byte data length to compare to.

    @returns
        \c true if this byte data length isn't equal to \bt_p{other}.
    */
    constexpr bool operator!=(const ByteDataLen& other) const noexcept
    {
        return !(*this == other);
    }

    /*!
    @brief
        Returns whether or not this byte data length is less than
        \bt_p{other}.

    @param[in] other
        Other byte data length to compare to.

    @returns
        \c true if this byte data length is less than \bt_p{other}.
    */
    constexpr bool operator<(const ByteDataLen& other) const noexcept
    {
        return _mLenBytes.val() < other._mLenBytes.val();
    }

    /*!
    @brief
        Returns whether or not this byte data length is less than or
        equal to \bt_p{other}.

    @param[in] other
        Other byte data length to compare to.

    @returns
        \c true if this byte data length is less than or equal
        to \bt_p{other}.
    */
    constexpr bool operator<=(const ByteDataLen& other) const noexcept
    {
        return (*this == other) || (*this < other);
    }

    /*!
    @brief
        Returns whether or not this byte data length is greater than
        \bt_p{other}.

    @param[in] other
        Other byte data length to compare to.

    @returns
        \c true if this byte data length is greater than \bt_p{other}.
    */
    constexpr bool operator>(const ByteDataLen& other) const noexcept
    {
        return !(*this <= other);
    }

    /*!
    @brief
        Returns whether or not this byte data length is greater than
        or equal to \bt_p{other}.

    @param[in] other
        Other byte data length to compare to.

    @returns
        \c true if this byte data length is greater than or equal
        to \bt_p{other}.
    */
    constexpr bool operator>=(const ByteDataLen& other) const noexcept
    {
        return (*this > other) || (*this == other);
    }

    /*!
    @brief
        Returns a byte data length of
        (bytes()&nbsp;+&nbsp;\bt_p{*len})&nbsp;bytes, only checking in
        debug mode that it fits an <code>unsigned long long</code>.

    @param[in] len
        Quantity to add to this byte data length.

    @returns
        Byte data length of (bytes()&nbsp;+&nbsp;\bt_p{*len})&nbsp;bytes.

    @pre
        bytes()&nbsp;+&nbsp;\bt_p{*len} fits an
        <code>unsigned long long</code>.

    @sa operator+=()
    */
    constexpr ByteDataLen addDbg(const ByteDataLen len) const noexcept
    {
        return ByteDataLen::fromBytes(
            (SafeIntDbg<unsigned long long> {this->bytes()} + len.bytes()).val());
    }

    /*!
    @brief
        Returns a byte data length of
        (bytes()&nbsp;−&nbsp;\bt_p{*len})&nbsp;bytes, only checking in
        debug mode that \bt_p{len} isn't greater than this
        byte data length.

    @param[in] len
        Quantity to subtract from this byte data length.

    @returns
        Byte data length of (bytes()&nbsp;−&nbsp;\bt_p{*len})&nbsp;bytes.

    @pre
        \bt_p{len} isn't greater than this byte data length.

    @sa operator-=()
    */
    constexpr ByteDataLen subDbg(const ByteDataLen len) const noexcept
    {
        return ByteDataLen::fromBytes(
            (SafeIntDbg<unsigned long long> {this->bytes()} - len.bytes()).val());
    }

    /*!
    @brief
        Adds \bt_p{*len} bytes to this byte data length.

    @param[in] len
        Quantity to add to this byte data length.

    @returns
        <code>*this</code>

    @throws bt2c::OverflowError
        bytes()&nbsp;+&nbsp;\bt_p{*len} doesn't fit an
        <code>unsigned long long</code> (this byte data length doesn't
        change).

    @sa addDbg()
    */
    constexpr ByteDataLen& operator+=(const ByteDataLen len)
    {
        _mLenBytes += len._mLenBytes;
        return *this;
    }

    /*!
    @brief
        Subtract \bt_p{*len} bytes from this byte data length.

    @param[in] len
        Quantity to subtract from this byte data length.

    @returns
        <code>*this</code>

    @throws bt2c::OverflowError
        \bt_p{len} is greater than this byte data length (this byte
        data length doesn't change).

    @sa subDbg()
    */
    constexpr ByteDataLen& operator-=(const ByteDataLen len)
    {
        _mLenBytes -= len._mLenBytes;
        return *this;
    }

private:
    /* Number of bytes */
    _Bytes _mLenBytes;
};

/*!
@brief
    Returns a byte data length of
    (\bt_p{*lenA}&nbsp;+&nbsp;\bt_p{*lenB})&nbsp;bytes.

@param[in] lenA
    First term.
@param[in] lenB
    Second term.

@returns
    Byte data length of
    (\bt_p{*lenA}&nbsp;+&nbsp;\bt_p{*lenB})&nbsp;bytes.

@throws bt2c::OverflowError
    \bt_p{*lenA}&nbsp;+&nbsp;\bt_p{*lenB} doesn't fit an
    <code>unsigned long long</code>.

@sa ByteDataLen::addDbg()
*/
constexpr ByteDataLen operator+(ByteDataLen lenA, const ByteDataLen lenB)
{
    return lenA += lenB;
}

/*!
@brief
    Returns a byte data length of
    (\bt_p{*lenA}&nbsp;−&nbsp;\bt_p{*lenB})&nbsp;bytes.

@param[in] lenA
    Minuend.
@param[in] lenB
    Subtrahend.

@returns
    Byte data length of
    (\bt_p{*lenA}&nbsp;−&nbsp;\bt_p{*lenB})&nbsp;bytes.

@throws bt2c::OverflowError
    \bt_p{lenB} is greater than \bt_p{lenA}.

@sa ByteDataLen::subDbg()
*/
constexpr ByteDataLen operator-(ByteDataLen lenA, const ByteDataLen lenB)
{
    return lenA -= lenB;
}

constexpr BitDataLen BitDataLen::fromBytes(const ByteDataLen len)
{
    return BitDataLen::fromBytes(len.bytes());
}

constexpr BitDataLen BitDataLen::fromBytesDbg(const ByteDataLen len) noexcept
{
    return BitDataLen::fromBytesDbg(len.bytes());
}

/*
 * Comparison operators between a bit data length and a byte
 * data length.
 *
 * The operators below compare in the byte domain (floored number of
 * bytes and extra bits of the bit data length) instead of converting
 * the byte data length to bits so that they never overflow.
 */

/*!
@brief
    Returns whether or not \bt_p{bitLen} is equal to \bt_p{byteLen}.

@param[in] bitLen
    Bit data length to compare.
@param[in] byteLen
    Byte data length to compare.

@returns
    \c true if \bt_p{bitLen} is equal to \bt_p{byteLen}.
*/
constexpr bool operator==(const BitDataLen bitLen, const ByteDataLen byteLen) noexcept
{
    /*
     * Equal if and only if there are no extra bits and the floored
     * number of bytes are equal.
     *
     * Written with bitwise operators instead of `&&` so that the
     * compiler emits branchless code.
     */
    return ((bitLen.bytes() ^ byteLen.bytes()) | bitLen.extraBitCount()) == 0;
}

/*!
@brief
    Returns whether or not \bt_p{bitLen} isn't equal to \bt_p{byteLen}.

@param[in] bitLen
    Bit data length to compare.
@param[in] byteLen
    Byte data length to compare.

@returns
    \c true if \bt_p{bitLen} isn't equal to \bt_p{byteLen}.
*/
constexpr bool operator!=(const BitDataLen bitLen, const ByteDataLen byteLen) noexcept
{
    return !(bitLen == byteLen);
}

/*!
@brief
    Returns whether or not \bt_p{bitLen} is less than \bt_p{byteLen}.

@param[in] bitLen
    Bit data length to compare.
@param[in] byteLen
    Byte data length to compare.

@returns
    \c true if \bt_p{bitLen} is less than \bt_p{byteLen}.
*/
constexpr bool operator<(const BitDataLen bitLen, const ByteDataLen byteLen) noexcept
{
    /* `bits < bytes × 8` if and only if `floor(bits / 8) < bytes` */
    return bitLen.bytes() < byteLen.bytes();
}

/*!
@brief
    Returns whether or not \bt_p{bitLen} is less than or equal
    to \bt_p{byteLen}.

@param[in] bitLen
    Bit data length to compare.
@param[in] byteLen
    Byte data length to compare.

@returns
    \c true if \bt_p{bitLen} is less than or equal to \bt_p{byteLen}.
*/
constexpr bool operator<=(const BitDataLen bitLen, const ByteDataLen byteLen) noexcept
{
    /*
     * `bits <= bytes × 8` if and only if `ceil(bits / 8) <= bytes`.
     *
     * bytes() is at most (2^64 − 1) / 8, so adding one can't overflow.
     */
    return bitLen.bytes() + bitLen.hasExtraBits() <= byteLen.bytes();
}

/*!
@brief
    Returns whether or not \bt_p{bitLen} is greater than \bt_p{byteLen}.

@param[in] bitLen
    Bit data length to compare.
@param[in] byteLen
    Byte data length to compare.

@returns
    \c true if \bt_p{bitLen} is greater than \bt_p{byteLen}.
*/
constexpr bool operator>(const BitDataLen bitLen, const ByteDataLen byteLen) noexcept
{
    return !(bitLen <= byteLen);
}

/*!
@brief
    Returns whether or not \bt_p{bitLen} is greater than or equal
    to \bt_p{byteLen}.

@param[in] bitLen
    Bit data length to compare.
@param[in] byteLen
    Byte data length to compare.

@returns
    \c true if \bt_p{bitLen} is greater than or equal to \bt_p{byteLen}.
*/
constexpr bool operator>=(const BitDataLen bitLen, const ByteDataLen byteLen) noexcept
{
    return !(bitLen < byteLen);
}

/*!
@brief
    Returns whether or not \bt_p{byteLen} is equal to \bt_p{bitLen}.

@param[in] byteLen
    Byte data length to compare.
@param[in] bitLen
    Bit data length to compare.

@returns
    \c true if \bt_p{byteLen} is equal to \bt_p{bitLen}.
*/
constexpr bool operator==(const ByteDataLen byteLen, const BitDataLen bitLen) noexcept
{
    return bitLen == byteLen;
}

/*!
@brief
    Returns whether or not \bt_p{byteLen} isn't equal to \bt_p{bitLen}.

@param[in] byteLen
    Byte data length to compare.
@param[in] bitLen
    Bit data length to compare.

@returns
    \c true if \bt_p{byteLen} isn't equal to \bt_p{bitLen}.
*/
constexpr bool operator!=(const ByteDataLen byteLen, const BitDataLen bitLen) noexcept
{
    return bitLen != byteLen;
}

/*!
@brief
    Returns whether or not \bt_p{byteLen} is less than \bt_p{bitLen}.

@param[in] byteLen
    Byte data length to compare.
@param[in] bitLen
    Bit data length to compare.

@returns
    \c true if \bt_p{byteLen} is less than \bt_p{bitLen}.
*/
constexpr bool operator<(const ByteDataLen byteLen, const BitDataLen bitLen) noexcept
{
    return bitLen > byteLen;
}

/*!
@brief
    Returns whether or not \bt_p{byteLen} is less than or equal
    to \bt_p{bitLen}.

@param[in] byteLen
    Byte data length to compare.
@param[in] bitLen
    Bit data length to compare.

@returns
    \c true if \bt_p{byteLen} is less than or equal to \bt_p{bitLen}.
*/
constexpr bool operator<=(const ByteDataLen byteLen, const BitDataLen bitLen) noexcept
{
    return bitLen >= byteLen;
}

/*!
@brief
    Returns whether or not \bt_p{byteLen} is greater than \bt_p{bitLen}.

@param[in] byteLen
    Byte data length to compare.
@param[in] bitLen
    Bit data length to compare.

@returns
    \c true if \bt_p{byteLen} is greater than \bt_p{bitLen}.
*/
constexpr bool operator>(const ByteDataLen byteLen, const BitDataLen bitLen) noexcept
{
    return bitLen < byteLen;
}

/*!
@brief
    Returns whether or not \bt_p{byteLen} is greater than or equal
    to \bt_p{bitLen}.

@param[in] byteLen
    Byte data length to compare.
@param[in] bitLen
    Bit data length to compare.

@returns
    \c true if \bt_p{byteLen} is greater than or equal to \bt_p{bitLen}.
*/
constexpr bool operator>=(const ByteDataLen byteLen, const BitDataLen bitLen) noexcept
{
    return bitLen <= byteLen;
}

/*!
@brief
    Data length user-defined literals.

Use this namespace to access handy data length user-defined
literals, for example:

@code{.cpp}
using namespace bt2c::literals::datalen;

const auto bufSize = 64_MiBytes + 8_KiBytes;
@endcode
*/
namespace literals::datalen {

/*!
@brief
    User-defined literal which returns a bit data length
    of \bt_p{val}&nbsp;bits.

@param[in] val
    Number of bits.

@returns
    Bit data length of \bt_p{val}&nbsp;bits.
*/
constexpr BitDataLen operator"" _bits(const unsigned long long val) noexcept
{
    return BitDataLen::fromBits(val);
}

/*!
@brief
    User-defined literal which returns a bit data length
    of \bt_p{val}&nbsp;kibibits.

@param[in] val
    Number of kibibits.

@returns
    Bit data length of \bt_p{val}&nbsp;kibibits.

@pre
    \bt_p{val}&nbsp;×&nbsp;1024 fits an <code>unsigned long long</code>.
*/
constexpr BitDataLen operator"" _KiBits(const unsigned long long val) noexcept
{
    return BitDataLen::fromBits((SafeIntDbg<unsigned long long> {val} * 1024ULL).val());
}

/*!
@brief
    User-defined literal which returns a bit data length
    of \bt_p{val}&nbsp;mibibits.

@param[in] val
    Number of mibibits.

@returns
    Bit data length of \bt_p{val}&nbsp;mibibits.

@pre
    \bt_p{val}&nbsp;×&nbsp;1024<sup>2</sup> fits an <code>unsigned long long</code>.
*/
constexpr BitDataLen operator"" _MiBits(const unsigned long long val) noexcept
{
    return BitDataLen::fromBits((SafeIntDbg<unsigned long long> {val} * (1024ULL * 1024)).val());
}

/*!
@brief
    User-defined literal which returns a bit data length
    of \bt_p{val}&nbsp;gibibits.

@param[in] val
    Number of gibibits.

@returns
    Bit data length of \bt_p{val}&nbsp;gibibits.

@pre
    \bt_p{val}&nbsp;×&nbsp;1024<sup>3</sup> fits an <code>unsigned long long</code>.
*/
constexpr BitDataLen operator"" _GiBits(const unsigned long long val) noexcept
{
    return BitDataLen::fromBits(
        (SafeIntDbg<unsigned long long> {val} * (1024ULL * 1024 * 1024)).val());
}

/*!
@brief
    User-defined literal which returns a byte data length
    of \bt_p{val}&nbsp;bytes.

@param[in] val
    Number of bytes.

@returns
    Byte data length of \bt_p{val}&nbsp;bytes.
*/
constexpr ByteDataLen operator"" _bytes(const unsigned long long val) noexcept
{
    return ByteDataLen::fromBytes(val);
}

/*!
@brief
    User-defined literal which returns a byte data length
    of \bt_p{val}&nbsp;kibibytes.

@param[in] val
    Number of kibibytes.

@returns
    Byte data length of \bt_p{val}&nbsp;kibibytes.

@pre
    \bt_p{val}&nbsp;×&nbsp;1024 fits an <code>unsigned long long</code>.
*/
constexpr ByteDataLen operator"" _KiBytes(const unsigned long long val) noexcept
{
    return ByteDataLen::fromBytes((SafeIntDbg<unsigned long long> {val} * 1024ULL).val());
}

/*!
@brief
    User-defined literal which returns a byte data length
    of \bt_p{val}&nbsp;mibibytes.

@param[in] val
    Number of mibibytes.

@returns
    Byte data length of \bt_p{val}&nbsp;mibibytes.

@pre
    \bt_p{val}&nbsp;×&nbsp;1024<sup>2</sup> fits an <code>unsigned long long</code>.
*/
constexpr ByteDataLen operator"" _MiBytes(const unsigned long long val) noexcept
{
    return ByteDataLen::fromBytes((SafeIntDbg<unsigned long long> {val} * (1024ULL * 1024)).val());
}

/*!
@brief
    User-defined literal which returns a byte data length
    of \bt_p{val}&nbsp;gibibytes.

@param[in] val
    Number of gibibytes.

@returns
    Byte data length of \bt_p{val}&nbsp;gibibytes.

@pre
    \bt_p{val}&nbsp;×&nbsp;1024<sup>3</sup> fits an <code>unsigned long long</code>.
*/
constexpr ByteDataLen operator"" _GiBytes(const unsigned long long val) noexcept
{
    return ByteDataLen::fromBytes(
        (SafeIntDbg<unsigned long long> {val} * (1024ULL * 1024 * 1024)).val());
}

} /* namespace literals::datalen */
} /* namespace bt2c */

#endif /* BABELTRACE_CPP_COMMON_BT2C_DATA_LEN_HPP */
