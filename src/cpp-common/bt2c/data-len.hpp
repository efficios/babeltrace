/*
 * Copyright (c) 2022 Philippe Proulx <pproulx@efficios.com>
 *
 * SPDX-License-Identifier: MIT
 */

#ifndef BABELTRACE_CPP_COMMON_BT2C_DATA_LEN_HPP
#define BABELTRACE_CPP_COMMON_BT2C_DATA_LEN_HPP

/*
 * DATA LENGTH CLASSES AND RELATED FUNCTIONS
 * ━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━
 * This file offers two data length classes:
 *
 * `bt2c::BitDataLen`:
 *     A quantity of bits.
 *
 * `bt2c::ByteDataLen`:
 *     A quantity of whole bytes.
 *
 * Both classes come with related operators.
 *
 * This file also offers useful user-defined literals under the
 * `bt2c::literals::datalen` namespace: the bit literals (for example,
 * `64_bits` and `8_KiBits`) create `bt2c::BitDataLen` instances while
 * the byte literals (for example, `4_bytes` and `588_KiBytes`) create
 * `bt2c::ByteDataLen` instances, for example:
 *
 *     using namespace bt2c::literals::datalen;
 *
 *     auto bitLen = 8_KiBits + myBitLen;
 *
 *     bitLen -= 64_bits;
 *
 *     auto byteLen = 588_KiBytes + myByteLen;
 *
 *     // Explicit conversion to a bit data length
 *     bitLen += bt2c::BitDataLen::fromBytes(4_bytes);
 */

#include <fmt/format.h>

#include "common/assert.h"

#include "exc.hpp"
#include "safe-int.hpp"

namespace bt2c {

class ByteDataLen;

/*
 * Bit data length.
 *
 * A bit data length is a quantity of bits. You may also use it for an
 * offset which is just a number of bits from a given position.
 *
 * This class can make some code clearer and safer because
 * its constructor is private so that you need to call
 * BitDataLen::fromBits() or BitDataLen::fromBytes() to create
 * an instance.
 *
 * Get the quantity in bits with bits() or operator*().
 *
 * Get the quantity in bytes (floored) with bytes().
 *
 * Get the number of extra bits with extraBitCount().
 *
 * Check whether or not a bit data length is a power of two
 * with isPowOfTwo().
 *
 * You may add to and subtract from a bit data length. All the
 * comparison operators are also implemented, also to compare with
 * a byte data length (`bt2c::ByteDataLen`), in which case they
 * never overflow.
 *
 * The operations which may overflow, that is, fromBytes() (bytes
 * to bits conversion), the addition, and the subtraction, throw
 * `bt2c::OverflowError` on overflow, for example:
 *
 *     // Throws bt2c::OverflowError if `lenBytes × 8` doesn't fit
 *     const auto len = bt2c::BitDataLen::fromBytes(lenBytes);
 *
 * This makes it safe to use a bit data length with untrusted data.
 *
 * When an overflow would be a programming error instead (in a
 * `noexcept` function, for example), use fromBytesDbg(), addDbg(), and
 * subDbg() which only check in debug mode, like BT_ASSERT_DBG() does.
 *
 * A `BitDataLen` instance is lightweight: it only contains an unsigned
 * integer. Pass and return by copy.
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
    /*
     * Builds and returns a bit data length of `lenBits` bits.
     *
     * See also fromBytes() and the `_bits` user-defined literal under
     * the `bt2c::literals::datalen` namespace.
     */
    static constexpr BitDataLen fromBits(const unsigned long long lenBits) noexcept
    {
        return BitDataLen {lenBits};
    }

    /*
     * Builds and returns a bit data length of `lenBytes` bytes.
     *
     * Throws `bt2c::OverflowError` if `lenBytes` × 8 doesn't fit
     * an `unsigned long long`.
     *
     * See also fromBytesDbg(unsigned long long),
     * fromBytes(ByteDataLen), and fromBits().
     */
    static constexpr BitDataLen fromBytes(const unsigned long long lenBytes)
    {
        return BitDataLen {_Bits {lenBytes} * 8ULL};
    }

