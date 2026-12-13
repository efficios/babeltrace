/*
 * Copyright (c) 2022 Philippe Proulx <pproulx@efficios.com>
 *
 * SPDX-License-Identifier: MIT
 */

#ifndef BABELTRACE_CPP_COMMON_BT2C_READ_FIXED_LEN_INT_HPP
#define BABELTRACE_CPP_COMMON_BT2C_READ_FIXED_LEN_INT_HPP

/*
 * FIXED-LENGTH INTEGER READING FUNCTION TEMPLATES
 * ━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━
 * The function templates of this file read a fixed-length integer of
 * any standard size, signedness, and byte order from a byte buffer.
 * They use std::memcpy() with the size of their template parameter.
 *
 * Those functions are optimal with compiler optimization. For example,
 * with GCC 14.2 with the `-O2` level on a little-endian system,
 *
 *     bt2c::readFixedLenIntBe<unsigned int>(someBuf);
 *
 * becomes
 *
 *     movl    (%rdi), %eax
 *     bswap   %eax
 */

#include <cstdint>
#include <cstring>
#include <type_traits>

#include "endian.hpp"

namespace bt2c {

/*
 * Reads a fixed-length integer of unknown byte order into a value of
 * integral type `IntT` from the buffer `buf` and returns it.
 *
 * `buf` must have at least `sizeof(IntT)` bytes available.
 */
template <typename IntT>
IntT readFixedLenInt(const std::uint8_t * const buf)
{
    static_assert(std::is_integral_v<IntT>, "`IntT` is an integral type.");

    IntT val;

    std::memcpy(&val, buf, sizeof(val));
    return val;
}

/*
 * Reads a fixed-length little-endian integer into a value of integral
 * type `IntT` from the buffer `buf` and returns it.
 *
 * `buf` must have at least `sizeof(IntT)` bytes available.
 */
template <typename IntT>
IntT readFixedLenIntLe(const std::uint8_t * const buf)
{
    return littleEndianToNative(readFixedLenInt<IntT>(buf));
}

/*
 * Reads a fixed-length big-endian integer into a value of integral type
 * `IntT` from the buffer `buf` and returns it.
 *
 * `buf` must have at least `sizeof(IntT)` bytes available.
 */
template <typename IntT>
IntT readFixedLenIntBe(const std::uint8_t * const buf)
{
    return bigEndianToNative(readFixedLenInt<IntT>(buf));
}

/*
 * Reads a fixed-length integer having the endianness `EndiannessV` into
 * a value of integral type `IntT` from the buffer `buf` and returns it.
 *
 * This function template calls readFixedLenIntLe() or
 * readFixedLenIntBe(), depending on `EndiannessV`.
 *
 * `buf` must have at least `sizeof(IntT)` bytes available.
 */
template <typename IntT, Endianness EndiannessV>
IntT readFixedLenInt(const std::uint8_t * const buf)
{
    if constexpr (EndiannessV == Endianness::Little) {
        return readFixedLenIntLe<IntT>(buf);
    } else {
        return readFixedLenIntBe<IntT>(buf);
    }
}

} /* namespace bt2c */

#endif /* BABELTRACE_CPP_COMMON_BT2C_READ_FIXED_LEN_INT_HPP */
