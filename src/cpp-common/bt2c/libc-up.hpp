/*
 * Copyright (c) 2022 EfficiOS, inc.
 *
 * SPDX-License-Identifier: MIT
 */

#ifndef BABELTRACE_CPP_COMMON_BT2C_LIBC_UP_HPP
#define BABELTRACE_CPP_COMMON_BT2C_LIBC_UP_HPP

/*
 * C STANDARD LIBRARY UNIQUE POINTER TYPES
 * ━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━
 * The various `bt2c::*UP` types of this file are specific
 * `std::unique_ptr` types with custom deleters to manage the lifetime
 * of C standard library objects more easily.
 */

#include <cstdio>
#include <memory>

namespace bt2c {
namespace internal {

struct FileCloserDeleter final
{
    void operator()(std::FILE * const f) noexcept
    {
        std::fclose(f);
    }
};

} /* namespace internal */

/*
 * Unique pointer to `FILE` (see FILE(3type)).
 *
 * The custom deleter closes the file with fclose(3).
 */
using FileUP = std::unique_ptr<std::FILE, internal::FileCloserDeleter>;

} /* namespace bt2c */

#endif /* BABELTRACE_CPP_COMMON_BT2C_LIBC_UP_HPP */
