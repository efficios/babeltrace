/*
 * Copyright (c) 2022 Philippe Proulx <pproulx@efficios.com>
 *
 * SPDX-License-Identifier: MIT
 */

#ifndef BABELTRACE_CPP_COMMON_BT2C_ENDIAN_HPP
#define BABELTRACE_CPP_COMMON_BT2C_ENDIAN_HPP

/*
 * C++ ENDIANNESS CONVERSION FUNCTIONS
 * ━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━
 * This file offers overloads of bt2c::littleEndianToNative() and
 * bt2c::bigEndianToNative() to deal with the endianness of standard
 * integer sizes, as well as the `bt2c::Endianness` enumerators and the
 * `bt2c::nativeEndianness` constant to know the endianness of the host.
 *
 * You may use them as such:
 *
 *     template <typename IntT>
 *     IntT fromBe(const IntT val) noexcept
 *     {
 *         return bt2c::bigEndianToNative(val);
 *     }
 */

#include <cstdint>

#include "compat/endian.h" /* IWYU pragma: keep  */

namespace bt2c {

/*
 * Endianness.
 */
enum class Endianness
{
    /* Little-endian */
    Little,

    /* Big-endian */
    Big,
};

/* Endianness of the host */
constexpr auto nativeEndianness =
#if BYTE_ORDER == LITTLE_ENDIAN
    Endianness::Little;
#else
    Endianness::Big;
#endif

/*
 * Returns `val`.
 */
inline std::uint8_t littleEndianToNative(const std::uint8_t val) noexcept
{
    return val;
}

/*
 * Returns `val`.
 */
inline std::uint8_t bigEndianToNative(const std::uint8_t val) noexcept
{
    return val;
}

/*
 * Returns `val`.
 */
inline std::int8_t littleEndianToNative(const std::int8_t val) noexcept
{
    return val;
}

/*
 * Returns `val`.
 */
inline std::int8_t bigEndianToNative(const std::int8_t val) noexcept
{
    return val;
}

/*
 * Returns the native version of the little-endian `val`.
 */
inline std::uint16_t littleEndianToNative(const std::uint16_t val) noexcept
{
    return static_cast<std::uint16_t>(le16toh(val));
}

inline std::uint16_t bigEndianToNative(const std::uint16_t val) noexcept
{
    return static_cast<std::uint16_t>(be16toh(val));
}

/*
 * Returns the native version of the little-endian `val`.
 */
inline std::int16_t littleEndianToNative(const std::int16_t val) noexcept
{
    return static_cast<std::int16_t>(littleEndianToNative(static_cast<std::uint16_t>(val)));
}

/*
 * Returns the native version of the big-endian `val`.
 */
inline std::int16_t bigEndianToNative(const std::int16_t val) noexcept
{
    return static_cast<std::int16_t>(bigEndianToNative(static_cast<std::uint16_t>(val)));
}

/*
 * Returns the native version of the little-endian `val`.
 */
inline std::uint32_t littleEndianToNative(const std::uint32_t val) noexcept
{
    return static_cast<std::uint32_t>(le32toh(val));
}

/*
 * Returns the native version of the big-endian `val`.
 */
inline std::uint32_t bigEndianToNative(const std::uint32_t val) noexcept
{
    return static_cast<std::uint32_t>(be32toh(val));
}

/*
 * Returns the native version of the little-endian `val`.
 */
inline std::int32_t littleEndianToNative(const std::int32_t val) noexcept
{
    return static_cast<std::int32_t>(littleEndianToNative(static_cast<std::uint32_t>(val)));
}

/*
 * Returns the native version of the big-endian `val`.
 */
inline std::int32_t bigEndianToNative(const std::int32_t val) noexcept
{
    return static_cast<std::int32_t>(bigEndianToNative(static_cast<std::uint32_t>(val)));
}

/*
 * Returns the native version of the little-endian `val`.
 */
inline std::uint64_t littleEndianToNative(const std::uint64_t val) noexcept
{
    return static_cast<std::uint64_t>(le64toh(val));
}

/*
 * Returns the native version of the big-endian `val`.
 */
inline std::uint64_t bigEndianToNative(const std::uint64_t val) noexcept
{
    return static_cast<std::uint64_t>(be64toh(val));
}

/*
 * Returns the native version of the little-endian `val`.
 */
inline std::int64_t littleEndianToNative(const std::int64_t val) noexcept
{
    return static_cast<std::int64_t>(littleEndianToNative(static_cast<std::uint64_t>(val)));
}

/*
 * Returns the native version of the big-endian `val`.
 */
inline std::int64_t bigEndianToNative(const std::int64_t val) noexcept
{
    return static_cast<std::int64_t>(bigEndianToNative(static_cast<std::uint64_t>(val)));
}

} /* namespace bt2c */

#endif /* BABELTRACE_CPP_COMMON_BT2C_ENDIAN_HPP */