    /*
     * Like fromBytes(unsigned long long), but only checks in debug mode
     * that `lenBytes` × 8 fits an `unsigned long long`.
     */
    static constexpr BitDataLen fromBytesDbg(const unsigned long long lenBytes) noexcept
    {
        return BitDataLen::fromBits((SafeIntDbg<unsigned long long> {lenBytes} * 8ULL).val());
    }

    /*
     * Builds and returns a bit data length equivalent to the byte data
     * length `len`, that is, of `len.bytes()` × 8 bits.
     *
     * Throws `bt2c::OverflowError` if `len.bytes()` × 8 doesn't fit
     * an `unsigned long long`.
     *
     * See also fromBytesDbg(ByteDataLen),
     * fromBytes(unsigned long long),
     * and ByteDataLen::fromBits(BitDataLen).
     */
    static constexpr BitDataLen fromBytes(ByteDataLen len);

    /*
     * Like fromBytes(ByteDataLen), but only checks in debug mode that
     * `len.bytes()` × 8 fits an `unsigned long long`.
     *
     * See also ByteDataLen::fromBitsDbg(BitDataLen).
     */
    static constexpr BitDataLen fromBytesDbg(ByteDataLen len) noexcept;

    /*
     * Alias of bits().
     */
    constexpr unsigned long long operator*() const noexcept
    {
        return _mLenBits.val();
    }

    /*
     * Number of bits.
     */
    constexpr unsigned long long bits() const noexcept
    {
        return _mLenBits.val();
    }

    /*
     * Number of bytes (floored).
     */
    constexpr unsigned long long bytes() const noexcept
    {
        return _mLenBits.val() / 8;
    }

    /*
     * Whether or not this bit data length is not a multiple of 8 bits.
     */
    constexpr bool hasExtraBits() const noexcept
    {
        return this->extraBitCount() > 0;
    }

    /*
     * Remainder of this bit data length, in bits, divided by eight.
     */
    constexpr unsigned int extraBitCount() const noexcept
    {
        return _mLenBits.val() & 7;
    }

    /*
     * Whether or not this bit data length, in bits, is a power of two.
     */
    constexpr bool isPowOfTwo() const noexcept
    {
        /* `bits - 1` wraps when `bits` is zero, but then `bits > 0` is false */
        const auto bits = _mLenBits.val();

        return ((bits & (bits - 1)) == 0) && bits > 0;
    }

    /*
     * Returns whether or not this bit data length is equal to `other`.
     */
    constexpr bool operator==(const BitDataLen& other) const noexcept
    {
        return _mLenBits.val() == other._mLenBits.val();
    }

    /*
     * Returns whether or not this bit data length isn't equal
     * to `other`.
     */
    constexpr bool operator!=(const BitDataLen& other) const noexcept
    {
        return !(*this == other);
    }

    /*
     * Returns whether or not this bit data length is less than `other`.
     */
    constexpr bool operator<(const BitDataLen& other) const noexcept
    {
        return _mLenBits.val() < other._mLenBits.val();
    }

    /*
     * Returns whether or not this bit data length is less than or equal
     * to `other`.
     */
    constexpr bool operator<=(const BitDataLen& other) const noexcept
    {
        return (*this == other) || (*this < other);
    }

    /*
     * Returns whether or not this bit data length is greater
     * than `other`.
     */
    constexpr bool operator>(const BitDataLen& other) const noexcept
    {
        return !(*this <= other);
    }

    /*
     * Returns whether or not this bit data length is greater than or
     * equal to `other`.
     */
    constexpr bool operator>=(const BitDataLen& other) const noexcept
    {
        return (*this > other) || (*this == other);
    }

    /*
     * Returns a bit data length of bits() + `*len` bits, only checking
     * in debug mode that it fits an `unsigned long long`.
     *
     * See also operator+=().
     */
    constexpr BitDataLen addDbg(const BitDataLen len) const noexcept
    {
        return BitDataLen::fromBits(
            (SafeIntDbg<unsigned long long> {this->bits()} + len.bits()).val());
    }

