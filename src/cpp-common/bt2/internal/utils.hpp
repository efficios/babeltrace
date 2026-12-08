/*
 * Copyright 2019-2020 (c) Philippe Proulx <pproulx@efficios.com>
 *
 * SPDX-License-Identifier: MIT
 */

#ifndef BABELTRACE_CPP_COMMON_BT2_INTERNAL_UTILS_HPP
#define BABELTRACE_CPP_COMMON_BT2_INTERNAL_UTILS_HPP

#include <type_traits>

#include <babeltrace2/babeltrace.h>

#include "cpp-common/bt2/exc.hpp"

namespace bt2 {

template <typename>
class CommonMapValue;

template <typename>
class CommonFieldClass;

template <typename>
class CommonPacket;

template <typename>
class CommonStream;

namespace internal {

/*!
@brief
    Throws #MemoryError if \bt_p{libOjbPtr} is <code>nullptr</code>.

@ingroup common-cpp-bt2

@code{.cpp}
#include "cpp-common/bt2/internal/utils.hpp"
@endcode

To be used by internal \c bt2 code.

@param[in] libOjbPtr
    Pointer to check.
*/
template <typename LibObjPtrT>
void validateCreatedObjPtr(const LibObjPtrT libOjbPtr)
{
    if (!libOjbPtr) {
        throw MemoryError {};
    }
}

template <typename LibObjT, typename DepObjT, typename ConstDepObjT>
using DepType = std::conditional_t<std::is_const_v<LibObjT>, ConstDepObjT, DepObjT>;

template <typename LibObjT>
using DepUserAttrs = DepType<LibObjT, CommonMapValue<bt_value>, CommonMapValue<const bt_value>>;

template <typename LibObjT>
using DepFc =
    DepType<LibObjT, CommonFieldClass<bt_field_class>, CommonFieldClass<const bt_field_class>>;

template <typename LibObjT>
using DepPacket = DepType<LibObjT, CommonPacket<bt_packet>, CommonPacket<const bt_packet>>;

template <typename LibObjT>
using DepStream = DepType<LibObjT, CommonStream<bt_stream>, CommonStream<const bt_stream>>;

} /* namespace internal */
} /* namespace bt2 */

#endif /* BABELTRACE_CPP_COMMON_BT2_INTERNAL_UTILS_HPP */
