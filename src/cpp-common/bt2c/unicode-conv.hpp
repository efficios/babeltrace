/*
 * Copyright (c) 2024 EfficiOS, Inc.
 *
 * SPDX-License-Identifier: MIT
 */

#ifndef BABELTRACE_CPP_COMMON_BT2C_UNICODE_CONV_HPP
#define BABELTRACE_CPP_COMMON_BT2C_UNICODE_CONV_HPP

#include <cstddef>
#include <vector>

#include <glib.h>

#include "logging.hpp"

#include "aliases.hpp"

namespace bt2c {

/*
 * Unicode string converter.
 *
 * A Unicode string converter offers the utf8FromUtf*() methods to
 * convert UTF-16 and UTF-32 data to UTF-8.
 *
 * WARNING: The conversion methods aren't thread-safe: a `UnicodeConv`
 * instance keeps an internal buffer where it writes the resulting
 * UTF-8 data.
 *
 * The available methods to convert to UTF-8 are:
 *
 * ╔═════════════════════════╤═══════════════╤═══════════════════╗
 * ║ Code unit length (bits) │ Byte order    │ Conversion method ║
 * ╠═════════════════════════╪═══════════════╪═══════════════════╣
 * ║ 16                      │ Big-endian    │ utf8FromUtf16Be() ║
 * ║ 16                      │ Little-endian │ utf8FromUtf16Le() ║
 * ║ 32                      │ Big-endian    │ utf8FromUtf32Be() ║
 * ║ 32                      │ Little-endian │ utf8FromUtf32Le() ║
 * ╚═════════════════════════╧═══════════════╧═══════════════════╝
 *
 * NOTE: You must use this class in libbabeltrace2 context because
 * it appends causes to the error of the current thread and throws
 * `bt2c::Error` on error.
 */
class UnicodeConv final
{
public:
    /*
     * Builds a Unicode string converter using the parent logger
     * `parentLogger` (to use on error).
     */
    explicit UnicodeConv(const bt2c::Logger& parentLogger);

    ~UnicodeConv();

    /*
     * Converts the UTF-16BE data `data` to UTF-8 and returns it.
     *
     * The returned data belongs to this Unicode string converter and
     * remains valid as long as you don't call another method of this.
     *
     * Logs a message, appends a cause to the error of the current
     * thread, and throws `bt2c::Error` if any conversion error occurs,
     * including incomplete data in `data`.
     *
     * `data.data()` must not return `nullptr`.
     */
    ConstByteSpan utf8FromUtf16Be(ConstByteSpan data);

    /*
     * Converts the UTF-16LE data `data` to UTF-8 and returns it.
     *
     * The returned data belongs to this Unicode string converter and
     * remains valid as long as you don't call another method of this.
     *
     * Logs a message, appends a cause to the error of the current
     * thread, and throws `bt2c::Error` if any conversion error occurs,
     * including incomplete data in `data`.
     *
     * `data.data()` must not return `nullptr`.
     */
    ConstByteSpan utf8FromUtf16Le(ConstByteSpan data);

    /*
     * Converts the UTF-32BE data `data` to UTF-8 and returns it.
     *
     * The returned data belongs to this Unicode string converter and
     * remains valid as long as you don't call another method of this.
     *
     * Logs a message, appends a cause to the error of the current
     * thread, and throws `bt2c::Error` if any conversion error occurs,
     * including incomplete data in `data`.
     *
     * `data.data()` must not return `nullptr`.
     */
    ConstByteSpan utf8FromUtf32Be(ConstByteSpan data);

    /*
     * Converts the UTF-32LE data `data` to UTF-8 and returns it.
     *
     * The returned data belongs to this Unicode string converter and
     * remains valid as long as you don't call another method of this.
     *
     * Logs a message, appends a cause to the error of the current
     * thread, and throws `bt2c::Error` if any conversion error occurs,
     * including incomplete data in `data`.
     *
     * `data.data()` must not return `nullptr`.
     */
    ConstByteSpan utf8FromUtf32Le(ConstByteSpan data);

private:
    ConstByteSpan _justDoIt(const char *sourceEncoding, GIConv& converter, const ConstByteSpan data,
                            std::size_t codeUnitSize);

    bt2c::Logger _mLogger;
    GIConv _mUtf16BeToUtf8IConv;
    GIConv _mUtf16LeToUtf8IConv;
    GIConv _mUtf32BeToUtf8IConv;
    GIConv _mUtf32LeToUtf8IConv;
    std::vector<std::uint8_t> _mBuf;
};

} /* namespace bt2c */

#endif /* BABELTRACE_CPP_COMMON_BT2C_UNICODE_CONV_HPP */
