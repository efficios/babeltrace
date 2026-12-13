/*
 * Copyright (c) 2022-2024 Philippe Proulx <pproulx@efficios.com>
 *
 * SPDX-License-Identifier: MIT
 */

#ifndef BABELTRACE_CPP_COMMON_BT2C_PARSE_JSON_AS_VAL_HPP
#define BABELTRACE_CPP_COMMON_BT2C_PARSE_JSON_AS_VAL_HPP

/*
 * VALUE MODE JSON PARSING
 * ━━━━━━━━━━━━━━━━━━━━━━━
 * This file offers the value mode parseJson() function which parses an
 * encoded JSON value into a `bt2c::JsonVal` object.
 */

#include <cstdlib>
#include <string_view>

#include "logging.hpp"

#include "json-val.hpp"

namespace bt2c {

/*
 * Parses the JSON text `str` encoding a single JSON value and returns
 * its corresponding JSON value.
 *
 * This function uses the event mode parseJson() of `parse-json.hpp`
 * behind the scenes, therefore see its documentation to learn more
 * about JSON parsing specifics.
 *
 * `baseOffset` is the value to add to the offset of any created text
 * location during parsing.
 *
 * Uses `logger` on error.
 *
 * NOTE: You must use this function in libbabeltrace2 context because
 * it appends causes to the error of the current thread and throws
 * `bt2c::Error` on error.
 */
JsonVal::UP parseJson(std::string_view str, std::size_t baseOffset, const Logger& logger);

/*
 * Overload of the parseJson() above with `baseOffset` set to 0.
 */
inline JsonVal::UP parseJson(const std::string_view str, const Logger& logger)
{
    return parseJson(str, 0, logger);
}

} /* namespace bt2c */

#endif /* BABELTRACE_CPP_COMMON_BT2C_PARSE_JSON_AS_VAL_HPP */
