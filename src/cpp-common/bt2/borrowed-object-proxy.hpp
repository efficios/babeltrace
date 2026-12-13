/*
 * Copyright (c) 2023 Philippe Proulx <pproulx@efficios.com>
 *
 * SPDX-License-Identifier: MIT
 */

#ifndef BABELTRACE_CPP_COMMON_BT2_BORROWED_OBJECT_PROXY_HPP
#define BABELTRACE_CPP_COMMON_BT2_BORROWED_OBJECT_PROXY_HPP

namespace bt2 {

/*
 * Wrapper proxy.
 *
 * A proxy containing a valid wrapper instance of `ObjT` (type of
 * contained wrapper) to make Something::operator->() work when only a
 * libbabeltrace2 object pointer is available.
 */
template <typename ObjT>
class BorrowedObjectProxy final
{
public:
    /*
     * Builds a wrapper proxy containing a wrapper of the raw
     * libbabeltrace2 object pointer `libObjPtr`.
     *
     * `libObjPtr` must not be `nullptr`.
     */
    explicit BorrowedObjectProxy(typename ObjT::LibObjPtr libObjPtr) noexcept
        : _mObj {libObjPtr}
    {
    }

    /*
     * Returns the contained wrapper.
     */
    ObjT *operator->() noexcept
    {
        return &_mObj;
    }

    /*
     * Returns the contained wrapper.
     */
    const ObjT *operator->() const noexcept
    {
        return &_mObj;
    }

private:
    ObjT _mObj;
};

} /* namespace bt2 */

#endif /* BABELTRACE_CPP_COMMON_BT2_BORROWED_OBJECT_PROXY_HPP */
