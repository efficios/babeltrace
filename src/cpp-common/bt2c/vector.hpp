/*
 * SPDX-FileCopyrightText: 2022 Simon Marchi <simon.marchi@efficios.com>
 *
 * SPDX-License-Identifier: MIT
 */

#ifndef BABELTRACE_CPP_COMMON_BT2C_VECTOR_HPP
#define BABELTRACE_CPP_COMMON_BT2C_VECTOR_HPP

#include <vector>

#include "common/assert.h"

namespace bt2c {

/*
 * Moves the last element of `vec` to the index `idx`, and then removes
 * the last element.
 *
 * This is like `GLib.PtrArray.remove_index_fast` [1], but
 * for `std::vector`.
 *
 * `idx` must be less than `vec.size()`.
 *
 * [1]: https://docs.gtk.org/glib/type_func.PtrArray.remove_index_fast.html
 */
template <typename T, typename AllocatorT>
void vectorFastRemove(std::vector<T, AllocatorT>& vec,
                      const typename std::vector<T, AllocatorT>::size_type idx)
{
    BT_ASSERT_DBG(idx < vec.size());

    if (idx < vec.size() - 1) {
        vec[idx] = std::move(vec.back());
    }

    vec.pop_back();
}

} /* namespace bt2c */

#endif /* BABELTRACE_CPP_COMMON_BT2C_VECTOR_HPP */
