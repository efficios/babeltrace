/*
 * SPDX-License-Identifier: MIT
 *
 * Copyright 2026 Philippe Proulx <pproulx@efficios.com>
 */

#ifndef BABELTRACE_CPP_COMMON_BT2C_INFLATE_HPP
#define BABELTRACE_CPP_COMMON_BT2C_INFLATE_HPP

/*!
@file

@brief
    Inflation (decompression) functions.

@ingroup common-cpp-bt2c

@code{.cpp}
#include "cpp-common/bt2c/inflate.hpp"
@endcode
*/

#include <cstdint>
#include <vector>

#include "aliases.hpp"

namespace bt2c {

class Logger;

/*!
@brief
    Returns whether or not this build of Babeltrace&nbsp;2 has
    Zstandard (zstd) support.

@ingroup common-cpp-bt2c

@returns
    \c true if zstdInflate() is usable.
*/
bool haveZstd() noexcept;

/*!
@brief
    Returns whether or not this build of Babeltrace&nbsp;2 has
    zlib support.

@ingroup common-cpp-bt2c

@returns
    \c true if zlibInflate() is usable.
*/
bool haveZlib() noexcept;

/*!
@brief
    Inflates the Zstandard (zstd) frames \bt_p{src} into \bt_p{dst},
    logging with \bt_p{logger}.

@ingroup common-cpp-bt2c

This function resizes \bt_p{dst} so that its size becomes exactly the
size of the inflated data, growing it as needed.

Because this function never reduces the \em capacity of \bt_p{dst}, you
may reuse the same vector across calls to avoid reallocations.

@note
    You must use this function in libbabeltrace2 context because it
    appends causes to the error of the current thread and throws
    bt2c::Error on error.

@param[in] src
    Deflated data to inflate.
@param[out] dst
    <strong>On success</strong>, contains the inflated
    data of \bt_p{src}.
@param[in] logger
    Logger to use.

@throws Error
    \bt_p{src} isn't valid Zstandard data, is truncated, or has trailing
    bytes which aren't part of a valid frame.

@pre
    haveZstd() returns \c true, otherwise this function logs a fatal
    error and aborts.
*/
void zstdInflate(ConstByteSpan src, std::vector<std::uint8_t>& dst, const Logger& logger);

/*!
@brief
    Inflates the zlib stream \bt_p{src} into \bt_p{dst}, logging with
    \bt_p{logger}.

@ingroup common-cpp-bt2c

This function resizes \bt_p{dst} so that its size becomes exactly the
size of the inflated data, growing it as needed.

Because this function never reduces the \em capacity of \bt_p{dst}, you
may reuse the same vector across calls to avoid reallocations.

@note
    You must use this function in libbabeltrace2 context because it
    appends causes to the error of the current thread and throws
    bt2c::Error on error.

@param[in] src
    Deflated data to inflate (zlib format, as per RFC&nbsp;1950).
@param[out] dst
    <strong>On success</strong>, contains the inflated
    data of \bt_p{src}.
@param[in] logger
    Logger to use.

@throws Error
    \bt_p{src} isn't valid zlib data, is truncated, or has trailing
    bytes after the zlib stream.

@pre
    haveZlib() returns \c true, otherwise this function logs a fatal
    error and aborts.
*/
void zlibInflate(ConstByteSpan src, std::vector<std::uint8_t>& dst, const Logger& logger);

} /* namespace bt2c */

#endif /* BABELTRACE_CPP_COMMON_BT2C_INFLATE_HPP */