    /*
     * Returns a bit data length of bits() − `*len` bits, only checking
     * in debug mode that `len` isn't greater than this bit data length.
     *
     * See also operator-=().
     */
    constexpr BitDataLen subDbg(const BitDataLen len) const noexcept
    {
        return BitDataLen::fromBits(
            (SafeIntDbg<unsigned long long> {this->bits()} - len.bits()).val());
    }

    /*
     * Adds `*len` bits to this bit data length and returns `*this`.
     *
     * Throws `bt2c::OverflowError` if bits() + `*len` doesn't fit an
     * `unsigned long long` (this bit data length doesn't change).
     *
     * See also addDbg().
     */
    constexpr BitDataLen& operator+=(const BitDataLen len)
    {
        _mLenBits += len._mLenBits;
        return *this;
    }

    /*
     * Subtracts `*len` bits from this bit data length and
     * returns `*this`.
     *
     * Throws `bt2c::OverflowError` if `len` is greater than this bit
     * data length (this bit data length doesn't change).
     *
     * See also subDbg().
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

/*
 * Returns a bit data length of `*lenA` + `*lenB` bits.
 *
 * Throws `bt2c::OverflowError` if `*lenA` + `*lenB` doesn't fit
 * an `unsigned long long`.
 *
 * See also BitDataLen::addDbg().
 */
constexpr BitDataLen operator+(BitDataLen lenA, const BitDataLen lenB)
{
    return lenA += lenB;
}

/*
 * Returns a bit data length of `*lenA` − `*lenB` bits.
 *
 * Throws `bt2c::OverflowError` if `lenB` is greater than `lenA`.
 *
 * See also BitDataLen::subDbg().
 */
constexpr BitDataLen operator-(BitDataLen lenA, const BitDataLen lenB)
{
    return lenA -= lenB;
}

/*
 * Byte data length.
 *
 * A byte data length is a quantity of whole bytes. You may also use it
 * for an offset which is just a number of bytes from a given position.
 *
 * This class can make some code clearer and safer because
 * its constructor is private so that you need to call
 * ByteDataLen::fromBytes() or ByteDataLen::fromBits() to create
 * an instance.
 *
 * Get the quantity of bytes with bytes() or operator*().
 *
 * Check whether or not a byte data length is a power of two
 * with isPowOfTwo().
 *
 * You may add to and subtract from a byte data length. All the
 * comparison operators are also implemented, also to compare with a bit
 * data length (`bt2c::BitDataLen`), in which case they never overflow.
 *
 * The operations which may overflow, that is, the addition and the
 * subtraction, throw `bt2c::OverflowError` on overflow.
 *
 * fromBits() throws `bt2c::ValueError` when the quantity of bits to
 * convert isn't a multiple of 8.
 *
 * When an overflow or extra bits would be a programming error instead
 * (in a `noexcept` function, for example), use fromBitsDbg(),
 * addDbg(), and subDbg() which only check in debug mode, like
 * BT_ASSERT_DBG() does.
 *
 * A `ByteDataLen` instance is lightweight: it only contains an unsigned
 * integer. Pass and return by copy.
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
    /*
     * Builds and returns a byte data length of `lenBytes` bytes.
     *
     * See also fromBits() and the `_bytes` user-defined literal under
     * the `bt2c::literals::datalen` namespace.
     */
    static constexpr ByteDataLen fromBytes(const unsigned long long lenBytes) noexcept
    {
        return ByteDataLen {lenBytes};
    }

    /*
     * Builds and returns a byte data length of `lenBits` bits, that is,
     * of `lenBits` / 8 bytes.
     *
     * Throws `bt2c::ValueError` if `lenBits` isn't a multiple of 8.
     *
     * See also fromBitsDbg(unsigned long long), fromBits(BitDataLen),
     * and fromBytes().
     */
    static constexpr ByteDataLen fromBits(const unsigned long long lenBits)
    {
        if (lenBits % 8 != 0) {
            throw ValueError {
                fmt::format("Bit data length of {} bits isn't a multiple of 8 bits", lenBits)};
        }

        return ByteDataLen {lenBits / 8};
    }

