/*
 * Copyright (c) 2020-2022 Philippe Proulx <pproulx@efficios.com>
 *
 * SPDX-License-Identifier: MIT
 */

#ifndef BABELTRACE_CPP_COMMON_BT2_EXC_HPP
#define BABELTRACE_CPP_COMMON_BT2_EXC_HPP

#include "cpp-common/bt2c/exc.hpp"

namespace bt2 {

/*
 * General error.
 *
 * Corresponds to any libbabeltrace2 status enumerator ending with
 * `_ERROR` (except `_MEMORY_ERROR` and `_OVERFLOW_ERROR`).
 */
using Error = bt2c::Error;

/*
 * Overflow error.
 *
 * Corresponds to any libbabeltrace2 status enumerator ending
 * with `_OVERFLOW_ERROR`.
 */
using OverflowError = bt2c::OverflowError;

/*
 * Memory error.
 *
 * Corresponds to any libbabeltrace2 status enumerator ending
 * with `_MEMORY_ERROR`.
 */
using MemoryError = bt2c::MemoryError;

/*
 * Not available right now: try again later.
 *
 * Corresponds to any libbabeltrace2 status enumerator ending
 * with `_AGAIN`.
 */
using TryAgain = bt2c::TryAgain;

/*
 * .
 */

/*
 * Unknown query object.
 *
 * Corresponds to any libbabeltrace2 status enumerator ending
 * with `_UNKNOWN_OBJECT`.
 */
class UnknownObject : public std::exception
{
public:
    explicit UnknownObject() noexcept = default;
};

} /* namespace bt2 */

#endif /* BABELTRACE_CPP_COMMON_BT2_EXC_HPP */
