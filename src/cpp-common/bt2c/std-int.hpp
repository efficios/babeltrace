/*
 * Copyright (c) 2022 Philippe Proulx <pproulx@efficios.com>
 *
 * SPDX-License-Identifier: MIT
 */

#ifndef BABELTRACE_CPP_COMMON_BT2C_STD_INT_HPP
#define BABELTRACE_CPP_COMMON_BT2C_STD_INT_HPP

/*
 * STANDARD INTEGER TYPES
 * ━━━━━━━━━━━━━━━━━━━━━━
 * This file offers both the `bt2c::Signedness` enumerators and the
 * `bt2c::StdIntT` alias template.
 */

#include <cstdint>

namespace bt2c {

/*
 * Integer signedness.
 */
enum class Signedness
{
    /* Unsigned */
    Unsigned,

    /* Signed */
    Signed,
};

namespace internal {

template <std::size_t LenBitsV, Signedness SignednessV>
struct StdIntTBase;

template <>
struct StdIntTBase<8, Signedness::Signed>
{
    using Type = std::int8_t;
};

template <>
struct StdIntTBase<8, Signedness::Unsigned>
{
    using Type = std::uint8_t;
};

template <>
struct StdIntTBase<16, Signedness::Signed>
{
    using Type = std::int16_t;
};

template <>
struct StdIntTBase<16, Signedness::Unsigned>
{
    using Type = std::uint16_t;
};

template <>
struct StdIntTBase<32, Signedness::Signed>
{
    using Type = std::int32_t;
};

template <>
struct StdIntTBase<32, Signedness::Unsigned>
{
    using Type = std::uint32_t;
};

template <>
struct StdIntTBase<64, Signedness::Signed>
{
    using Type = std::int64_t;
};

template <>
struct StdIntTBase<64, Signedness::Unsigned>
{
    using Type = std::uint64_t;
};

} /* namespace internal */

/*
 * Standard fixed-length integer type of length `LenBitsV`
 * and signedness `SignednessV` (`Signedness::Unsigned`
 * or `Signedness::Signed`).
 *
 * Equivalence table:
 *
 * ╔═══════════════════════════════════════════════╤═══════════════╗
 * ║ With bt2c::StdIntT                            │ Standard type ║
 * ╠═══════════════════════════════════════════════╪═══════════════╣
 * ║ bt2c::StdIntT<8, bt2c::Signedness::Unsigned>  │ std::uint8_t  ║
 * ║ bt2c::StdIntT<16, bt2c::Signedness::Unsigned> │ std::uint16_t ║
 * ║ bt2c::StdIntT<32, bt2c::Signedness::Unsigned> │ std::uint32_t ║
 * ║ bt2c::StdIntT<64, bt2c::Signedness::Unsigned> │ std::uint64_t ║
 * ║ bt2c::StdIntT<8, bt2c::Signedness::Signed>    │ std::int8_t   ║
 * ║ bt2c::StdIntT<16, bt2c::Signedness::Signed>   │ std::int16_t  ║
 * ║ bt2c::StdIntT<32, bt2c::Signedness::Signed>   │ std::int32_t  ║
 * ║ bt2c::StdIntT<64, bt2c::Signedness::Signed>   │ std::int64_t  ║
 * ╚═══════════════════════════════════════════════╧═══════════════╝
 */
template <std::size_t LenBitsV, Signedness SignednessV>
using StdIntT = typename internal::StdIntTBase<LenBitsV, SignednessV>::Type;

} /* namespace bt2c */

#endif /* BABELTRACE_CPP_COMMON_BT2C_STD_INT_HPP */
