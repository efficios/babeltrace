/*
 * SPDX-License-Identifier: MIT
 *
 * Copyright 2026 Philippe Proulx <pproulx@efficios.com>
 */

#ifndef BABELTRACE_CPP_COMMON_BT2C_INFLATE_HPP
#define BABELTRACE_CPP_COMMON_BT2C_INFLATE_HPP

#include <cstdint>
#include <vector>

#include "aliases.hpp"

namespace bt2c {

class Logger;

/*
 * Returns whether or not this build of Babeltrace 2 has Zstandard
 * (zstd) support, that is, whether or not zstdInflate() is usable.
 */
bool haveZstd() noexcept;

/*
 * Returns whether or not this build of Babeltrace 2 has zlib support,
 * that is, whether or not zlibInflate() is usable.
 */
bool haveZlib() noexcept;

/*
 * Inflates the Zstandard (zstd) frames `src` (deflated data) into
 * `dst`, logging with `logger`.
 *
 * On success, `dst` contains the inflated data of `src`: this function
 * resizes `dst` so that its size becomes exactly the size of the
 * inflated data, growing it as needed.
 *
 * Because this function never reduces the _capacity_ of `dst`, you may
 * reuse the same vector across calls to avoid reallocations.
 *
 * haveZstd() must return true, otherwise this function logs a fatal
 * error and aborts.
 *
 * Throws `Error` if `src` isn't valid Zstandard data, is truncated, or
 * has trailing bytes which aren't part of a valid frame.
 *
 * NOTE: You must use this function in libbabeltrace2 context because
 * it appends causes to the error of the current thread and throws
 * `bt2c::Error` on error.
 */
void zstdInflate(ConstByteSpan src, std::vector<std::uint8_t>& dst, const Logger& logger);

/*
 * Inflates the zlib stream `src` (deflated data, zlib format, as per
 * RFC 1950) into `dst`, logging with `logger`.
 *
 * On success, `dst` contains the inflated data of `src`: this function
 * resizes `dst` so that its size becomes exactly the size of the
 * inflated data, growing it as needed.
 *
 * Because this function never reduces the _capacity_ of `dst`, you may
 * reuse the same vector across calls to avoid reallocations.
 *
 * haveZlib() must return true, otherwise this function logs a fatal
 * error and aborts.
 *
 * Throws `Error` if `src` isn't valid zlib data, is truncated, or has
 * trailing bytes after the zlib stream.
 *
 * NOTE: You must use this function in libbabeltrace2 context because
 * it appends causes to the error of the current thread and throws
 * `bt2c::Error` on error.
 */
void zlibInflate(ConstByteSpan src, std::vector<std::uint8_t>& dst, const Logger& logger);

} /* namespace bt2c */

#endif /* BABELTRACE_CPP_COMMON_BT2C_INFLATE_HPP */