    /*
     * Like fromBits(unsigned long long), but only checks in debug mode
     * that `lenBits` is a multiple of 8.
     */
    static constexpr ByteDataLen fromBitsDbg(const unsigned long long lenBits) noexcept
    {
        BT_ASSERT_DBG(lenBits % 8 == 0);
        return ByteDataLen {lenBits / 8};
    }

    /*
     * Builds and returns a byte data length equivalent to the bit data
     * length `len`, that is, of `len.bytes()` bytes.
     *
     * Throws `bt2c::ValueError` if `len` has extra bits (isn't a
     * multiple of 8 bits).
     *
     * See also fromBitsDbg(BitDataLen), fromBits(unsigned long long),
     * and BitDataLen::fromBytes(ByteDataLen).
     */
    static constexpr ByteDataLen fromBits(const BitDataLen len)
    {
        return ByteDataLen::fromBits(len.bits());
    }

    /*
     * Like fromBits(BitDataLen), but only checks in debug mode that
     * `len` has no extra bits.
     *
     * See also BitDataLen::fromBytesDbg(ByteDataLen).
     */
    static constexpr ByteDataLen fromBitsDbg(const BitDataLen len) noexcept
    {
        return ByteDataLen::fromBitsDbg(len.bits());
    }

    /*
     * Alias of bytes().
     */
    constexpr unsigned long long operator*() const noexcept
    {
        return _mLenBytes.val();
    }

    /*
     * Number of bytes.
     */
    constexpr unsigned long long bytes() const noexcept
    {
        return _mLenBytes.val();
    }

    /*
     * Whether or not this byte data length, in bytes, is a power
     * of two.
     */
    constexpr bool isPowOfTwo() const noexcept
    {
        /* `bytes - 1` wraps when `bytes` is zero, but then `bytes > 0` is false */
        const auto bytes = _mLenBytes.val();

        return ((bytes & (bytes - 1)) == 0) && bytes > 0;
    }

    /*
     * Returns whether or not this byte data length is equal to `other`.
     */
    constexpr bool operator==(const ByteDataLen& other) const noexcept
    {
        return _mLenBytes.val() == other._mLenBytes.val();
    }

    /*
     * Returns whether or not this byte data length isn't equal
     * to `other`.
     */
    constexpr bool operator!=(const ByteDataLen& other) const noexcept
    {
        return !(*this == other);
    }

    /*
     * Returns whether or not this byte data length is less
     * than `other`.
     */
    constexpr bool operator<(const ByteDataLen& other) const noexcept
    {
        return _mLenBytes.val() < other._mLenBytes.val();
    }

    /*
     * Returns whether or not this byte data length is less than or
     * equal to `other`.
     */
    constexpr bool operator<=(const ByteDataLen& other) const noexcept
    {
        return (*this == other) || (*this < other);
    }

    /*
     * Returns whether or not this byte data length is greater
     * than `other`.
     */
    constexpr bool operator>(const ByteDataLen& other) const noexcept
    {
        return !(*this <= other);
    }

    /*
     * Returns whether or not this byte data length is greater than or
     * equal to `other`.
     */
    constexpr bool operator>=(const ByteDataLen& other) const noexcept
    {
        return (*this > other) || (*this == other);
    }

    /*
     * Returns a byte data length of bytes() + `*len` bytes, only
     * checking in debug mode that it fits an `unsigned long long`.
     *
     * See also operator+=().
     */
    constexpr ByteDataLen addDbg(const ByteDataLen len) const noexcept
    {
        return ByteDataLen::fromBytes(
            (SafeIntDbg<unsigned long long> {this->bytes()} + len.bytes()).val());
    }

