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
    Returns a shared object which wraps the libbabeltrace2 object
    \bt_p{libObjPtr}, which some libbabeltrace2 function just created,
    without getting a reference.

@ingroup common-cpp-bt2

@code{.cpp}
#include "cpp-common/bt2/internal/utils.hpp"
@endcode

To be used by internal \c bt2 code.

@tparam ObjT
    Wrapper type, which must have a \c Shared type alias.

@param[in] libObjPtr
    Pointer to the libbabeltrace2 object to wrap.

@returns
    Shared object wrapping \bt_p{libObjPtr}.

@throws MemoryError
    \bt_p{libObjPtr} is <code>nullptr</code>.
*/
template <typename ObjT>
typename ObjT::Shared sharedFromCreatedObjPtr(const typename ObjT::LibObjPtr libObjPtr)
{
    if (!libObjPtr) {
        throw MemoryError {};
    }

    return ObjT::Shared::createWithoutRef(libObjPtr);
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
