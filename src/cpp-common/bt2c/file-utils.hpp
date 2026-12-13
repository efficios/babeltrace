/*
 * Copyright (c) 2022 Francis Deslauriers <francis.deslauriers@efficios.com>
 *
 * SPDX-License-Identifier: MIT
 */

#ifndef BABELTRACE_CPP_COMMON_BT2C_FILE_UTILS_HPP
#define BABELTRACE_CPP_COMMON_BT2C_FILE_UTILS_HPP

#include <cstdint>
#include <vector>

#include "c-string-view.hpp"

namespace bt2c {

class Logger;

/*
 * Returns the complete data of the file `path`, logging with `logger`.
 *
 * `fatalError` is true if any file reading error is to be considered as
 * an error. On error, depending on `fatalError`:
 *
 * False:
 *     Throws `NoSuchFileOrDirectoryError` after logging with the
 *     debug level.
 *
 * True:
 *     Logs with the error level, appends a cause to the error of the
 *     current thread, and throws `NoSuchFileOrDirectoryError`.
 *
 * `path` must exist and be readable.
 *
 * NOTE: You must use this function in libbabeltrace2 context because
 * it appends causes to the error of the current thread before throwing
 * on error.
 */
std::vector<std::uint8_t> dataFromFile(const CStringView path, const Logger& logger,
                                       bool fatalError);

} /* namespace bt2c */

#endif /* BABELTRACE_CPP_COMMON_BT2C_FILE_UTILS_HPP */