    /*
     * Returns a byte data length of bytes() − `*len` bytes, only
     * checking in debug mode that `len` isn't greater than this byte
     * data length.
     *
     * See also operator-=().
     */
    constexpr ByteDataLen subDbg(const ByteDataLen len) const noexcept
    {
        return ByteDataLen::fromBytes(
            (SafeIntDbg<unsigned long long> {this->bytes()} - len.bytes()).val());
    }

    /*
     * Adds `*len` bytes to this byte data length and returns `*this`.
     *
     * Throws `bt2c::OverflowError` if bytes() + `*len` doesn't fit an
     * `unsigned long long` (this byte data length doesn't change).
     *
     * See also addDbg().
     */
    constexpr ByteDataLen& operator+=(const ByteDataLen len)
    {
        _mLenBytes += len._mLenBytes;
        return *this;
    }

    /*
     * Subtracts `*len` bytes from this byte data length and
     * returns `*this`.
     *
     * Throws `bt2c::OverflowError` if `len` is greater than this byte
     * data length (this byte data length doesn't change).
     *
     * See also subDbg().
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

/*
 * Returns a byte data length of `*lenA` + `*lenB` bytes.
 *
 * Throws `bt2c::OverflowError` if `*lenA` + `*lenB` doesn't fit
 * an `unsigned long long`.
 *
 * See also ByteDataLen::addDbg().
 */
constexpr ByteDataLen operator+(ByteDataLen lenA, const ByteDataLen lenB)
{
    return lenA += lenB;
}

/*
 * Returns a byte data length of `*lenA` − `*lenB` bytes.
 *
 * Throws `bt2c::OverflowError` if `lenB` is greater than `lenA`.
 *
 * See also ByteDataLen::subDbg().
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

/*
 * Returns whether or not `bitLen` is equal to `byteLen`.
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

/*
 * Returns whether or not `bitLen` isn't equal to `byteLen`.
 */
constexpr bool operator!=(const BitDataLen bitLen, const ByteDataLen byteLen) noexcept
{
    return !(bitLen == byteLen);
}

/*
 * Returns whether or not `bitLen` is less than `byteLen`.
 */
constexpr bool operator<(const BitDataLen bitLen, const ByteDataLen byteLen) noexcept
{
    /* `bits < bytes × 8` if and only if `floor(bits / 8) < bytes` */
    return bitLen.bytes() < byteLen.bytes();
}

/*
 * Returns whether or not `bitLen` is less than or equal to `byteLen`.
 */
constexpr bool operator<=(const BitDataLen bitLen, const ByteDataLen byteLen) noexcept
{
    /*
     * `bits <= bytes × 8` if and only if `ceil(bits / 8) <= bytes`.
     *
     * bytes() is at most (2^64 − 1) / 8, so adding one can't overflow.
     */
    return bitLen.bytes() + bitLen.hasExtraBits() <= byteLen.bytes();
}

/*
 * Returns whether or not `bitLen` is greater than `byteLen`.
 */
constexpr bool operator>(const BitDataLen bitLen, const ByteDataLen byteLen) noexcept
{
    return !(bitLen <= byteLen);
}

/*
 * Returns whether or not `bitLen` is greater than or equal
 * to `byteLen`.
 */
constexpr bool operator>=(const BitDataLen bitLen, const ByteDataLen byteLen) noexcept
{
    return !(bitLen < byteLen);
}

/*
 * Returns whether or not `byteLen` is equal to `bitLen`.
 */
constexpr bool operator==(const ByteDataLen byteLen, const BitDataLen bitLen) noexcept
{
    return bitLen == byteLen;
}

/*
 * Returns whether or not `byteLen` isn't equal to `bitLen`.
 */
constexpr bool operator!=(const ByteDataLen byteLen, const BitDataLen bitLen) noexcept
{
    return bitLen != byteLen;
}

/*
 * Returns whether or not `byteLen` is less than `bitLen`.
 */
constexpr bool operator<(const ByteDataLen byteLen, const BitDataLen bitLen) noexcept
{
    return bitLen > byteLen;
}

/*
 * Returns whether or not `byteLen` is less than or equal to `bitLen`.
 */
constexpr bool operator<=(const ByteDataLen byteLen, const BitDataLen bitLen) noexcept
{
    return bitLen >= byteLen;
}

/*
 * Returns whether or not `byteLen` is greater than `bitLen`.
 */
constexpr bool operator>(const ByteDataLen byteLen, const BitDataLen bitLen) noexcept
{
    return bitLen < byteLen;
}

/*
 * Returns whether or not `byteLen` is greater than or equal
 * to `bitLen`.
 */
constexpr bool operator>=(const ByteDataLen byteLen, const BitDataLen bitLen) noexcept
{
    return bitLen <= byteLen;
}

/*
 * Data length user-defined literals.
 *
 * Use this namespace to access handy data length user-defined literals,
 * for example:
 *
 *     using namespace bt2c::literals::datalen;
 *
 *     const auto bufSize = 64_MiBytes + 8_KiBytes;
 */
namespace literals::datalen {

/*
 * User-defined literal which returns a bit data length of `val` bits.
 */
constexpr BitDataLen operator"" _bits(const unsigned long long val) noexcept
{
    return BitDataLen::fromBits(val);
}

/*
 * User-defined literal which returns a bit data length of
 * `val` kibibits.
 *
 * `val` × 1024 must fit an `unsigned long long`.
 */
constexpr BitDataLen operator"" _KiBits(const unsigned long long val) noexcept
{
    return BitDataLen::fromBits((SafeIntDbg<unsigned long long> {val} * 1024ULL).val());
}

/*
 * User-defined literal which returns a bit data length of
 * `val` mebibits.
 *
 * `val` × 1024² must fit an `unsigned long long`.
 */
constexpr BitDataLen operator"" _MiBits(const unsigned long long val) noexcept
{
    return BitDataLen::fromBits((SafeIntDbg<unsigned long long> {val} * (1024ULL * 1024)).val());
}

/*
 * User-defined literal which returns a bit data length of
 * `val` gibibits.
 *
 * `val` × 1024³ must fit an `unsigned long long`.
 */
constexpr BitDataLen operator"" _GiBits(const unsigned long long val) noexcept
{
    return BitDataLen::fromBits(
        (SafeIntDbg<unsigned long long> {val} * (1024ULL * 1024 * 1024)).val());
}

/*
 * User-defined literal which returns a byte data length of `val` bytes.
 */
constexpr ByteDataLen operator"" _bytes(const unsigned long long val) noexcept
{
    return ByteDataLen::fromBytes(val);
}

/*
 * User-defined literal which returns a byte data length of
 * `val` kibibytes.
 *
 * `val` × 1024 must fit an `unsigned long long`.
 */
constexpr ByteDataLen operator"" _KiBytes(const unsigned long long val) noexcept
{
    return ByteDataLen::fromBytes((SafeIntDbg<unsigned long long> {val} * 1024ULL).val());
}

/*
 * User-defined literal which returns a byte data length of
 * `val` mebibytes.
 *
 * `val` × 1024² must fit an `unsigned long long`.
 */
constexpr ByteDataLen operator"" _MiBytes(const unsigned long long val) noexcept
{
    return ByteDataLen::fromBytes((SafeIntDbg<unsigned long long> {val} * (1024ULL * 1024)).val());
}

/*
 * User-defined literal which returns a byte data length of
 * `val` gibibytes.
 *
 * `val` × 1024³ must fit an `unsigned long long`.
 */
constexpr ByteDataLen operator"" _GiBytes(const unsigned long long val) noexcept
{
    return ByteDataLen::fromBytes(
        (SafeIntDbg<unsigned long long> {val} * (1024ULL * 1024 * 1024)).val());
}

} /* namespace literals::datalen */
} /* namespace bt2c */

#endif /* BABELTRACE_CPP_COMMON_BT2C_DATA_LEN_HPP */
